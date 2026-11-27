/* 回合制对战规则：照 port-src/battle/engine.js（stepBattle 一路）和 ai.js 逐行翻译。
 *
 * 跟 JS 一模一样的要点（tools/battle-diff 逐个事件对过）：
 * - 随机数照 util.js 的 createRng，抽的次数和先后跟 JS 的短路求值一致（a && rng() 只在 a 成立时抽）。
 * - 小数一律 double，运算先后照 JS 原式写；JS 的 / 都是小数除法，这里写成 double 再除。
 * - 别让编译器把 a*b+c 合成一条乘加（FMA），否则取整会差一点：clang 用下面的 pragma，
 *   gcc 构建要加 -ffp-contract=off（板子是软浮点算 double，没这个问题）。
 * - 能力增减、标记散去、出过场的伙伴都照 JS 对象的键顺序处理，文字先后才对得上。
 *
 * 跟 JS 不一样、是故意的：
 * - 伙伴累趴后 JS 的 runBattle 问玩家换谁，stepBattle 自动换第一只；这里 auto_switch 为 0 时停下来问（b->need）。
 * - 升级学招：JS 的 stepBattle 四招满了就不学，runBattle 问玩家；这里出一条 DF_LEARN_ASK 事件，
 *   画面问完调 df_battle_learn。升级、学招、经验条的事件都是 runBattle 才有的，stepBattle 没有。
 * - 开场那几句话（野生的××窜了出来……）在 runBattle 里，这里放进 df_battle_start。
 * - 亮口诀卡：DF_AI_GAME 时照 runBattle，先替对方挑一次招（会抽随机数）再亮卡；DF_AI_SIMPLE 照 stepBattle 不抽。
 */
#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#endif
#include "df_battle.h"
#include <math.h>
#include <stdarg.h>
#include <string.h>

#define P DF_SIDE_PLAYER
#define F DF_SIDE_FOE
#define OTHER(s) (1 - (s))
#define T(k) (DF_TXT[DF_TX_##k])
enum { ACT_NONE, ACT_ATK, ACT_DEF, ACT_STA };

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int mini(int a, int b) { return a < b ? a : b; }
static int maxi(int a, int b) { return a > b ? a : b; }

/* ---------- 随机数：util.js createRng（mulberry32） ---------- */
static double rnd(df_battle *b) {
    b->rng_draws++;
    uint32_t a = b->rng += 0x6d2b79f5u;
    uint32_t t = (a ^ (a >> 15)) * (1u | a);
    t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t;
    return (double)(t ^ (t >> 14)) / 4294967296.0;
}
static int pick(df_battle *b, int n) { return (int)floor(rnd(b) * n); }

/* ---------- 恐龙 ---------- */

static const df_branch *branch_of(const df_dino *c) {
    if (c->foe) return NULL;
    const df_species *sp = &DF_SPECIES[c->sp];
    if (!sp->nbr || c->form < sp->br_at) return NULL;
    return &sp->br[c->br < sp->nbr ? c->br : 0];
}

df_stats df_stats_of(const df_dino *c) {
    const df_species *sp = &DF_SPECIES[c->sp];
    double bv[4] = {sp->base[0], sp->base[1], sp->base[2], sp->base[3]};
    double mult = DF_FORMS[clampi(c->form, 0, 3)].mult;
    const df_branch *o = branch_of(c);
    if (o) for (int i = 0; i < 4; i++) bv[i] = bv[i] * o->bias[i];
    if (c->foe) mult *= c->level >= DF_FOE_LATE_AT ? DF_FOE_STAT_MULT_LATE : DF_FOE_STAT_MULT;
    double L = clampi(c->level ? c->level : 1, 1, DF_MAX_LEVEL);
    df_stats s;
#define ST(v) ((int)floor((2 * (v) * mult * L) / 100) + 5)
    s.hp = (int)floor((2 * bv[0] * mult * L) / 100) + (int)L + 10;
    s.atk = ST(bv[1]);
    s.def = c->arch == DF_ARCH_PADDOCK ? (int)floor(ST(bv[2]) * DF_PADDOCK_DEF_MULT) : ST(bv[2]);
    s.spd = ST(bv[3]);
#undef ST
    return s;
}

uint32_t df_exp_for_level(int level) { return DF_EXP_FOR_LEVEL[clampi(level, 0, DF_MAX_LEVEL + 1)]; }

double df_exp_ratio(const df_dino *c) {
    if (c->level >= DF_MAX_LEVEL) return 1;
    double a = df_exp_for_level(c->level), z = df_exp_for_level(c->level + 1);
    if (!(z > a)) return 1;
    double r = (c->exp - a) / (z - a);
    return r < 0 ? 0 : r > 1 ? 1 : r;
}

int df_form_at(int level) {
    int f = 0;
    for (int i = 1; i < 4; i++) if (level >= DF_FOE_FORM_LEVELS[i]) f = i;
    return f;
}

/* engine.js learnsetUpTo：只看本种的学招表，取最后四招 */
static int learnset_up_to(int sp, int level, uint8_t out[4]) {
    const df_species *s = &DF_SPECIES[sp];
    uint8_t all[64];
    int n = 0;
    for (int i = 0; i < s->nlearn; i++) {
        if (s->learn[i].level > level) continue;
        int dup = 0;
        for (int j = 0; j < n; j++) dup |= all[j] == s->learn[i].move;
        if (!dup && n < 64) all[n++] = s->learn[i].move;
    }
    if (!n) { out[0] = DF_MV_CLAW_SWIPE; return 1; }
    int k = n > 4 ? 4 : n;
    for (int i = 0; i < k; i++) out[i] = all[n - k + i];
    return k;
}

df_dino df_make_dino(int sp, int level, int form, int br, int arch) {
    df_dino d;
    memset(&d, 0, sizeof d);
    d.sp = (uint8_t)sp;
    d.form = (uint8_t)(DF_SPECIES[sp].legend ? 3 : clampi(form, 0, 3));
    d.level = (uint8_t)clampi(level, 1, DF_MAX_LEVEL);
    d.exp = df_exp_for_level(d.level);
    d.br = (uint8_t)br;
    d.arch = (uint8_t)(arch >= 0 && arch < DF_NARCH ? arch : DF_NONE);
    d.status = DF_NONE;
    d.nmoves = (uint8_t)learnset_up_to(sp, d.level, d.moves);
    d.hp = (uint16_t)df_stats_of(&d).hp;
    d.en = DF_EN_MAX;
    return d;
}

/* engine.js trimFoeMoves：对手驯龙客的恐龙只留两招强攻一招变化 */
static void trim_foe_moves(df_dino *c) {
    int max = c->level >= DF_FOE_MOVES_MORE_AT ? DF_FOE_MOVES_MAX + 1 : DF_FOE_MOVES_MAX;
    uint8_t atk[4], sup[4];
    int na = 0, ns = 0;
    for (int i = 0; i < c->nmoves; i++) {
        if (DF_MOVES[c->moves[i]].pow > 0) atk[na++] = c->moves[i];
        else sup[ns++] = c->moves[i];
    }
    int nSup = mini(ns, DF_FOE_MOVES_SUPPORT), nAtk = mini(na, max - nSup);
    int n = 0;
    for (int i = maxi(0, na - nAtk); i < na; i++) c->moves[n++] = atk[i];
    for (int i = maxi(0, ns - nSup); i < ns; i++) c->moves[n++] = sup[i];
    if (!n) c->moves[n++] = DF_MV_CLAW_SWIPE;
    c->nmoves = (uint8_t)n;
}

df_dino df_make_foe(int sp, int level, int wild) {
    const df_species *s = &DF_SPECIES[sp];
    df_dino d = df_make_dino(sp, level, s->legend ? 3 : df_form_at(level), DF_NONE, DF_NONE);
    d.foe = 1;
    int has_atk = 0;
    for (int i = 0; i < d.nmoves; i++) has_atk |= DF_MOVES[d.moves[i]].pow > 0;
    if (!has_atk) {
        int atk = -1;
        for (int i = 0; i < s->nlearn; i++)
            if (s->learn[i].level <= level && DF_MOVES[s->learn[i].move].pow > 0) atk = s->learn[i].move;
        if (atk >= 0) d.moves[0] = (uint8_t)atk;
    }
    if (!wild) trim_foe_moves(&d);
    d.hp = (uint16_t)df_stats_of(&d).hp;
    return d;
}

int df_dino_value(const df_dino *c) { return c->foe ? DF_NONE : DF_SPECIES[c->sp].value; }
int df_foe_exp(const df_dino *c) {
    const df_species *s = &DF_SPECIES[c->sp];
    return s->exp ? s->exp : DF_FOE_EXP[s->line];
}
int df_foe_catch(const df_dino *c) {
    const df_species *s = &DF_SPECIES[c->sp];
    if (s->legend) return 0;
    return s->catch_rate ? s->catch_rate : DF_FOE_CATCH[s->line];
}

const char *df_dino_name(const df_dino *c, char *buf, int n) {
    const df_species *s = &DF_SPECIES[c->sp];
    const df_branch *o = branch_of(c);
    buf[0] = 0;
    if (s->legend) strncat(buf, s->name, n - 1);
    else if (o) strncat(buf, o->name, n - 1);
    else {
        strncat(buf, DF_FORMS[clampi(c->form, 0, 3)].name, n - 1);
        strncat(buf, s->name, n - 1 - strlen(buf));
    }
    return buf;
}

int df_learn_swap(df_dino *c, int slot, int move) {
    if (slot < 0 || slot >= 4 || move < 0 || move >= DF_NMOVES) return 0;
    if (slot >= c->nmoves) {
        if (c->nmoves >= 4) return 0;
        c->moves[c->nmoves++] = (uint8_t)move;
        return 1;
    }
    c->moves[slot] = (uint8_t)move;
    return 1;
}

static int has_move(const df_dino *c, int m) {
    for (int i = 0; i < c->nmoves; i++) if (c->moves[i] == m) return 1;
    return 0;
}

/* ---------- 文字 ---------- */

static uint16_t text_put(df_battle *b, const char *s, size_t len) {
    if (b->ntext + len + 1 > DF_TEXT_BUF) { b->ev_lost = 1; return DF_TEXT_NONE; }
    uint16_t off = b->ntext;
    memcpy(b->text + off, s, len);
    b->text[off + len] = 0;
    b->ntext = (uint16_t)(off + len + 1);
    return off;
}

/* engine.js fmt：把模板里的 {key} 换成值，没给的原样留着；换进去的值不再展开。
 * 参数是一串 key, value，以 NULL 结尾。 */
static uint16_t fmt(df_battle *b, const char *tpl, ...) {
    const char *keys[6], *vals[6];
    int nk = 0;
    va_list ap;
    va_start(ap, tpl);
    for (;;) {
        const char *k = va_arg(ap, const char *);
        if (!k) break;
        const char *v = va_arg(ap, const char *);
        if (nk < 6) { keys[nk] = k; vals[nk] = v; nk++; }
    }
    va_end(ap);
    char out[512];
    size_t n = 0;
    for (const char *p = tpl; *p;) {
        if (*p == '{') {
            const char *q = p + 1;
            while ((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9') || *q == '_') q++;
            if (*q == '}' && q > p + 1) {
                const char *v = NULL;
                for (int i = 0; i < nk; i++)
                    if (strlen(keys[i]) == (size_t)(q - p - 1) && !memcmp(keys[i], p + 1, q - p - 1)) { v = vals[i]; break; }
                if (v) {
                    size_t l = strlen(v);
                    if (n + l < sizeof out) { memcpy(out + n, v, l); n += l; }
                    p = q + 1;
                    continue;
                }
            }
        }
        if (n + 1 < sizeof out) out[n++] = *p;
        p++;
    }
    return text_put(b, out, n);
}

/* 整数转字符串（不用 stdio） */
typedef struct { char s[16]; } numbuf;
static numbuf itos(long v);
/* 块里有效的数字串（C99 里函数返回的临时结构过了序列点就不能再读） */
#define NUMS(x) (((numbuf[1]){itos(x)})[0].s)
static numbuf itos(long v) {
    numbuf r;
    char t[16];
    int n = 0, neg = v < 0;
    unsigned long u = neg ? (unsigned long)(-v) : (unsigned long)v;
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    int k = 0;
    if (neg) r.s[k++] = '-';
    while (n) r.s[k++] = t[--n];
    r.s[k] = 0;
    return r;
}

typedef struct { char s[64]; } namebuf;
static namebuf who(const df_dino *c) {
    namebuf r;
    df_dino_name(c, r.s, sizeof r.s);
    return r;
}

/* ---------- 事件 ---------- */

static df_event *ev_push(df_battle *b, int kind) {
    if (b->nev >= DF_EV_MAX) { b->ev_lost = 1; return NULL; }
    df_event *e = &b->ev[b->nev++];
    memset(e, 0, sizeof *e);
    e->kind = (uint8_t)kind;
    e->text = DF_TEXT_NONE;
    return e;
}
static void ev_text(df_battle *b, uint16_t off) {
    df_event *e = ev_push(b, DF_EV_TEXT);
    if (e) e->text = off;
}
static void say(df_battle *b, const char *s) { ev_text(b, text_put(b, s, strlen(s))); }
static void ev_anim(df_battle *b, int anim, int side, int arg, int a, int bb) {
    df_event *e = ev_push(b, DF_EV_ANIM);
    if (!e) return;
    e->sub = (uint8_t)anim; e->side = (uint8_t)side; e->arg = (uint16_t)arg; e->a = a; e->b = bb;
    e->slot = b->active[side];
}
static void ev_hp(df_battle *b, int side, int slot, int from, int to) {
    df_event *e = ev_push(b, DF_EV_HP);
    if (!e) return;
    e->side = (uint8_t)side; e->slot = (uint8_t)slot; e->a = from; e->b = to;
}
static void ev_refresh(df_battle *b) { ev_push(b, DF_EV_REFRESH); }

int df_battle_pop(df_battle *b, df_event *e) {
    if (b->evpos >= b->nev) return 0;
    *e = b->ev[b->evpos++];
    return 1;
}
const char *df_battle_text(const df_battle *b, const df_event *e) {
    return e->text == DF_TEXT_NONE ? "" : b->text + e->text;
}

/* ---------- 对战里的小工具 ---------- */

static df_dino *act(df_battle *b, int side) { return &b->party[side][b->active[side]]; }
static const df_dino *cact(const df_battle *b, int side) { return &b->party[side][b->active[side]]; }
static int alive(const df_dino *c) { return c->hp > 0; }
static int has_value(const df_dino *c, int v) { return !c->foe && DF_SPECIES[c->sp].value == v; }
static int max_hp(const df_dino *c) { return df_stats_of(c).hp; }

static void fresh_vol(df_vol *v) { memset(v, 0, sizeof *v); }

static double stage_mult(int s) { return s >= 0 ? (2.0 + s) / 2 : 2.0 / (2 - s); }
static double acc_mult(int s) { return s >= 0 ? (3.0 + s) / 3 : 3.0 / (3 - s); }

static int stage_of(const df_battle *b, int side, int key) {
    int card = side == P ? b->card_boost[key] : 0;
    return clampi(b->vol[side].boosts[key] + card, -6, 6);
}
static double eff_stat(const df_battle *b, int side, int key) {
    df_stats s = df_stats_of(cact(b, side));
    int v = key == DF_STAT_ATK ? s.atk : key == DF_STAT_DEF ? s.def : s.spd;
    return v * stage_mult(stage_of(b, side, key));
}

static int add_en(df_dino *c, int n) {
    int from = c->en;
    c->en = (uint8_t)clampi(from + n, 0, DF_EN_MAX);
    return c->en - from;
}

static int move_id_of(const df_battle *b, int side, int idx) {
    if (idx == DF_MOVE_GATHER) return DF_MV_GATHER;
    if (idx == DF_MOVE_BRACE) return DF_MV_BRACE;
    const df_dino *c = cact(b, side);
    if (idx < 0 || idx >= c->nmoves) return -1;
    return c->moves[idx];
}

static int kind_of_move(const df_move *m) { return m->pow > 0 ? ACT_ATK : m->guard ? ACT_DEF : ACT_STA; }

static int act_kind(const df_battle *b, int side) {
    return b->act_kind[side] && b->act_slot[side] == b->active[side] ? b->act_kind[side] : ACT_NONE;
}

int df_battle_cost(const df_battle *b, int side, int move) {
    int c = DF_MOVES[move].cost;
    if (c && side == F) c += DF_FOE_EXTRA_COST;
    if (!c || !(b->marks[side][DF_MARK_LOWPOWER] > 0)) return c;
    return maxi(1, c - DF_MARKV_LOWPOWER);
}

static int guard_cooling(const df_battle *b, int side, int turn) {
    int t = b->vol[side].guard_turn;
    return t > 0 && t == turn - 1;
}

int df_battle_why_turn(const df_battle *b, int side, int idx, int turn) {
    int id = move_id_of(b, side, idx);
    if (id < 0) return DF_WHY_NONE;
    if (idx >= 0 && b->vol[side].locks[idx] > 0) return DF_WHY_LOCK;
    if (DF_MOVES[id].guard && guard_cooling(b, side, turn)) return DF_WHY_COOLDOWN;
    if (cact(b, side)->en < df_battle_cost(b, side, id)) return DF_WHY_EN;
    return DF_WHY_OK;
}
/* runBattle 在玩家选招前已经把回合数加一，所以按 turn + 1 算 */
int df_battle_why(const df_battle *b, int side, int idx) { return df_battle_why_turn(b, side, idx, b->turn + 1); }

const char *df_battle_why_say(int why) {
    if (why == DF_WHY_LOCK) return T(WHY_SAY_LOCK);
    if (why == DF_WHY_EN) return T(WHY_SAY_EN);
    if (why == DF_WHY_COOLDOWN) return T(WHY_SAY_COOLDOWN);
    return "";
}

static int usable_moves(const df_battle *b, int side, int turn, int out[4]) {
    int n = 0;
    for (int i = 0; i < cact(b, side)->nmoves; i++)
        if (!df_battle_why_turn(b, side, i, turn)) out[n++] = i;
    return n;
}

static double type_mult(const df_dino *def, const df_move *m) {
    if (!m->pow || m->type == DF_TYPE_CARE || m->type == DF_TYPE_STRIKE) return 1;
    return DF_TYPE_CHART[m->type][DF_SPECIES[def->sp].line];
}

df_preview df_battle_preview(const df_battle *b, int side, int idx) {
    df_preview p = {0, 0, DF_WHY_NONE, 1};
    int id = move_id_of(b, side, idx);
    if (id < 0) return p;
    const df_move *m = &DF_MOVES[id];
    p.why = df_battle_why(b, side, idx);
    p.mult = m->pow > 0 ? type_mult(cact(b, OTHER(side)), m) : 1;
    p.cost = df_battle_cost(b, side, id);
    p.kind = kind_of_move(m);
    return p;
}

int df_battle_first_mover(const df_battle *b) {
    double ps = eff_stat(b, P, DF_STAT_SPD), fs = eff_stat(b, F, DF_STAT_SPD);
    return ps > fs ? 0 : fs > ps ? 1 : 2;
}

static double base_damage(const df_battle *b, int side, const df_move *m) {
    double A = eff_stat(b, side, DF_STAT_ATK), D = eff_stat(b, OTHER(side), DF_STAT_DEF);
    double L = cact(b, side)->level;
    return floor(floor((floor((2 * L) / 5 + 2) * m->pow * A) / D) / 50) + 2;
}

static double estimate_damage(const df_battle *b, int side, int move) {
    const df_move *m = &DF_MOVES[move];
    if (!m->pow) return 0;
    double base = base_damage(b, side, m);
    double mult = type_mult(cact(b, OTHER(side)), m);
    if (mult > 1 && side == F) mult = DF_FOE_SUPER_MULT;
    return base * 0.925 * mult * ((m->acc > 0 ? m->acc : 100) / 100.0);
}

typedef struct { int dmg, crit, counter, guarded, predator; double mult; } hit_res;

static hit_res calc_damage(df_battle *b, int side, const df_move *m, double extra) {
    hit_res r;
    const df_dino *att = cact(b, side), *def = cact(b, OTHER(side));
    double base = base_damage(b, side, m);
    double mult = type_mult(def, m);
    if (mult > 1 && side == F) mult = DF_FOE_SUPER_MULT;
    double bonus = extra ? extra : 1;
    r.predator = 0;
    if (has_value(att, DF_VALUE_PREDATOR) && DF_PREDATOR_LINES[DF_SPECIES[def->sp].line]) {
        bonus *= DF_PREDATOR_MULT;
        r.predator = 1;
    }
    if (att->arch == DF_ARCH_FREE_RANGE && DF_FREE_RANGE_TYPES[m->type]) bonus *= DF_FREE_RANGE_MULT;
    r.counter = act_kind(b, OTHER(side)) == ACT_STA;
    r.guarded = b->vol[OTHER(side)].guarding;
    if (r.counter) bonus *= DF_ATK_VS_STA;
    if (r.guarded) bonus *= DF_GUARD_TAKEN;
    double critP = m->crit ? m->crit : 1.0 / 16;
    r.crit = rnd(b) < critP;
    double roll = (85 + floor(rnd(b) * 16)) / 100;
    int dmg = (int)floor(base * (r.crit ? 1.5 : 1) * roll * mult * bonus);
    r.dmg = dmg < 1 ? 1 : dmg;
    r.mult = mult;
    return r;
}

static const char *side_name(int side) { return side == P ? T(SIDE_PLAYER) : T(SIDE_FOE); }
static const char *stat_name(int k) {
    static const int ids[DF_NSTAT] = {DF_TX_STAT_NAMES_ATK, DF_TX_STAT_NAMES_DEF, DF_TX_STAT_NAMES_SPD, DF_TX_STAT_NAMES_ACC, DF_TX_STAT_NAMES_EVA};
    return DF_TXT[ids[k]];
}

/* maybeValueSay：天性开口说一句，once 时同一只同一天性一场只说一次 */
static void value_say(df_battle *b, int slot, int v, const char *text, int once) {
    if (once && (b->value_said[slot] >> v & 1)) return;
    b->value_said[slot] |= (uint8_t)(1 << v);
    ev_text(b, fmt(b, T(X_VALUE_SAY), "value", DF_VALUES[v].name, "text", text, NULL));
}
static void value_say_tx(df_battle *b, int slot, int v, const char *text) { value_say(b, slot, v, text, 1); }

static void spirit_say(df_battle *b, int id, const char *text, int side) {
    b->spirit |= (uint8_t)(1 << id);
    ev_anim(b, DF_AN_SPIRIT, side, id, 0, 0);
    ev_text(b, fmt(b, T(X_SPIRIT_SAY), "spirit", DF_SPIRITS[id].name, "text", text && *text ? text : DF_SPIRITS[id].line, NULL));
}

static void apply_boosts(df_battle *b, int side, const df_boosts *bs) {
    df_dino *c = act(b, side);
    int8_t *bo = b->vol[side].boosts;
    for (int i = 0; i < bs->n; i++) {
        int k = bs->b[i].stat, d = bs->b[i].d;
        int before = bo[k];
        if (k == DF_STAT_ACC && d < 0 && has_value(c, DF_VALUE_ENDOTHERM)) {
            value_say_tx(b, b->active[side], DF_VALUE_ENDOTHERM, T(VALUE_ENDOTHERM));
            continue;
        }
        bo[k] = (int8_t)clampi(bo[k] + d, -6, 6);
        namebuf nm = who(c);
        if (bo[k] == before) {
            ev_text(b, fmt(b, T(BOOST_CAP), "name", nm.s, "stat", stat_name(k), NULL));
        } else {
            ev_anim(b, DF_AN_STAT, side, d > 0, 0, 0);
            ev_text(b, fmt(b, d > 0 ? T(BOOST_UP) : T(BOOST_DOWN), "name", nm.s, "stat", stat_name(k), NULL));
        }
    }
}

static void inflict(df_battle *b, int side, int st, int loud) {
    df_dino *c = act(b, side);
    if (c->status != DF_NONE) {
        if (loud) say(b, T(ALREADY_STATUS));
        return;
    }
    if (side == P && b->guard > 0) {
        say(b, T(CARD_GUARD_BLOCK));
        return;
    }
    if (st == DF_STATUS_DROWSE && has_value(c, DF_VALUE_ENDOTHERM)) {
        value_say_tx(b, b->active[side], DF_VALUE_ENDOTHERM, T(VALUE_ENDOTHERM));
        return;
    }
    namebuf nm = who(c);
    if (st == DF_STATUS_STUN) {
        c->status = DF_STATUS_STUN;
        c->status_turns = (uint8_t)(2 + (int)floor(rnd(b) * 3));
        ev_anim(b, DF_AN_STATUS, side, DF_STATUS_STUN, 0, 0);
        ev_text(b, fmt(b, T(STUN_INFLICT), "name", nm.s, NULL));
    } else if (st == DF_STATUS_DROWSE) {
        c->status = DF_STATUS_DROWSE;
        c->status_turns = 1;
        ev_anim(b, DF_AN_STATUS, side, DF_STATUS_DROWSE, 0, 0);
        ev_text(b, fmt(b, T(DROWSE_INFLICT), "name", nm.s, NULL));
    }
    ev_refresh(b);
}

static void mark_drop(df_battle *b, int side, int id) {
    b->marks[side][id] = 0;
    int k = 0;
    for (int i = 0; i < b->nmark[side]; i++)
        if (b->mark_order[side][i] != id) b->mark_order[side][k++] = b->mark_order[side][i];
    b->nmark[side] = (uint8_t)k;
}

static void put_mark(df_battle *b, int side, int id) {
    if (id >= DF_NMARKS) return;
    if (!b->marks[side][id]) b->mark_order[side][b->nmark[side]++] = (uint8_t)id;
    b->marks[side][id] = DF_MARKS[id].turns ? DF_MARKS[id].turns : 4;
    ev_anim(b, DF_AN_MARK, side, id, 0, 0);
    ev_text(b, fmt(b, T(MARK_PUT), "side", side_name(side), "name", DF_MARKS[id].name, NULL));
    ev_refresh(b);
}

static void drain_en(df_battle *b, int tgt_side, int n) {
    df_dino *tgt = act(b, tgt_side);
    int d = -add_en(tgt, -n);
    if (!d) {
        say(b, T(DRAIN_ZERO));
        return;
    }
    ev_refresh(b);
    namebuf nm = who(tgt);
    ev_text(b, fmt(b, T(DRAIN_EN), "name", nm.s, "n", NUMS(d), NULL));
}

static void lock_random_move(df_battle *b, int side, int turns, const char *why) {
    df_dino *c = act(b, side);
    df_vol *v = &b->vol[side];
    if (b->marks[side][DF_MARK_STOCK] > 0) {
        say(b, T(STOCK_PROTECT));
        return;
    }
    int cand[4], n = 0;
    for (int i = 0; i < c->nmoves; i++) if (!(v->locks[i] > 0)) cand[n++] = i;
    if (!n) return;
    int i = cand[pick(b, n)];
    if (c->arch == DF_ARCH_FREE_RANGE) turns += 1;
    if (c->arch == DF_ARCH_PADDOCK) turns = maxi(1, turns - 1);
    v->locks[i] = (uint8_t)(turns + 1);
    namebuf nm = who(c);
    ev_text(b, fmt(b, T(MOVE_LOCKED), "why", why, "name", nm.s, "move", DF_MOVES[c->moves[i]].name, NULL));
}

static int count_alive(const df_battle *b, int side) {
    int n = 0;
    for (int i = 0; i < b->n[side]; i++) n += alive(&b->party[side][i]);
    return n;
}
static int first_alive(const df_battle *b, int side) {
    for (int i = 0; i < b->n[side]; i++) if (alive(&b->party[side][i])) return i;
    return -1;
}

/* spiritBonusSync：奇招破局、绝境反扑（只有我方出招时算） */
static double spirit_bonus(df_battle *b, const df_dino *c, const df_dino *tgt, const df_move *m) {
    double x = 1;
    int line = DF_SPECIES[tgt->sp].line;
    if (b->has_innov && m->type != DF_TYPE_STRIKE && m->type != DF_TYPE_CARE) {
        if (!(b->innov[line] >> m->type & 1)) {
            b->innov[line] |= (uint16_t)(1 << m->type);
            if (!(b->spirit >> DF_SPIRIT_INNOV & 1)) {
                char line_text[160];
                uint16_t off = fmt(b, T(X_INNOV), "type", DF_TYPES[m->type].name, "line", DF_LINES[line].name, NULL);
                /* 先排好这句话，再包进「奇招破局」里；中间那句不当事件 */
                line_text[0] = 0;
                if (off != DF_TEXT_NONE) {
                    strncat(line_text, b->text + off, sizeof line_text - 1);
                    b->ntext = off;
                }
                spirit_say(b, DF_SPIRIT_INNOV, line_text, P);
                x *= 1.2;
            }
        }
    }
    if (!(b->spirit >> DF_SPIRIT_BRAVE & 1) && count_alive(b, P) == 1 && c->hp < df_stats_of(c).hp / 4.0) {
        spirit_say(b, DF_SPIRIT_BRAVE, NULL, P);
        x *= 2;
    }
    return x;
}

static void check_boss_phase(df_battle *b) {
    df_dino *foe = act(b, F);
    if (!alive(foe)) return;
    const df_species *sp = &DF_SPECIES[foe->sp];
    if (!sp->nphases) return;
    double ratio = (double)foe->hp / df_stats_of(foe).hp;
    int slot = b->active[F];
    for (int idx = 0; idx < sp->nphases; idx++) {
        const df_phase *ph = &sp->phases[idx];
        if (idx > 0 && ratio <= ph->hp_below && !(b->phases_done[slot] >> idx & 1)) {
            b->phases_done[slot] |= (uint8_t)(1 << idx);
            if (ph->field != DF_NONE) {
                b->field = ph->field;
                b->field_cleared = 0;
            }
            if (ph->boost.n) apply_boosts(b, F, &ph->boost);
            if (ph->roar) say(b, ph->roar);
        }
    }
}

static void do_guard(df_battle *b, int side, int move) {
    const df_move *m = &DF_MOVES[move];
    df_dino *c = act(b, side);
    int tside = OTHER(side);
    df_dino *tgt = act(b, tside);
    df_vol *v = &b->vol[side];
    v->guarding = 1;
    v->guard_turn = b->turn;
    int ok = act_kind(b, tside) == ACT_ATK;
    ev_anim(b, DF_AN_GUARD, side, move, ok, 0);
    namebuf nm = who(c);
    if (!ok) {
        ev_text(b, fmt(b, T(GUARD_FAIL), "name", nm.s, NULL));
        return;
    }
    ev_text(b, fmt(b, T(GUARD_OK), "name", nm.s, NULL));
    const df_guard_eff *g = &m->g;
    if (g->heal) {
        int max = max_hp(c);
        if (c->hp < max) {
            int from = c->hp;
            c->hp = (uint16_t)mini(max, c->hp + maxi(1, (int)floor(max * g->heal)));
            ev_anim(b, DF_AN_HEAL, side, 0, 0, 0);
            ev_hp(b, side, b->active[side], from, c->hp);
            ev_text(b, fmt(b, T(HEAL_OK), "name", nm.s, NULL));
        }
    }
    if (g->hurt && alive(tgt)) {
        int from = tgt->hp;
        tgt->hp = (uint16_t)maxi(0, tgt->hp - maxi(1, (int)floor(max_hp(tgt) * g->hurt)));
        ev_anim(b, DF_AN_HIT, tside, 100, from - tgt->hp, 0);
        ev_hp(b, tside, b->active[tside], from, tgt->hp);
        namebuf tn = who(tgt);
        ev_text(b, fmt(b, T(GUARD_HURT), "name", tn.s, NULL));
    }
    if (g->en) {
        int n = add_en(c, g->en);
        if (n) {
            ev_refresh(b);
            ev_text(b, fmt(b, T(GUARD_EN), "name", nm.s, "n", NUMS(n), NULL));
        }
    }
    if (g->drain && alive(tgt)) drain_en(b, tside, g->drain);
    if (g->self.n) apply_boosts(b, side, &g->self);
    if (g->foe.n && alive(tgt)) apply_boosts(b, tside, &g->foe);
}

static void do_move(df_battle *b, int side, int idx) {
    df_dino *c = act(b, side);
    int tside = OTHER(side);
    df_dino *tgt = act(b, tside);
    namebuf nm = who(c);

    if (c->status == DF_STATUS_DROWSE) {
        ev_text(b, fmt(b, T(DROWSE_TURN), "name", nm.s, NULL));
        c->status_turns--;
        if (c->status_turns <= 0) {
            c->status = DF_NONE;
            ev_text(b, fmt(b, T(DROWSE_END), "name", nm.s, NULL));
            ev_refresh(b);
        }
        return;
    }
    if (c->status == DF_STATUS_STUN && rnd(b) < 0.3) {
        ev_anim(b, DF_AN_STATUS, side, DF_STATUS_STUN, 0, 0);
        ev_text(b, fmt(b, T(STUN_TRY), "name", nm.s, NULL));
        return;
    }
    if (idx == DF_MOVE_GATHER) {
        ev_anim(b, DF_AN_GATHER, side, 0, 0, 0);
        int n = add_en(c, DF_GATHER_EN);
        ev_refresh(b);
        ev_text(b, n ? fmt(b, T(GATHER_OK), "name", nm.s, "n", NUMS(n), NULL) : fmt(b, T(GATHER_FULL), "name", nm.s, NULL));
        return;
    }

    int mid = move_id_of(b, side, idx);
    if (mid < 0) return;
    const df_move *m = &DF_MOVES[mid];
    int cost = df_battle_cost(b, side, mid);
    c->en = (uint8_t)maxi(0, c->en - cost);
    ev_refresh(b);
    ev_text(b, fmt(b, T(MOVE_USE), "name", nm.s, "move", m->name, NULL));
    if (side == P && m->type != DF_TYPE_STRIKE && m->type != DF_TYPE_CARE) b->log_types |= (uint16_t)(1 << m->type);
    if (side == P) b->log_used[mid >> 3] |= (uint8_t)(1 << (mid & 7));
    if (m->guard) {
        do_guard(b, side, mid);
        return;
    }

    /* 变化撞守退气 */
    if (!m->pow && cost > 0 && act_kind(b, tside) == ACT_DEF) {
        add_en(c, cost);
        ev_refresh(b);
        ev_text(b, fmt(b, T(REFUND_STA), "name", nm.s, NULL));
    }

    /* 雷暴泽：这一招不平息雷暴泽的话，三成吓空 */
    int clears = m->clears_field != DF_NONE ? m->clears_field : m->clear_field;
    if (side == P && b->field == DF_FIELD_STORM_MARSH && !b->field_cleared && clears != DF_FIELD_STORM_MARSH && rnd(b) < 0.3) {
        ev_text(b, fmt(b, T(FRIGHT_MISS), "name", nm.s, NULL));
        return;
    }

    int sure = has_value(c, DF_VALUE_CORNERED) && c->hp < df_stats_of(c).hp / 3.0;
    if (sure && m->acc >= 0) value_say_tx(b, b->active[side], DF_VALUE_CORNERED, T(VALUE_CORNERED));
    if (m->acc >= 0 && !sure) {
        double p = (m->acc / 100.0) * acc_mult(clampi(b->vol[side].boosts[DF_STAT_ACC] - b->vol[tside].boosts[DF_STAT_EVA], -6, 6));
        if (rnd(b) >= p) {
            ev_text(b, fmt(b, side == P ? T(MOVE_MISS) : T(FOE_MISS), "name", nm.s, NULL));
            return;
        }
    }

    int dealt = 0;
    if (m->pow > 0) {
        double extra = side == P ? spirit_bonus(b, c, tgt, m) : 1;
        hit_res r = calc_damage(b, side, m, extra);
        ev_anim(b, DF_AN_ATTACK, side, mid, 0, 0);
        int from = tgt->hp;
        tgt->hp = (uint16_t)maxi(0, tgt->hp - r.dmg);
        dealt = from - tgt->hp;
        if (side == P) {
            b->log_hits++;
            if (r.mult >= 2) b->log_sharp++;
        } else {
            b->log_used[mid >> 3] |= (uint8_t)(1 << (mid & 7));
        }
        ev_anim(b, DF_AN_HIT, tside, (int)(r.mult * 100 + 0.5), r.dmg, r.crit);
        ev_hp(b, tside, b->active[tside], from, tgt->hp);
        if (r.predator) value_say_tx(b, b->active[side], DF_VALUE_PREDATOR, T(VALUE_PREDATOR));
        if (r.counter) say(b, T(COUNTER_STA));
        if (r.guarded) say(b, T(COUNTER_GUARD));
        if (r.crit) say(b, T(CRIT));
        if (r.mult >= 2) say(b, T(SUPER_HIT));
        else if (r.mult <= 0.5) say(b, T(RESIST_HIT));
        if (tside == F) check_boss_phase(b);
    } else {
        ev_anim(b, DF_AN_BUFF, side, mid, 0, 0);
    }

    if (m->recoil && dealt > 0) {
        int from = c->hp;
        c->hp = (uint16_t)maxi(0, c->hp - maxi(1, (int)floor(dealt * m->recoil)));
        ev_hp(b, side, b->active[side], from, c->hp);
        ev_text(b, fmt(b, T(RECOIL), "name", nm.s, NULL));
    }
    if (m->self_dmg) {
        int from = c->hp;
        c->hp = (uint16_t)maxi(0, c->hp - maxi(1, (int)floor(max_hp(c) * m->self_dmg)));
        ev_hp(b, side, b->active[side], from, c->hp);
    }
    if (m->self_boost.n) apply_boosts(b, side, &m->self_boost);
    if (m->heal) {
        int max = max_hp(c);
        if (c->hp >= max) {
            say(b, T(HEAL_FULL));
        } else if (side == P && b->field == DF_FIELD_GASTROLITH_FLAT && !b->field_cleared) {
            if (b->nremold < 8) {
                df_remold *q = &b->remold[b->nremold++];
                q->slot = b->active[P];
                q->amt = (uint16_t)floor(max * m->heal);
                q->turns = 2;
            } else {
                b->ev_lost = 1;
            }
            ev_text(b, fmt(b, T(REMOLD_DELAY), "name", nm.s, NULL));
        } else {
            int from = c->hp;
            c->hp = (uint16_t)mini(max, c->hp + (int)floor(max * m->heal));
            ev_anim(b, DF_AN_HEAL, side, 0, 0, 0);
            ev_hp(b, side, b->active[side], from, c->hp);
            ev_text(b, fmt(b, T(HEAL_OK), "name", nm.s, NULL));
        }
    }
    if (m->clear_mark != DF_NONE && b->marks[side][m->clear_mark] > 0) {
        mark_drop(b, side, m->clear_mark);
        ev_text(b, fmt(b, T(MARK_CLEAR), "side", side_name(side), "name", DF_MARKS[m->clear_mark].name, NULL));
        ev_refresh(b);
    }
    if (m->mark_side) put_mark(b, m->mark_side == 2 ? tside : side, m->mark_id);
    else if (m->self_mark != DF_NONE) put_mark(b, side, m->self_mark);
    if (!alive(tgt)) return;

    if (b->field == DF_FIELD_ECHO_CANYON && !b->field_cleared && side == F && dealt > 0 && tgt->status == DF_NONE && rnd(b) < 0.3)
        inflict(b, tside, DF_STATUS_STUN, 0);
    int procs = m->chance < 0 || rnd(b) < m->chance;
    if (m->foe_boost.n && procs) apply_boosts(b, tside, &m->foe_boost);
    if (m->status != DF_NONE && procs) inflict(b, tside, m->status, m->pow == 0);
    if (m->foe_mark != DF_NONE && procs) put_mark(b, tside, m->foe_mark);
    if (clears != DF_NONE && b->field == clears && !b->field_cleared) {
        b->field_cleared = 1;
        say(b, T(FIELD_CLEARED));
    }
    if (m->clear_foe_boosts) {
        int8_t *bo = b->vol[tside].boosts;
        int any = 0;
        for (int k = 0; k < DF_NSTAT; k++) any |= bo[k] > 0;
        if (any) {
            for (int k = 0; k < DF_NSTAT; k++) if (bo[k] > 0) bo[k] = 0;
            namebuf tn = who(tgt);
            ev_text(b, fmt(b, T(CLEAR_BOOSTS), "name", tn.s, NULL));
        }
    }
    if (m->drain_pp) drain_en(b, tside, m->drain_pp);
    if (m->lock && procs) lock_random_move(b, tside, m->lock, m->lock_why ? m->lock_why : T(X_LOCK_DEFAULT));
}

static void add_part(df_battle *b, int idx) {
    for (int i = 0; i < b->nparts; i++) if (b->parts[i] == idx) return;
    b->parts[b->nparts++] = (uint8_t)idx;
}

static void do_switch(df_battle *b, int idx, int forced) {
    int cur_slot = b->active[P];
    df_dino *cur = act(b, P);
    namebuf cn = who(cur);
    if (!forced) {
        ev_text(b, fmt(b, T(SWITCH_OUT), "name", cn.s, NULL));
        ev_anim(b, DF_AN_RECALL, P, 0, 0, 0);
    }
    b->active[P] = (uint8_t)idx;
    fresh_vol(&b->vol[P]);
    df_dino *c = act(b, P);
    b->fainted[P] &= (uint8_t)~(1 << idx);
    add_part(b, idx);
    b->ever_out |= (uint8_t)(1 << idx);
    namebuf nn = who(c);
    ev_text(b, fmt(b, T(SWITCH_IN), "name", nn.s, NULL));
    ev_anim(b, DF_AN_SEND, P, 0, 0, 0);
    if (!forced && has_value(cur, DF_VALUE_HERD) && alive(c) && c->hp < max_hp(c)) {
        int from = c->hp, max = max_hp(c);
        c->hp = (uint16_t)mini(max, c->hp + maxi(1, (int)floor(max * 0.1)));
        ev_hp(b, P, idx, from, c->hp);
        char line[256];
        uint16_t off = fmt(b, T(X_HERD), "name", cn.s, "next", nn.s, NULL);
        line[0] = 0;
        if (off != DF_TEXT_NONE) {
            strncat(line, b->text + off, sizeof line - 1);
            b->ntext = off;
        }
        value_say(b, cur_slot, DF_VALUE_HERD, line, 0);
    }
}

static void end_of_turn(df_battle *b) {
    if (b->field == DF_FIELD_TAR_PIT && !b->field_cleared && alive(act(b, P)))
        lock_random_move(b, P, 2, T(X_LOCK_TAR));
    if (b->nremold) {
        for (int i = 0; i < b->nremold; i++) b->remold[i].turns--;
        for (int i = 0; i < b->nremold; i++) {
            df_remold *q = &b->remold[i];
            if (q->turns > 0) continue;
            df_dino *c = &b->party[P][q->slot];
            if (!alive(c)) continue;
            int from = c->hp;
            c->hp = (uint16_t)mini(max_hp(c), c->hp + q->amt);
            if (q->slot == b->active[P]) {
                ev_anim(b, DF_AN_HEAL, P, 0, 0, 0);
                ev_hp(b, P, q->slot, from, c->hp);
            }
            namebuf nm = who(c);
            ev_text(b, fmt(b, T(REMOLD_HEAL), "name", nm.s, NULL));
        }
        int k = 0;
        for (int i = 0; i < b->nremold; i++) if (b->remold[i].turns > 0) b->remold[k++] = b->remold[i];
        b->nremold = (uint8_t)k;
    }
    if (b->field == DF_FIELD_VOLCANIC_RIFT && !b->field_cleared && alive(act(b, P))) {
        df_dino *c = act(b, P);
        int from = c->hp;
        c->hp = (uint16_t)maxi(0, c->hp - maxi(1, (int)floor(max_hp(c) / 16.0)));
        ev_hp(b, P, b->active[P], from, c->hp);
        namebuf nm = who(c);
        ev_text(b, fmt(b, T(AGING_TICK), "name", nm.s, NULL));
    }
    if (b->guard > 0) {
        b->guard--;
        if (!b->guard) say(b, T(X_GUARD_GONE));
    }
    for (int side = 0; side < 2; side++) {
        df_vol *v = &b->vol[side];
        df_dino *c = act(b, side);
        for (int k = 0; k < 4; k++) {
            if (!v->locks[k]) continue;
            v->locks[k]--;
            if (v->locks[k] == 0 && alive(c) && k < c->nmoves) {
                namebuf nm = who(c);
                ev_text(b, fmt(b, T(MOVE_UNLOCKED), "name", nm.s, "move", DF_MOVES[c->moves[k]].name, NULL));
            }
        }
        if (c->status == DF_STATUS_STUN && alive(c)) {
            c->status_turns--;
            if (c->status_turns <= 0) {
                c->status = DF_NONE;
                namebuf nm = who(c);
                ev_text(b, fmt(b, T(STUN_END), "name", nm.s, NULL));
                ev_refresh(b);
            }
        }
        v->guarding = 0;
    }
    b->act_kind[P] = b->act_kind[F] = ACT_NONE;

    for (int side = 0; side < 2; side++) {
        uint8_t *m = b->marks[side];
        df_dino *c = act(b, side);
        if (m[DF_MARK_LEAK] > 0 && alive(c)) {
            int from = c->hp;
            c->hp = (uint16_t)maxi(0, c->hp - maxi(1, (int)floor(max_hp(c) * DF_MARKV_LEAK_FRAC)));
            ev_hp(b, side, b->active[side], from, c->hp);
            namebuf nm = who(c);
            ev_text(b, fmt(b, T(MARK_LEAK_TICK), "name", nm.s, NULL));
        }
        if (m[DF_MARK_HEARTBEAT] > 0 && alive(c)) add_en(c, DF_MARKV_HEARTBEAT);
        uint8_t order[DF_NMARKS];
        int n = b->nmark[side];
        memcpy(order, b->mark_order[side], n);
        for (int i = 0; i < n; i++) {
            int id = order[i];
            if (--m[id] > 0) continue;
            mark_drop(b, side, id);
            ev_text(b, fmt(b, T(MARK_END), "side", side_name(side), "name", DF_MARKS[id].name, NULL));
        }
    }

    for (int side = 0; side < 2; side++)
        for (int i = 0; i < b->n[side]; i++)
            if (i != b->active[side] && alive(&b->party[side][i])) add_en(&b->party[side][i], DF_BENCH_EN);
    ev_refresh(b);
}

/* ---------- 经验、升级、学招 ---------- */

static void try_learn(df_battle *b, int slot, int move) {
    df_dino *c = &b->party[P][slot];
    namebuf nm = who(c);
    df_event *e;
    if (has_move(c, move)) {
        uint16_t t = fmt(b, T(LEARN_ALREADY), "name", nm.s, "move", DF_MOVES[move].name, NULL);
        if ((e = ev_push(b, DF_EV_LEARN))) { e->sub = DF_LEARN_ALREADY; e->slot = (uint8_t)slot; e->arg = (uint16_t)move; e->text = t; }
        return;
    }
    if (c->nmoves < 4) {
        c->moves[c->nmoves++] = (uint8_t)move;
        uint16_t t = fmt(b, T(LEARN_NEW), "name", nm.s, "move", DF_MOVES[move].name, NULL);
        if ((e = ev_push(b, DF_EV_LEARN))) { e->sub = DF_LEARN_NEW; e->slot = (uint8_t)slot; e->arg = (uint16_t)move; e->text = t; }
        return;
    }
    uint16_t t = fmt(b, T(LEARN_ASK), "name", nm.s, "move", DF_MOVES[move].name, NULL);
    if ((e = ev_push(b, DF_EV_LEARN))) { e->sub = DF_LEARN_ASK; e->slot = (uint8_t)slot; e->arg = (uint16_t)move; e->text = t; }
}

void df_battle_learn(df_battle *b, int party_slot, int move, int slot) {
    if (party_slot < 0 || party_slot >= b->n[P] || move < 0 || move >= DF_NMOVES) return;
    df_dino *c = &b->party[P][party_slot];
    namebuf nm = who(c);
    if (slot < 0 || slot >= 4 || slot >= c->nmoves) {
        ev_text(b, fmt(b, T(LEARN_GIVE_UP), "name", nm.s, "move", DF_MOVES[move].name, NULL));
        return;
    }
    const char *old = DF_MOVES[c->moves[slot]].name;
    c->moves[slot] = (uint8_t)move;
    ev_text(b, fmt(b, T(LEARN_SWAP), "name", nm.s, "old", old, "move", DF_MOVES[move].name, NULL));
}

/* engine.js gainExp（runBattle 那一路，带升级、学招事件；招式结果跟 gainExpSync 一样） */
static void gain_exp(df_battle *b, int slot, int amount, int cap) {
    df_dino *c = &b->party[P][slot];
    long left = amount;
    int top = cap < 0 ? DF_MAX_LEVEL : mini(DF_MAX_LEVEL, cap);
    while (left > 0 && c->level < top) {
        long need = (long)df_exp_for_level(c->level + 1) - (long)c->exp;
        long step = left < need ? left : need;
        uint32_t from = c->exp;
        c->exp = (uint32_t)((long)c->exp + step);
        left -= step;
        df_event *e = ev_push(b, DF_EV_EXP);
        if (e) { e->slot = (uint8_t)slot; e->side = P; e->a = (int32_t)from; e->b = (int32_t)c->exp; }
        if (c->exp >= df_exp_for_level(c->level + 1)) {
            df_stats old = df_stats_of(c);
            c->level++;
            df_stats nw = df_stats_of(c);
            c->hp = (uint16_t)mini(nw.hp, c->hp + (nw.hp - old.hp));
            namebuf nm = who(c);
            uint16_t t = fmt(b, T(LEVEL_UP), "name", nm.s, "level", NUMS(c->level), NULL);
            if ((e = ev_push(b, DF_EV_LEVELUP))) { e->slot = (uint8_t)slot; e->side = P; e->a = c->level; e->text = t; }
            /* learnOf：本种学招表，再接分化形态的 */
            const df_species *sp = &DF_SPECIES[c->sp];
            for (int i = 0; i < sp->nlearn; i++)
                if (sp->learn[i].level == c->level) try_learn(b, slot, sp->learn[i].move);
            const df_branch *o = branch_of(c);
            if (o)
                for (int i = 0; i < o->nlearn; i++)
                    if (o->learn[i].level == c->level) try_learn(b, slot, o->learn[i].move);
        }
    }
    if (c->level >= DF_MAX_LEVEL) c->exp = df_exp_for_level(DF_MAX_LEVEL);
}

static void award_exp(df_battle *b, const df_dino *foe) {
    int parts[DF_PARTY_MAX], np = 0;
    for (int i = 0; i < b->nparts; i++) if (alive(&b->party[P][b->parts[i]])) parts[np++] = b->parts[i];
    if (!np) return;
    double base = df_foe_exp(foe) * DF_FORMS[clampi(foe->form, 0, 3)].mult;
    int total = (int)floor(((base * foe->level) / 5) * (b->kind == DF_BK_TRAINER ? 1.5 : 1) * (b->exp_mul ? b->exp_mul : 1));
    int each = maxi(1, (int)floor((double)total / np));
    int every = 1;
    for (int i = 0; i < b->n[P]; i++) every &= b->ever_out >> i & 1;
    if (!(b->spirit >> DF_SPIRIT_TOGETHER & 1) && b->n[P] >= 2 && first_alive(b, F) < 0 && every) {
        spirit_say(b, DF_SPIRIT_TOGETHER, NULL, P);
        each = maxi(each + 1, (int)floor(each * 1.2));
    }
    int plan_slot[DF_PARTY_MAX], plan_n[DF_PARTY_MAX], plan_cap[DF_PARTY_MAX], nplan = 0;
    for (int k = 0; k < np; k++) {
        int i = parts[k];
        df_dino *c = &b->party[P][i];
        int n = has_value(c, DF_VALUE_GLUTTON) ? maxi(each + 1, (int)floor(each * 1.1)) : each;
        int legend = DF_SPECIES[c->sp].legend;
        namebuf nm = who(c);
        if (legend && b->legend_cap >= 0 && c->level >= b->legend_cap) {
            ev_text(b, fmt(b, T(LEGEND_CAPPED), "name", nm.s, NULL));
            continue;
        }
        ev_text(b, fmt(b, T(EXP_GAIN), "name", nm.s, "n", NUMS(n), NULL));
        if (n > each) value_say_tx(b, i, DF_VALUE_GLUTTON, T(VALUE_GLUTTON));
        plan_slot[nplan] = i;
        plan_n[nplan] = n;
        plan_cap[nplan] = legend ? b->legend_cap : -1;
        nplan++;
    }
    for (int k = 0; k < nplan; k++) gain_exp(b, plan_slot[k], plan_n[k], plan_cap[k]);
}

/* ---------- 对方挑招 ---------- */

/* engine.js defaultChooseFoe */
static int choose_foe_simple(df_battle *b) {
    const df_dino *c = act(b, F);
    int us[4], n = usable_moves(b, F, b->turn, us);
    if (!n) return DF_MOVE_GATHER;
    int best = us[0];
    double bs = -1;
    for (int k = 0; k < n; k++) {
        int mv = c->moves[us[k]];
        double s = DF_MOVES[mv].pow > 0 ? estimate_damage(b, F, mv) : 4;
        if (s > bs) { bs = s; best = us[k]; }
    }
    if (rnd(b) < 0.15 && n > 1) return us[pick(b, n)];
    return best;
}

static int in_boss_phase2(const df_battle *b) {
    const df_species *sp = &DF_SPECIES[cact(b, F)->sp];
    for (int i = 1; i < sp->nphases; i++) if (b->phases_done[b->active[F]] >> i & 1) return 1;
    return 0;
}

/* ai.js scoreMove */
static double score_move(const df_battle *b, int move, int phase2) {
    const df_dino *foe = cact(b, F), *me = cact(b, P);
    const df_move *m = &DF_MOVES[move];
    int maxHp = df_stats_of(foe).hp;
    if (m->pow > 0) {
        double s = estimate_damage(b, F, move);
        double mult = type_mult(me, m);
        if (mult >= 2) s *= 1.15;
        if (s >= me->hp) s += 40;
        if (phase2 && m->pow >= 80) s += 12;
        return s > 2 ? s : 2;
    }
    double s = 4;
    if (m->heal) {
        double r = foe->hp / (double)maxi(1, maxHp);
        if (r < 0.35) s = 38;
        else if (r < 0.55) s = 18;
        else if (r > 0.78) s = 0;
        else s = 6;
    }
    if (m->status != DF_NONE) s = me->status != DF_NONE ? 0 : 18;
    if (m->self_boost.n) {
        int room = 0;
        for (int i = 0; i < m->self_boost.n; i++)
            if (m->self_boost.b[i].d > 0 && b->vol[F].boosts[m->self_boost.b[i].stat] < 2) room++;
        s = room ? 12 * room : 0;
    }
    if (m->foe_boost.n) {
        int room = 0;
        for (int i = 0; i < m->foe_boost.n; i++)
            if (m->foe_boost.b[i].d < 0 && b->vol[P].boosts[m->foe_boost.b[i].stat] > -2) room++;
        s = room ? 10 * room : 0;
    }
    if (m->clear_foe_boosts) {
        int sum = 0;
        for (int k = 0; k < DF_NSTAT; k++) sum += b->vol[P].boosts[k] > 0 ? b->vol[P].boosts[k] : 0;
        s = sum >= 2 ? 16 : 0;
    }
    if (m->foe_mark != DF_NONE) s = b->marks[P][m->foe_mark] > 0 ? 1 : 14;
    if (m->self_mark != DF_NONE || (m->mark_side && m->mark_side != 2)) {
        int mid = m->self_mark != DF_NONE ? m->self_mark : m->mark_id;
        s = b->marks[F][mid] > 0 ? 1 : 13;
    }
    if (m->lock) s = s > 12 ? s : 12;
    if (m->drain_pp) {
        double d = me->en >= 3 ? 13 : 2;
        s = s > d ? s : d;
    }
    return s;
}

/* ai.js chooseFoeAction */
static int choose_foe_game(df_battle *b) {
    const df_dino *foe = act(b, F), *me = act(b, P);
    int us[4], n = usable_moves(b, F, b->turn, us);
    if (!n) return DF_MOVE_GATHER;
    int phase2 = in_boss_phase2(b);
    int guards[4], ng = 0, others[4], no = 0;
    for (int k = 0; k < n; k++) {
        if (DF_MOVES[foe->moves[us[k]]].guard) guards[ng++] = us[k];
        else others[no++] = us[k];
    }
    int threat = 0;
    if (me->status != DF_STATUS_DROWSE) {
        int pu[4], pn = usable_moves(b, P, b->turn, pu);
        for (int k = 0; k < pn; k++) threat |= DF_MOVES[me->moves[pu[k]]].pow > 0;
    }
    if (ng && !guard_cooling(b, F, b->turn) && threat) {
        double g = b->kind == DF_BK_WILD ? DF_AI_GUARD_WILD : DF_AI_GUARD_TRAINER;
        if (phase2) g += 0.08;
        if (foe->hp < df_stats_of(foe).hp * 0.4) g += 0.08;
        if (rnd(b) < g) return guards[pick(b, ng)];
    }
    int *pool = no ? others : us, np = no ? no : n;
    int best = pool[0];
    double bs = -1;
    for (int k = 0; k < np; k++) {
        double s = score_move(b, foe->moves[pool[k]], phase2);
        if (s > bs) { bs = s; best = pool[k]; }
    }
    int maxCost = 0;
    for (int i = 0; i < foe->nmoves; i++) maxCost = maxi(maxCost, df_battle_cost(b, F, foe->moves[i]));
    if (bs <= 4 && foe->en < mini(DF_EN_MAX, maxCost) && rnd(b) < 0.45) return DF_MOVE_GATHER;
    double noise = b->kind == DF_BK_WILD ? 0.16 : 0.08;
    if (rnd(b) < noise && np > 1) return pool[pick(b, np)];
    return best;
}

static int choose_foe(df_battle *b) { return b->ai == DF_AI_SIMPLE ? choose_foe_simple(b) : choose_foe_game(b); }

/* engine.js chooseAutoPlayerMove：runAutoBattle 替我方挑招（回合数还没加一时调） */
df_choice df_battle_auto_choice(df_battle *b) {
    df_choice ch = {DF_CH_MOVE, DF_MOVE_GATHER, 0, DF_NONE};
    const df_dino *c = act(b, P);
    int us[4], n = usable_moves(b, P, b->turn, us);
    if (!n) return ch;
    int best = us[0];
    double bs = -1;
    for (int k = 0; k < n; k++) {
        const df_move *m = &DF_MOVES[c->moves[us[k]]];
        double s = m->pow > 0 ? estimate_damage(b, P, c->moves[us[k]]) : 3;
        if (m->heal && c->hp < df_stats_of(c).hp * 0.35) s = 32;
        if (m->clears_field != DF_NONE && b->field == m->clears_field && !b->field_cleared) s = 40;
        if (s > bs) { bs = s; best = us[k]; }
    }
    if (rnd(b) < 0.08 && n > 1) ch.idx = (int8_t)us[pick(b, n)];
    else ch.idx = (int8_t)best;
    return ch;
}

/* ---------- 道具、口诀卡 ---------- */

enum { USE_CANCEL, USE_USED, USE_CAUGHT };

static int use_item(df_battle *b, df_choice ch) {
    if (ch.id >= DF_NITEMS || !(b->bag[ch.id] > 0)) return USE_CANCEL;
    const df_item *it = &DF_ITEMS[ch.id];
    if (it->use == DF_USE_CATCH) {
        if (b->kind != DF_BK_WILD) {
            say(b, T(CATCH_NO_TRAINER));
            return USE_CANCEL;
        }
        df_dino *foe = act(b, F);
        int rate = df_foe_catch(foe);
        if (!rate) {
            say(b, T(CATCH_NO_LEGEND));
            return USE_CANCEL;
        }
        b->bag[ch.id]--;
        say(b, T(CATCH_THROW));
        double max = max_hp(foe);
        double a = (((3 * max - 2.0 * foe->hp) * rate * it->ball) / (3 * max)) * (foe->status != DF_NONE ? 1.5 : 1);
        int shakes = 0, ok = 0;
        if (a >= 255) {
            ok = 1;
            shakes = 3;
        } else {
            /* 这里的 pow 跟 JS 的 Math.pow 不保证最后一位相同，极少数临界情况可能差一次晃动 */
            double p = 65536 / pow(255 / a, 0.1875);
            while (shakes < 3 && rnd(b) * 65536 < p) shakes++;
            ok = shakes == 3 && rnd(b) * 65536 < p;
        }
        ev_anim(b, DF_AN_CATCH, F, 0, shakes, ok);
        if (ok) {
            namebuf nm = who(foe);
            ev_text(b, fmt(b, T(CATCH_SUCCESS), "name", nm.s, NULL));
            b->caught = (int8_t)b->active[F];
            return USE_CAUGHT;
        }
        static const int fail[3] = {DF_TX_CATCH_FAIL_0, DF_TX_CATCH_FAIL_1, DF_TX_CATCH_FAIL_2};
        say(b, DF_TXT[fail[mini(shakes, 2)]]);
        return USE_USED;
    }
    int slot = ch.target == DF_NONE ? b->active[P] : ch.target;
    if (slot >= b->n[P]) return USE_CANCEL;
    df_dino *c = &b->party[P][slot];
    namebuf nm = who(c);
    if (it->use == DF_USE_HEAL) {
        int max = max_hp(c);
        if (!alive(c) || c->hp >= max) {
            say(b, T(NO_ITEM));
            return USE_CANCEL;
        }
        b->bag[ch.id]--;
        int from = c->hp;
        c->hp = (uint16_t)mini(max, c->hp + it->amount);
        ev_text(b, fmt(b, T(HEAL_ITEM_OK), "name", nm.s, "item", it->name, NULL));
        if (slot == b->active[P]) {
            ev_anim(b, DF_AN_HEAL, P, 0, 0, 0);
            ev_hp(b, P, slot, from, c->hp);
        }
        ev_text(b, fmt(b, T(HEAL_ITEM_AMT), "name", nm.s, "n", NUMS(c->hp - from), NULL));
        return USE_USED;
    }
    if (it->use == DF_USE_CURE) {
        if (c->status == DF_NONE) {
            say(b, T(NO_ITEM));
            return USE_CANCEL;
        }
        b->bag[ch.id]--;
        c->status = DF_NONE;
        ev_refresh(b);
        ev_text(b, fmt(b, T(CURE_OK), "name", nm.s, NULL));
        return USE_USED;
    }
    return USE_CANCEL;
}

static void use_card(df_battle *b, int id) {
    if (id < 0 || id >= DF_NCARDS || (b->cards_used >> id & 1) || !(b->cards >> id & 1)) return;
    const df_card *k = &DF_CARDS[id];
    b->cards_used |= (uint8_t)(1 << id);
    ev_anim(b, DF_AN_CARD, P, id, 0, 0);
    ev_text(b, fmt(b, T(CARD_USED), "name", k->name, NULL));
    for (int i = 0; i < k->boost.n; i++) {
        int s = k->boost.b[i].stat;
        b->card_boost[s] = (int8_t)(b->card_boost[s] + k->boost.b[i].d);
        ev_anim(b, DF_AN_STAT, P, 1, 0, 0);
        ev_text(b, fmt(b, T(CARD_BOOST), "stat", stat_name(s), NULL));
    }
    if (k->guard) {
        b->guard = k->guard;
        ev_text(b, fmt(b, T(CARD_GUARD), "n", NUMS(k->guard), NULL));
    }
}

/* ---------- 开打、收尾 ---------- */

static int finish(df_battle *b, int outcome) {
    for (int i = 0; i < b->n[P]; i++) b->party[P][i].status = DF_NONE;
    b->fainted[P] = 0;
    b->done = 1;
    b->outcome = (uint8_t)outcome;
    b->need = DF_NEED_DONE;
    df_event *e = ev_push(b, DF_EV_END);
    if (e) e->sub = (uint8_t)outcome;
    return DF_STEP_DONE;
}

static const char *trainer_title(const df_battle *b, const char *dflt) {
    return b->trainer != DF_NONE ? DF_TRAINERS[b->trainer].title : dflt;
}

void df_battle_start(df_battle *b, const df_battle_cfg *cfg) {
    memset(b, 0, sizeof *b);
    b->kind = cfg->kind;
    b->trainer = cfg->trainer < DF_NTRAINERS ? cfg->trainer : DF_NONE;
    b->field = cfg->field != DF_NONE ? cfg->field : b->trainer != DF_NONE ? DF_TRAINERS[b->trainer].field : DF_NONE;
    b->ai = cfg->ai;
    b->auto_switch = cfg->auto_switch;
    b->no_lose = cfg->no_lose;
    b->legend_cap = cfg->legend_cap;
    b->exp_mul = cfg->exp_mul ? cfg->exp_mul : 1;
    b->n[P] = cfg->nparty > DF_PARTY_MAX ? DF_PARTY_MAX : cfg->nparty;
    memcpy(b->party[P], cfg->party, sizeof(df_dino) * b->n[P]);
    if (cfg->nfoes) {
        b->n[F] = cfg->nfoes > DF_PARTY_MAX ? DF_PARTY_MAX : cfg->nfoes;
        memcpy(b->party[F], cfg->foes, sizeof(df_dino) * b->n[F]);
    } else if (b->trainer != DF_NONE) {
        const df_trainer *t = &DF_TRAINERS[b->trainer];
        b->n[F] = t->nparty;
        for (int i = 0; i < t->nparty; i++) b->party[F][i] = df_make_foe(t->party[i].sp, t->party[i].level, cfg->kind != DF_BK_TRAINER);
    }
    memcpy(b->bag, cfg->bag, sizeof b->bag);
    b->cards = cfg->cards;
    b->has_innov = cfg->has_innov;
    memcpy(b->innov, cfg->innov, sizeof b->innov);
    b->caught = -1;
    b->rng = cfg->seed ? cfg->seed : 1;
    int fa = first_alive(b, P);
    b->active[P] = (uint8_t)(fa < 0 ? 0 : fa);
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < b->n[s]; i++) b->party[s][i].en = DF_EN_MAX;
    add_part(b, b->active[P]);
    b->ever_out |= (uint8_t)(1 << b->active[P]);
    b->need = DF_NEED_ACTION;

    /* 开场：runBattle 里的几句 */
    ev_anim(b, DF_AN_INTRO, P, 0, 0, 0);
    namebuf fn = who(act(b, F));
    if (b->kind == DF_BK_WILD) {
        ev_text(b, fmt(b, T(WILD_APPEAR), "name", fn.s, NULL));
    } else {
        ev_text(b, fmt(b, T(TRAINER_CHALLENGE), "title", trainer_title(b, T(X_RIVAL)), NULL));
        ev_text(b, fmt(b, T(TRAINER_SEND), "title", trainer_title(b, T(X_RIVAL)), "name", fn.s, NULL));
    }
    ev_anim(b, DF_AN_SEND, F, 0, 0, 0);
    if (b->field < DF_NFIELDS)
        ev_text(b, fmt(b, T(FIELD_INTRO), "name", DF_FIELDS[b->field].name, "desc", DF_FIELDS[b->field].desc, NULL));
    namebuf pn = who(act(b, P));
    ev_text(b, fmt(b, T(PLAYER_SEND), "name", pn.s, NULL));
    ev_anim(b, DF_AN_SEND, P, 0, 0, 0);
}

int df_battle_caught(const df_battle *b, df_dino *out) {
    if (b->outcome != DF_OUT_CAUGHT || b->caught < 0) return 0;
    *out = b->party[F][b->caught];
    return 1;
}

/* stepBattle 里的 checkFaintsSync。返回 DF_OUT_WIN / DF_OUT_LOSE，-1 是停下等玩家换人，0 接着打 */
static int check_faints(df_battle *b) {
    df_dino *foe = act(b, F);
    if (!alive(foe) && !(b->fainted[F] >> b->active[F] & 1)) {
        b->fainted[F] |= (uint8_t)(1 << b->active[F]);
        ev_anim(b, DF_AN_FAINT, F, 0, 0, 0);
        namebuf nm = who(foe);
        ev_text(b, fmt(b, T(FAINT_FOE), "name", nm.s, NULL));
        award_exp(b, foe);
        int next = first_alive(b, F);
        if (next < 0) {
            if (b->kind == DF_BK_TRAINER && b->trainer != DF_NONE) {
                ev_text(b, fmt(b, T(TRAINER_WIN), "title", DF_TRAINERS[b->trainer].title, NULL));
                b->money = DF_TRAINERS[b->trainer].money;
                if (b->money) ev_text(b, fmt(b, T(TRAINER_MONEY), "money", NUMS((long)b->money), NULL));
            }
            return DF_OUT_WIN;
        }
        b->active[F] = (uint8_t)next;
        fresh_vol(&b->vol[F]);
        b->skip_foe = 1;
        namebuf nn = who(act(b, F));
        ev_text(b, fmt(b, T(TRAINER_SEND_NEXT), "title", trainer_title(b, T(X_FOE_SIDE)), "name", nn.s, NULL));
        ev_anim(b, DF_AN_SEND, F, 0, 0, 0);
        b->nparts = 0;
        add_part(b, b->active[P]);
    }
    df_dino *me = act(b, P);
    if (!alive(me) && !(b->fainted[P] >> b->active[P] & 1)) {
        b->fainted[P] |= (uint8_t)(1 << b->active[P]);
        ev_anim(b, DF_AN_FAINT, P, 0, 0, 0);
        namebuf nm = who(me);
        ev_text(b, fmt(b, T(FAINT_PLAYER), "name", nm.s, NULL));
        int nxt = first_alive(b, P);
        if (nxt < 0) {
            say(b, T(ALL_FAINT));
            return DF_OUT_LOSE;
        }
        if (!b->auto_switch) {
            b->need = DF_NEED_SWITCH;
            return -1;
        }
        do_switch(b, nxt, 1);
        b->skip_foe = 1;
    }
    return 0;
}

/* 回合末结算，再看一次有没有累趴的 */
static int finish_turn(df_battle *b) {
    end_of_turn(b);
    int res = check_faints(b);
    if (res > 0) return finish(b, res);
    return DF_STEP_OK;
}

int df_battle_step(df_battle *b, df_choice ch) {
    b->nev = b->evpos = 0;
    b->ntext = 0;
    b->ev_lost = 0;
    if (b->done) return DF_STEP_DONE;

    /* 停在「选一只顶上」：换上来，这回合剩下的照走 */
    if (b->need == DF_NEED_SWITCH) {
        if (ch.type != DF_CH_SWITCH || ch.idx < 0 || ch.idx >= b->n[P] || !alive(&b->party[P][ch.idx])) {
            say(b, T(SWITCH_DOWN));
            return DF_STEP_CANCEL;
        }
        b->need = DF_NEED_ACTION;
        do_switch(b, ch.idx, 1);
        b->skip_foe = 1;
        if (b->pend_eot) {
            b->pend_eot = 0;
            return finish_turn(b);
        }
        return DF_STEP_OK;
    }

    if (ch.type == DF_CH_CARD) {
        if (b->ai == DF_AI_GAME) { /* runBattle 先替对方挑了招才看玩家选的是什么 */
            b->turn++;
            choose_foe(b);
            b->turn--;
        }
        use_card(b, ch.id);
        return DF_STEP_OK;
    }
    if (ch.type == DF_CH_SWITCH) {
        if (ch.idx < 0 || ch.idx >= b->n[P]) return DF_STEP_CANCEL;
        if (ch.idx == b->active[P]) { say(b, T(SWITCH_SAME)); return DF_STEP_CANCEL; }
        if (!alive(&b->party[P][ch.idx])) { say(b, T(SWITCH_DOWN)); return DF_STEP_CANCEL; }
    }

    b->turn++;
    int fidx = choose_foe(b);
    b->skip_foe = 0;

    if (ch.type == DF_CH_RUN) {
        if (b->kind != DF_BK_WILD) {
            say(b, b->trainer != DF_NONE && DF_TRAINERS[b->trainer].boss ? T(CANT_RUN_BOSS) : T(CANT_RUN_TRAINER));
            b->turn--;
            return DF_STEP_CANCEL;
        }
        b->run_tries++;
        double ps = eff_stat(b, P, DF_STAT_SPD), fs = eff_stat(b, F, DF_STAT_SPD);
        if (ps >= fs || rnd(b) < 0.4 + 0.15 * b->run_tries) {
            say(b, T(RUN_OK));
            return finish(b, DF_OUT_RUN);
        }
        say(b, T(RUN_FAIL));
    } else if (ch.type == DF_CH_ITEM) {
        int r = use_item(b, ch);
        if (r == USE_CAUGHT) return finish(b, DF_OUT_CAUGHT);
        if (r == USE_CANCEL) {
            b->turn--;
            return DF_STEP_CANCEL;
        }
    } else if (ch.type == DF_CH_SWITCH) {
        do_switch(b, ch.idx, 0);
    }

    /* setActs */
    b->act_kind[P] = b->act_kind[F] = ACT_NONE;
    if (ch.type == DF_CH_MOVE) {
        int id = move_id_of(b, P, ch.idx);
        if (id >= 0) { b->act_kind[P] = (uint8_t)kind_of_move(&DF_MOVES[id]); b->act_slot[P] = b->active[P]; }
    }
    {
        int id = move_id_of(b, F, fidx);
        if (id >= 0) { b->act_kind[F] = (uint8_t)kind_of_move(&DF_MOVES[id]); b->act_slot[F] = b->active[F]; }
    }

    /* 出手顺序：守御先出；都不是或都是守御就比脚程，一样快抛硬币 */
    int order_side[2], order_idx[2], order_slot[2], no = 0;
    if (ch.type == DF_CH_MOVE) { order_side[no] = P; order_idx[no] = ch.idx; order_slot[no] = b->active[P]; no++; }
    order_side[no] = F; order_idx[no] = fidx; order_slot[no] = b->active[F]; no++;
    if (no == 2) {
        int pd = act_kind(b, order_side[0]) == ACT_DEF, fd = act_kind(b, order_side[1]) == ACT_DEF;
        int rev = 0;
        if (pd != fd) {
            rev = fd;
        } else {
            df_dino *me = act(b, P);
            double ps = eff_stat(b, P, DF_STAT_SPD), fs = eff_stat(b, F, DF_STAT_SPD);
            int boss = (b->trainer != DF_NONE && DF_TRAINERS[b->trainer].boss) || DF_SPECIES[act(b, F)->sp].legend;
            int ambush = b->turn == 1 && boss && has_value(me, DF_VALUE_AMBUSH);
            if (ambush) value_say_tx(b, b->active[P], DF_VALUE_AMBUSH, T(VALUE_AMBUSH));
            else if (fs > ps || (fs == ps && rnd(b) < 0.5)) rev = 1;
        }
        if (rev) {
            int t;
            t = order_side[0]; order_side[0] = order_side[1]; order_side[1] = t;
            t = order_idx[0]; order_idx[0] = order_idx[1]; order_idx[1] = t;
            t = order_slot[0]; order_slot[0] = order_slot[1]; order_slot[1] = t;
        }
    }

    for (int k = 0; k < no; k++) {
        int side = order_side[k];
        if (b->active[side] != order_slot[k]) continue;
        if (side == F && b->skip_foe) continue;
        if (!alive(act(b, side)) || !alive(act(b, OTHER(side)))) continue;
        do_move(b, side, order_idx[k]);
        int res = check_faints(b);
        if (res > 0) return finish(b, res);
        if (res < 0) {
            /* 等玩家换人；这回合剩下的出招都会跳过（换上来的不是原来那只，对方被 skip_foe 拦住），只剩回合末 */
            b->pend_eot = 1;
            return DF_STEP_OK;
        }
    }
    return finish_turn(b);
}
