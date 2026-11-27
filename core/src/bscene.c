/* 对战画面，见 df_bscene.h。
 * 照原版 port-src/battle/scene.js 的横屏布局缩到 240×160：上面是战场（天、远山、地面、两块踏台、
 * 两只恐龙、两张血条牌），下面一条是话框或按钮。规则在 battle.c，这里只播事件、收点按。
 *
 * 播法：df_battle_step 一次吐出一串事件，这里一个个取出来，动画播完、字点过了再取下一个；
 * 取完了看 B.need：要出招就亮四个按钮，要换人就弹队伍名单，打完就收尾。
 * 道具、换龙、学招都借选项框（menu.c）弹在战场上面。 */
#include "df_bscene.h"
#include "df_battle.h"
#include "df_game.h"
#include "df_gfx.h"
#include "df_text.h"
#include "df_menu.h"
#include "df_voxel.h"
#include "df_bfx.h"
#include "assets.h"
#include <stdio.h>
#include <string.h>

/* ---------- 布局 ---------- */
#define ARENA_H 106
#define DECK_Y 106
#define FOE_CX 176
#define FOE_BASE 64
#define PL_CX 62
#define PL_BASE 104
#define LINE 14

static const uint16_t INK = DF_RGB(0x36, 0x26, 0x1a), INK_SH = DF_RGB(0xd8, 0xcc, 0xb4);
static const uint16_t DIM = DF_RGB(0x8a, 0x76, 0x60);
static const uint16_t NAME = DF_RGB(0xff, 0xf8, 0xea), NAME_SH = DF_RGB(0x3a, 0x22, 0x14);
static const uint16_t HP_G = DF_RGB(0x48, 0xb8, 0x68), HP_Y = DF_RGB(0xe0, 0xa8, 0x28), HP_R = DF_RGB(0xd8, 0x48, 0x38);
static const uint16_t GOLD = DF_RGB(0xe0, 0xa0, 0x30), PIP_OFF = DF_RGB(0xc8, 0xbb, 0xa2);
static const uint16_t EXP_C = DF_RGB(0x58, 0x98, 0xd8), BAR_BG = DF_RGB(0x4a, 0x2e, 0x1b);

/* 原版 BG_THEMES，顺序跟地图的 pal（DF_PAL_*）一样：天上、天下、远山、地面、踏台、踏台边 */
#define C(h) DF_RGB(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)
static const uint16_t THEME[9][6] = {
    {C(0xf0b878), C(0xf7d8a8), C(0xc89264), C(0xd4b483), C(0xe6caa0), C(0x9a7248)}, /* lawn */
    {C(0x704e38), C(0x9a6e4e), C(0x5c3c28), C(0x8c6646), C(0xb08860), C(0x4a2e1b)}, /* office */
    {C(0x423a5c), C(0x6e5e88), C(0x342c48), C(0x645c7a), C(0x8a82a2), C(0x282238)}, /* gym1 */
    {C(0xc8603c), C(0xe89660), C(0x9e4428), C(0xcc8852), C(0xe2a874), C(0x702e1c)}, /* gym2 */
    {C(0x86c6d8), C(0xc6e6ee), C(0x5898b0), C(0xe4cf9e), C(0xf0dfb8), C(0x9e8860)}, /* beach */
    {C(0x485c6a), C(0x7a909e), C(0x344450), C(0x5e707e), C(0x8496a4), C(0x24303a)}, /* stage */
    {C(0x682c22), C(0xa44c34), C(0x481c16), C(0x58322a), C(0x7c483c), C(0x2c1410)}, /* factory */
    {C(0x8894a0), C(0xb8c4ce), C(0x66727e), C(0xc4ccd4), C(0xdce2e8), C(0x505a66)}, /* lab */
    {C(0x282242), C(0x4c3e74), C(0x1c1830), C(0x3c345c), C(0x5e5284), C(0x141024)}, /* expo */
};
#undef C

static const df_img *const SHEETS[3] = {&img_dinos_dinos_early, &img_dinos_dinos_wild, &img_dinos_dinos_legends};
static const char *const CMD[4] = {"出招", "道具", "换龙", "逃跑"};

/* ---------- 状态 ---------- */
enum { PH_PLAY, PH_CMD, PH_MOVES, PH_MENU, PH_END };
enum { MN_BAG, MN_PARTY, MN_FORCED, MN_LEARN };

/* 画面上显示的那只（跟规则里的状态分开：规则一步就算完了，画面要慢慢播） */
typedef struct {
    int vis, slot;
    df_dino d;
    int hp, hp_from, hp_to, maxhp;
    uint32_t exp, exp_from, exp_to;
} dview;

static df_battle B;
static int n_forced, n_learn; /* 测试计数 */
static struct {
    int active, outcome, caught_sp;
    uint32_t money;
} R;

static struct {
    int phase, bg;
    dview v[2];
    /* 正在播的事件 */
    df_event e;
    int has_e, text_stage;
    uint32_t ms, dur;
    /* 话框 */
    const char *msg;
    int msg_wait;
    /* 按钮 */
    int press, sel;      /* 按着第几块；招式栏选中的第几块（-1 没选） */
    int mn;              /* 开着的是哪种选项框 */
    int learn_slot, learn_move;
    char opt[8][64];
    const char *optp[8];
    int opt_val[8];
    /* 触摸 */
    int was_down, lx, ly;
    uint32_t end_ms, intro_ms, clock;
    int32_t built[2];      /* 3D 模型眼下搭的是哪只（见 vox_key），-1 没搭 */
} S;

/* sin（度），×127 */
static int isin_deg(int deg)
{
    deg %= 360;
    if (deg < 0) deg += 360;
    int k = deg % 180, v = k <= 90 ? k : 180 - k; /* 0..90 */
    int s = v * (180 - v) * 127 / 8100;          /* 抛物线近似 sin，够看 */
    return deg < 180 ? s : -s;
}

/* 3D 恐龙：放出来的那只跟上回搭的不一样就重搭 */
static void vox_sync(int side)
{
    const df_dino *d = &S.v[side].d;
    uint32_t seed = d->uid ? d->uid : (uint32_t)(d->sp * 131 + d->level); /* 野生的没编号：按物种和等级 */
    int32_t key = (int32_t)((d->sp | (d->shiny ? 1 << 8 : 0) | (d->deco << 9) | (seed << 13)) & 0x7FFFFFFF);
    if (S.built[side] == key) return;
    if (vox_build(side, d->sp, d->shiny, d->deco, seed)) S.built[side] = key;
}

/* ---------- 小工具 ---------- */

static int isqrt(int n)
{
    int r = 0;
    while ((r + 1) * (r + 1) <= n) r++;
    return r;
}

static void ellipse(int cx, int cy, int rx, int ry, uint16_t c)
{
    for (int dy = -ry; dy <= ry; dy++) {
        int w = rx * isqrt(ry * ry - dy * dy) / ry;
        gfx_rect(cx - w, cy + dy, w * 2 + 1, 1, c);
    }
}

static void box(int x, int y, int w, int h) { gfx_nine(&img_ui_nine_paper, x, y, w, h, 7); }

static void bar(int x, int y, int w, int h, int num, int den, uint16_t c)
{
    gfx_rect(x - 1, y - 1, w + 2, h + 2, BAR_BG);
    gfx_rect(x, y, w, h, DF_RGB(0x5a, 0x48, 0x3a));
    int f = den > 0 ? w * num / den : 0;
    if (f < 0) f = 0;
    if (f > w) f = w;
    if (num > 0 && f == 0) f = 1;
    gfx_rect(x, y, f, h, c);
}

static void text_ink(int x, int y, const char *s, uint16_t c) { text_draw_shadow(x, y, s, -1, c, INK_SH, -1); }

static void text_right(int rx, int y, const char *s, uint16_t c) { text_ink(rx - text_width(s, -1), y, s, c); }

static uint32_t exp_at(int lv) { return lv <= DF_MAX_LEVEL + 1 ? DF_EXP_FOR_LEVEL[lv] : DF_EXP_FOR_LEVEL[DF_MAX_LEVEL + 1]; }

static int exp_ratio256(const dview *v)
{
    if (v->d.level >= DF_MAX_LEVEL) return 256;
    uint32_t a = exp_at(v->d.level), z = exp_at(v->d.level + 1);
    if (z <= a || v->exp <= a) return 0;
    uint32_t r = (v->exp - a) * 256 / (z - a);
    return r > 256 ? 256 : (int)r;
}

/* ---------- 画面上那只跟规则对齐 ---------- */

static void view_set(int side, int slot)
{
    dview *v = &S.v[side];
    v->slot = slot;
    v->d = B.party[side][slot];
    if (side == DF_SIDE_FOE) game_mark_seen(v->d.sp);
    vox_sync(side);
    v->maxhp = df_stats_of(&v->d).hp;
    v->hp = v->hp_to = v->d.hp;
    v->exp = v->exp_to = v->d.exp;
}

/* 这一步后面还有这只的血量、经验、升级事件：先显示事件开始前的样子 */
static void view_rewind(int side, int slot)
{
    dview *v = &S.v[side];
    int got_hp = 0, got_exp = 0, got_lv = 0;
    for (int i = B.evpos; i < B.nev; i++) {
        const df_event *e = &B.ev[i];
        if (e->side != side || e->slot != slot) continue;
        if (e->kind == DF_EV_HP && !got_hp) { v->hp = v->hp_to = e->a; got_hp = 1; }
        if (e->kind == DF_EV_EXP && side == DF_SIDE_PLAYER && !got_exp) { v->exp = v->exp_to = (uint32_t)e->a; got_exp = 1; }
        if (e->kind == DF_EV_LEVELUP && side == DF_SIDE_PLAYER && !got_lv) {
            v->d.level = (uint8_t)(e->a - 1);
            v->maxhp = df_stats_of(&v->d).hp;
            got_lv = 1;
        }
    }
}

static void view_sync(int side)
{
    view_set(side, B.active[side]);
    S.v[side].vis = S.v[side].d.hp > 0;
}

/* ---------- 播事件 ---------- */

static void decide(void);

static void show_text(const char *s)
{
    S.msg = s && *s ? s : S.msg;
    S.msg_wait = 1;
    S.text_stage = 1;
    S.ms = 0;
}

static void begin_event(void)
{
    df_event *e = &S.e;
    dview *v = &S.v[e->side & 1];
    S.ms = 0;
    S.dur = 0;
    S.text_stage = 0;
    switch (e->kind) {
    case DF_EV_TEXT:
        show_text(df_battle_text(&B, e));
        return;
    case DF_EV_ANIM:
        switch (e->sub) {
        case DF_AN_INTRO: S.dur = 300; break;
        case DF_AN_SEND:
            view_set(e->side, e->slot);
            view_rewind(e->side, e->slot);
            v->vis = 1;
            S.dur = 300;
            break;
        case DF_AN_RECALL: S.dur = 250; break;
        case DF_AN_FAINT: S.dur = 450; break;
        case DF_AN_ATTACK: S.dur = vox_ready(e->side) ? 620 : 260; break;
        case DF_AN_HIT: S.dur = vox_ready(e->side) ? 420 : 320; break;
        case DF_AN_CATCH: S.dur = 360 * (uint32_t)(e->a + 1); break;
        default: S.dur = 300; break;
        }
        switch (e->sub) { /* 特效和打击感 */
        case DF_AN_SEND: fx_land(e->side); break;
        case DF_AN_FAINT: fx_faint(e->side); break;
        case DF_AN_ATTACK: fx_attack(e->side, DF_MOVES[e->arg].type, S.dur); break;
        case DF_AN_HIT: fx_hit(e->side, e->b, e->arg); break;
        case DF_AN_GUARD: fx_guard(e->side, e->a); break;
        case DF_AN_HEAL: fx_heal(e->side); break;
        case DF_AN_GATHER: fx_gather(e->side); break;
        case DF_AN_STAT: fx_stat(e->side, e->arg); break;
        case DF_AN_STATUS: fx_status(e->side, e->arg); break;
        case DF_AN_BUFF: fx_burst(e->side, DF_RGB(0xff, 0xe8, 0xa0)); break;
        case DF_AN_SPIRIT: fx_burst(e->side, DF_RGB(0xff, 0xc8, 0x50)); break;
        case DF_AN_CARD: fx_burst(e->side, DF_RGB(0xa0, 0xd8, 0xff)); break;
        case DF_AN_MARK: fx_burst(e->side, DF_RGB(0xd0, 0x60, 0x40)); break;
        default: break;
        }
        break;
    case DF_EV_HP:
        if (v->slot == e->slot) {
            v->hp_from = e->a;
            v->hp_to = e->b;
            v->hp = e->a;
            S.dur = 420;
            fx_hp(e->side, e->a, e->b);
        }
        break;
    case DF_EV_REFRESH:
        for (int s = 0; s < 2; s++) {
            const df_dino *d = &B.party[s][S.v[s].slot];
            S.v[s].d.status = d->status;
            S.v[s].d.en = d->en;
        }
        break;
    case DF_EV_EXP:
        if (e->side == DF_SIDE_PLAYER && S.v[0].slot == e->slot) {
            S.v[0].exp_from = (uint32_t)e->a;
            S.v[0].exp_to = (uint32_t)e->b;
            S.dur = 480;
        }
        break;
    case DF_EV_LEVELUP:
        if (e->side == DF_SIDE_PLAYER && S.v[0].slot == e->slot) {
            int old = S.v[0].maxhp;
            S.v[0].d.level = (uint8_t)e->a;
            S.v[0].maxhp = df_stats_of(&S.v[0].d).hp;
            S.v[0].hp += S.v[0].maxhp - old;
            if (S.v[0].hp > S.v[0].maxhp) S.v[0].hp = S.v[0].maxhp;
            S.v[0].hp_to = S.v[0].hp;
            S.dur = 200;
        }
        break;
    default: break;
    }
    if (S.dur == 0 && e->text != DF_TEXT_NONE) show_text(df_battle_text(&B, e));
}

/* 这个事件播完了 */
static void end_event(void)
{
    df_event *e = &S.e;
    dview *v = &S.v[e->side & 1];
    if (e->kind == DF_EV_ANIM) {
        if (e->sub == DF_AN_FAINT || e->sub == DF_AN_RECALL) v->vis = 0;
        if (e->sub == DF_AN_CATCH && e->b) v->vis = 0;
    }
    if (e->kind == DF_EV_HP) v->hp = v->hp_to;
    if (e->kind == DF_EV_EXP && e->side == DF_SIDE_PLAYER && S.v[0].slot == e->slot) S.v[0].exp = S.v[0].exp_to;
    S.has_e = 0;
}

static void learn_menu(void);

static void next_event(void)
{
    while (df_battle_pop(&B, &S.e)) {
        S.has_e = 1;
        begin_event();
        if (S.dur || S.text_stage) return;
        /* 学招问句：字说完弹选项框（字已经在上面 show_text 了） */
        end_event();
    }
    decide();
}

/* ---------- 选项框 ---------- */

static void open_menu(int kind, const char *title, int n)
{
    for (int i = 0; i < n; i++) S.optp[i] = S.opt[i];
    menu_open(title, S.optp, n);
    S.mn = kind;
    S.phase = PH_MENU;
}

static void party_menu(int forced)
{
    int k = 0;
    char nm[32];
    for (int i = 0; i < B.n[0] && k < 7; i++) {
        const df_dino *d = &B.party[0][i];
        int mx = df_stats_of(d).hp;
        const char *tag = i == B.active[0] ? "　出战中" : d->hp == 0 ? "　累趴" : "";
        snprintf(S.opt[k], sizeof S.opt[k], "%s　%d级　体力 %d/%d%s", df_dino_name(d, nm, sizeof nm), d->level, d->hp, mx, tag);
        S.opt_val[k++] = i;
    }
    if (!forced) { snprintf(S.opt[k], sizeof S.opt[k], "返回"); S.opt_val[k++] = -1; }
    open_menu(forced ? MN_FORCED : MN_PARTY, forced ? "换谁上场？" : "换龙", k);
}

static void bag_menu(void)
{
    int k = 0;
    for (int i = 0; i < DF_NITEMS && k < 7; i++) {
        if (!B.bag[i]) continue;
        snprintf(S.opt[k], sizeof S.opt[k], "%s　×%d", DF_ITEMS[i].name, B.bag[i]);
        S.opt_val[k++] = i;
    }
    snprintf(S.opt[k], sizeof S.opt[k], "返回");
    S.opt_val[k++] = -1;
    open_menu(MN_BAG, k == 1 ? "没有能用的道具" : "用哪样道具？", k);
}

static void learn_menu(void)
{
    const df_dino *d = &B.party[0][S.learn_slot];
    int k = 0;
    for (int m = 0; m < d->nmoves && m < 4; m++) {
        snprintf(S.opt[k], sizeof S.opt[k], "换掉「%s」", DF_MOVES[d->moves[m]].name);
        S.opt_val[k++] = m;
    }
    snprintf(S.opt[k], sizeof S.opt[k], "不学「%s」", DF_MOVES[S.learn_move].name);
    S.opt_val[k++] = -1;
    open_menu(MN_LEARN, "招满了，换掉哪一招？", k);
}

static void act(df_choice c)
{
    S.phase = PH_PLAY;
    S.msg = NULL;
    df_battle_step(&B, c);
    next_event();
}

static void picked(int i)
{
    int val = S.opt_val[i];
    switch (S.mn) {
    case MN_BAG:
        if (val < 0) { S.phase = PH_CMD; return; }
        act((df_choice){DF_CH_ITEM, 0, (uint8_t)val, DF_NONE});
        return;
    case MN_PARTY:
        if (val < 0) { S.phase = PH_CMD; return; }
        if (val == B.active[0]) { S.phase = PH_CMD; return; }
        act((df_choice){DF_CH_SWITCH, (int8_t)val, 0, 0});
        return;
    case MN_FORCED:
        act((df_choice){DF_CH_SWITCH, (int8_t)val, 0, 0});
        return;
    case MN_LEARN:
        S.phase = PH_PLAY;
        df_battle_learn(&B, S.learn_slot, S.learn_move, val);
        next_event();
        return;
    }
}

/* 事件播完了，看接下来轮到谁 */
static void decide(void)
{
    S.has_e = 0;
    if (B.need == DF_NEED_DONE) {
        S.phase = PH_END;
        S.end_ms = 0;
        return;
    }
    view_sync(0);
    view_sync(1);
    if (B.need == DF_NEED_SWITCH) { n_forced++; party_menu(1); return; }
    S.phase = PH_CMD;
    S.msg = NULL;
    S.sel = -1;
}

/* ---------- 开始、收尾 ---------- */

static void finish(void)
{
    /* 队伍、行囊写回去 */
    for (int i = 0; i < G.nparty && i < B.n[0]; i++) G.party[i] = B.party[0][i];
    memcpy(G.bag, B.bag, sizeof G.bag);
    R.outcome = B.outcome;
    R.money = B.outcome == DF_OUT_WIN ? B.money : 0;
    G.money += R.money;
    R.caught_sp = DF_NONE;
    df_dino c;
    if (B.outcome == DF_OUT_CAUGHT && df_battle_caught(&B, &c)) {
        c.uid = G.next_uid++;
        c.foe = 0;
        R.caught_sp = c.sp;
        game_mark_caught(c.sp);
        if (G.nparty < DF_PARTY_MAX) G.party[G.nparty++] = c;
        else if (G.nbox < DF_BOX_MAX) G.box[G.nbox++] = c;
    }
    R.active = 0;
}

void bs_start(const df_fight *f)
{
    static df_battle_cfg cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.kind = f->wild ? DF_BK_WILD : f->gym ? DF_BK_GYM : DF_BK_TRAINER;
    cfg.trainer = f->wild ? DF_NONE : f->who;
    cfg.field = f->wild ? DF_NONE : DF_TRAINERS[f->who].field;
    cfg.ai = DF_AI_GAME;
    cfg.auto_switch = 0;
    cfg.no_lose = f->no_lose;
    memcpy(cfg.party, G.party, sizeof cfg.party);
    cfg.nparty = G.nparty;
    if (f->wild) {
        cfg.foes[0] = df_make_foe(f->who, f->level, 1);
        /* 异色：32 只里碰上 1 只。另算一个数，不动对战用的随机数 */
        uint32_t h = (G.seed ^ (G.next_uid * 2654435761u)) * 2246822519u;
        cfg.foes[0].shiny = (h >> 27) == 0;
        cfg.nfoes = 1;
    }
    cfg.seed = G.seed++;
    cfg.legend_cap = -1;
    cfg.exp_mul = 1;
    memcpy(cfg.bag, G.bag, sizeof cfg.bag);
    df_battle_start(&B, &cfg);

    memset(&S, 0, sizeof S);
    fx_reset();
    S.built[0] = S.built[1] = -1;
    S.bg = f->bg < 9 ? f->bg : 0;
    S.press = S.sel = -1;
    S.v[0].slot = S.v[1].slot = -1;
    view_set(1, B.active[1]);
    view_rewind(1, B.active[1]);
    S.v[1].vis = 1;
    view_set(0, B.active[0]);
    S.v[0].vis = 0; /* 放出来时再露面 */
    S.phase = PH_PLAY;
    R.active = 1;
    next_event();
}

/* ---------- 每帧 ---------- */

typedef struct { int x, y, w, h; } rect;
static int in(rect r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

static rect cmd_rect(int i) { return (rect){98 + (i & 1) * 71, DECK_Y + 2 + (i >> 1) * 26, 69, 24}; }
static rect move_rect(int i) { return (rect){2 + (i % 3) * 79, DECK_Y + 2 + (i / 3) * 26, 78, 24}; }
static const rect BACK = {198, 2, 40, 20};
static int move_idx(int slot) { return slot < 4 ? slot : slot == 4 ? DF_MOVE_GATHER : DF_MOVE_BRACE; }
static int move_id(int slot)
{
    if (slot == 4) return DF_MV_GATHER;
    if (slot == 5) return DF_MV_BRACE;
    const df_dino *d = df_battle_active(&B, 0);
    return slot < d->nmoves ? d->moves[slot] : -1;
}

static void tap_cmd(int x, int y)
{
    for (int i = 0; i < 4; i++) {
        if (!in(cmd_rect(i), x, y)) continue;
        if (i == 0) { S.phase = PH_MOVES; S.sel = -1; }
        if (i == 1) bag_menu();
        if (i == 2) party_menu(0);
        if (i == 3) act((df_choice){DF_CH_RUN, 0, 0, 0});
        return;
    }
}

static const char *why_msg;
static void tap_moves(int x, int y)
{
    if (in(BACK, x, y)) { S.phase = PH_CMD; return; }
    for (int i = 0; i < 6; i++) {
        if (!in(move_rect(i), x, y)) continue;
        if (move_id(i) < 0) return;
        if (S.sel != i) { S.sel = i; return; } /* 先选中看说明，再点一次出招 */
        int why = df_battle_why(&B, DF_SIDE_PLAYER, move_idx(i));
        if (why != DF_WHY_OK) { why_msg = df_battle_why_say(why); return; }
        act((df_choice){DF_CH_MOVE, (int8_t)move_idx(i), 0, 0});
        return;
    }
}

static int auto_play;
void bs_debug_counts(int *sw, int *learn) { *sw = n_forced; *learn = n_learn; }
void bs_debug_auto(int on) { auto_play = on; }

/* 测试用：替玩家点 */
static void auto_step(void)
{
    if (S.phase == PH_CMD || S.phase == PH_MOVES) { act(df_battle_auto_choice(&B)); return; }
    if (S.phase != PH_MENU) return;
    int n = menu_debug_count(), pick = n - 1;
    if (S.mn == MN_FORCED)
        for (int i = 0; i < n; i++) {
            int v = S.opt_val[i];
            if (v >= 0 && B.party[0][v].hp > 0 && v != B.active[0]) { pick = i; break; }
        }
    menu_debug_pick(pick);
}

void bs_update(uint32_t dt, const df_touch *t)
{
    if (!R.active) return;
    if (auto_play) {
        if (S.phase == PH_PLAY && S.has_e) S.ms += 100000; /* 动画、字一下过去 */
        else auto_step();
        if (S.phase == PH_PLAY && S.has_e && S.text_stage) { S.was_down = 1; t = NULL; } /* 当作刚松手 */
    }
    int stopped = fx_update(dt);
    S.clock += dt;
    if (S.intro_ms < 400) S.intro_ms += dt;
    int down = t && t->down;
    int tapped = S.was_down && !down;
    if (down) { S.lx = t->x; S.ly = t->y; }
    S.was_down = down;

    switch (S.phase) {
    case PH_PLAY:
        if (!S.has_e) { next_event(); break; }
        if (!stopped) S.ms += dt; /* 顿帧时动画停住 */
        if (!S.text_stage) {
            if (S.ms < S.dur) break;
            /* 动画播完：有字的接着说 */
            if (S.e.text != DF_TEXT_NONE && S.e.kind != DF_EV_TEXT) { show_text(df_battle_text(&B, &S.e)); break; }
            end_event();
            next_event();
            break;
        }
        /* 说话：点一下往下，放着不管 2.5 秒也往下 */
        if ((tapped && S.ms > 150) || S.ms > 2500) {
            S.msg_wait = 0;
            if (S.e.kind == DF_EV_LEARN && S.e.sub == DF_LEARN_ASK) {
                S.learn_slot = S.e.slot;
                S.learn_move = S.e.arg;
                S.has_e = 0;
                n_learn++;
                learn_menu();
                break;
            }
            end_event();
            next_event();
        }
        break;
    case PH_CMD:
        S.press = -1;
        if (down) for (int i = 0; i < 4; i++) if (in(cmd_rect(i), S.lx, S.ly)) S.press = i;
        if (tapped) tap_cmd(S.lx, S.ly);
        break;
    case PH_MOVES:
        S.press = -1;
        if (down) for (int i = 0; i < 6; i++) if (in(move_rect(i), S.lx, S.ly)) S.press = i;
        if (tapped) { why_msg = NULL; tap_moves(S.lx, S.ly); }
        break;
    case PH_MENU:
        menu_touch(down, tapped, S.lx, S.ly);
        { int i = menu_take(); if (i >= 0) picked(i); }
        break;
    case PH_END:
        S.end_ms += dt;
        if (S.end_ms > 500) finish();
        break;
    }
}

/* ---------- 画 ---------- */

static void draw_arena(void)
{
    const uint16_t *th = THEME[S.bg];
    int sky_mid = ARENA_H / 4, horizon = ARENA_H * 44 / 100;
    gfx_rect(0, 0, DF_W, sky_mid, th[0]);
    gfx_rect(0, sky_mid, DF_W, horizon - sky_mid, th[1]);
    for (int hx = -10; hx < DF_W; hx += 58) {
        gfx_rect(hx, horizon - 12, 42, 14, th[2]);
        gfx_rect(hx + 9, horizon - 20, 21, 8, th[2]);
    }
    gfx_rect(0, horizon, DF_W, ARENA_H - horizon, th[3]);
    uint16_t stripe = gfx_mix(th[3], 0, 20);
    for (int gy = horizon + 14; gy < ARENA_H; gy += 16) gfx_rect(0, gy, DF_W, 2, stripe);
    ellipse(FOE_CX, FOE_BASE - 2, 41, 11, th[5]);
    ellipse(FOE_CX, FOE_BASE - 4, 38, 9, th[4]);
    ellipse(PL_CX, PL_BASE - 4, 45, 12, th[5]);
    ellipse(PL_CX, PL_BASE - 6, 42, 10, th[4]);
}

/* 正在播的动画对这一边的影响：位移、透明、闪 */
static void anim_of(int side, int *ox, int *oy, int *alpha)
{
    *ox = *oy = 0;
    *alpha = 255;
    /* 开场两边滑进来 */
    if (S.intro_ms < 400) *ox = (side ? 1 : -1) * (int)(400 - S.intro_ms) * 120 / 400;
    if (S.phase != PH_PLAY || !S.has_e || S.e.kind != DF_EV_ANIM || S.text_stage) return;
    int p = S.dur ? (int)(S.ms * 256 / S.dur) : 256;
    if (p > 256) p = 256;
    int dir = side ? -1 : 1; /* 往对面冲的方向 */
    int mine = S.e.side == side;
    switch (S.e.sub) {
    case DF_AN_ATTACK:
        if (mine) { int k = p < 128 ? p : 256 - p; *ox += dir * k * 12 / 128; *oy -= k * 3 / 128; }
        break;
    case DF_AN_HIT:
        if (mine) { if ((S.ms / 60) & 1) *alpha = 0; *ox += ((S.ms / 40) & 1) ? 2 : -2; }
        break;
    case DF_AN_FAINT:
        if (mine) { *oy += p * 20 / 256; *alpha = 255 - p * 255 / 256; }
        break;
    case DF_AN_SEND:
        if (mine) *alpha = p * 255 / 256;
        break;
    case DF_AN_RECALL:
        if (mine) *alpha = 255 - p * 255 / 256;
        break;
    case DF_AN_CATCH:
        if (side == DF_SIDE_FOE) {
            int shake = (int)(S.ms / 360);
            if (shake == 0) *alpha = 255 - p * 3; /* 绳子甩过去，恐龙被罩住 */
            else { *alpha = 70; *ox += ((S.ms / 70) & 1) ? 3 : -3; }
            if (*alpha < 70) *alpha = 70;
        }
        break;
    default: break;
    }
}

/* 3D 的姿势：站着时轻轻呼吸、左右晃；出招、挨打、守御、累趴各有一套动作 */
static void pose_of(int side, vox_pose *q, int *ox, int *oy)
{
    memset(q, 0, sizeof *q);
    q->yaw = side ? 152 : -28; /* 我方朝右往里，对方朝左往外：都斜着亮出半边身子 */
    q->stretch = 256;
    q->alpha = 255;
    q->zoom = side ? 320 : 410; /* 我方离镜头近，放大些 */
    q->tint = DF_RGB(255, 255, 255);
    *ox = *oy = 0;
    int t = (int)(S.clock % 2400);
    int br = isin_deg(t * 360 / 2400);           /* -127..127 */
    q->stretch = (int16_t)(256 + br * 5 / 127);   /* 呼吸 */
    q->yaw = (int16_t)(q->yaw + isin_deg(t * 360 / 2400 + 90) * 4 / 127);
    if (S.intro_ms < 400) *ox = (side ? 1 : -1) * (int)(400 - S.intro_ms) * 120 / 400;
    if (S.phase != PH_PLAY || !S.has_e || S.e.kind != DF_EV_ANIM || S.text_stage) return;
    int p = S.dur ? (int)(S.ms * 256 / S.dur) : 256;
    if (p > 256) p = 256;
    int dir = side ? -1 : 1, mine = S.e.side == side;
    int arc = isin_deg(p * 180 / 256);           /* 0→127→0 */
    switch (S.e.sub) {
    case DF_AN_ATTACK:
        if (!mine) break;
        if (DF_MOVES[S.e.arg].type == DF_TYPE_STRIKE || DF_MOVES[S.e.arg].type == DF_TYPE_CRASH) {
            /* 扑击：先往后一仰蓄力，再往前一扑，回来 */
            if (p < 80) { q->lean = (int16_t)(-p * 10 / 80); *ox -= dir * p * 4 / 80; }
            else if (p < 170) { int k = p - 80; q->lean = (int16_t)(-10 + k * 26 / 90); *ox += dir * (-4 + k * 30 / 90); q->lift = (int16_t)(isin_deg(k * 180 / 90) * 6 / 127); }
            else { int k = 256 - p; q->lean = (int16_t)(16 * k / 86); *ox += dir * 26 * k / 86; }
            q->yaw = (int16_t)(q->yaw + (side ? 10 : -10) * arc / 127);
        } else {
            /* 别的系：原地转一圈、跳起来，落地一闪 */
            q->yaw = (int16_t)(q->yaw + p * 360 / 256);
            q->lift = (int16_t)(arc * 14 / 127);
            q->stretch = (int16_t)(256 + arc * 30 / 127);
            if (p > 200) { q->flash = (uint8_t)((256 - p) * 3); q->tint = DF_RGB(255, 236, 160); }
        }
        break;
    case DF_AN_HIT:
        if (!mine) break;
        *ox += ((S.ms / 40) & 1) ? 3 : -3;
        q->lean = (int16_t)(-arc * 10 / 127);
        q->flash = ((S.ms / 70) & 1) ? 230 : 0;
        q->tint = DF_RGB(255, 255, 255);
        break;
    case DF_AN_GUARD:
    case DF_AN_BUFF:
        if (!mine) break;
        /* 守御、变化招：蹲下去、转过来正对着镜头，一层光 */
        q->stretch = (int16_t)(256 - arc * 60 / 127);
        q->yaw = (int16_t)(q->yaw + ((side ? 90 : 90) - q->yaw) * arc / 127 / 2);
        q->flash = (uint8_t)(arc * 90 / 127);
        q->tint = S.e.sub == DF_AN_GUARD ? DF_RGB(150, 200, 255) : DF_RGB(255, 230, 140);
        break;
    case DF_AN_HEAL:
    case DF_AN_GATHER:
        if (!mine) break;
        q->stretch = (int16_t)(256 + arc * 30 / 127);
        q->flash = (uint8_t)(arc * 110 / 127);
        q->tint = DF_RGB(150, 240, 150);
        break;
    case DF_AN_STAT:
        if (!mine) break;
        if (S.e.arg) q->lift = (int16_t)(arc * 10 / 127);
        else q->stretch = (int16_t)(256 - arc * 50 / 127);
        break;
    case DF_AN_FAINT:
        if (!mine) break;
        q->stretch = (int16_t)(256 - p * 150 / 256);
        q->yaw = (int16_t)(q->yaw + p * 70 / 256);
        *oy += p * 6 / 256;
        q->alpha = (uint8_t)(255 - p * 255 / 256);
        break;
    case DF_AN_SEND:
        if (!mine) break;
        /* 从天上转着落下来 */
        q->yaw = (int16_t)(q->yaw + (256 - p) * 360 / 256);
        q->lift = (int16_t)((256 - p) * 50 / 256);
        q->alpha = (uint8_t)(p < 200 ? p * 255 / 200 : 255);
        if (S.v[side].d.shiny && p > 150) { q->flash = (uint8_t)((256 - p) * 2); q->tint = DF_RGB(255, 220, 90); } /* 异色：落地金光一闪 */
        break;
    case DF_AN_RECALL:
        if (!mine) break;
        q->yaw = (int16_t)(q->yaw + p * 360 / 256);
        q->stretch = (int16_t)(256 - p * 200 / 256);
        q->alpha = (uint8_t)(255 - p * 255 / 256);
        break;
    case DF_AN_CATCH:
        if (side == DF_SIDE_FOE) {
            q->yaw = (int16_t)(q->yaw + isin_deg((int)S.ms * 2) * 30 / 127);
            q->alpha = 110;
            q->flash = 120;
            q->tint = DF_RGB(230, 200, 150);
        }
        break;
    default: break;
    }
}

static void draw_dino(int side)
{
    const dview *v = &S.v[side];
    if (!v->vis) return;
    int cx = side ? FOE_CX : PL_CX, base = side ? FOE_BASE : PL_BASE;
    if (vox_ready(side) && S.built[side] >= 0) {
        vox_pose q;
        int ox, oy;
        pose_of(side, &q, &ox, &oy);
        if (q.alpha) vox_draw(side, cx + ox, base + oy, &q);
        return;
    }
    const df_species *sp = &DF_SPECIES[v->d.sp];
    int ox, oy, a;
    anim_of(side, &ox, &oy, &a);
    if (a <= 0) return;
    int bob = (ox == 0 && oy == 0 && v->hp > 0) ? (int)((S.clock / 530) & 1) : 0;
    gfx_blit_a(SHEETS[sp->sheet % 3], sp->col * 64, sp->row * 64, 64, 64, cx - 32 + ox, base - 64 + oy + bob, side == DF_SIDE_PLAYER, a);
}

/* 动画的光效：回血绿光、能力升降、异常、守御…… */
static void draw_fx(void)
{
    if (S.phase != PH_PLAY || !S.has_e || S.e.kind != DF_EV_ANIM || S.text_stage) return;
    int side = S.e.side;
    int cx = side ? FOE_CX : PL_CX, cy = (side ? FOE_BASE : PL_BASE) - 28;
    int p = S.dur ? (int)(S.ms * 256 / S.dur) : 256;
    int a = p < 128 ? p * 2 : (256 - p) * 2;
    if (a > 255) a = 255;
    uint16_t c;
    switch (S.e.sub) {
    case DF_AN_HEAL: c = HP_G; break;
    case DF_AN_GATHER: c = GOLD; break;
    case DF_AN_STAT: c = S.e.arg ? DF_RGB(0xf0, 0xd0, 0x60) : DF_RGB(0x60, 0x90, 0xe0); break;
    case DF_AN_STATUS: c = DF_RGB(0x90, 0x68, 0xb8); break;
    case DF_AN_MARK: c = DF_RGB(0xb8, 0x50, 0x38); break;
    case DF_AN_GUARD: c = DF_RGB(0x80, 0xc0, 0xf0); break;
    case DF_AN_BUFF: case DF_AN_SPIRIT: case DF_AN_CARD: c = DF_RGB(0xff, 0xe8, 0xa0); break;
    case DF_AN_HIT:
        /* 挨打：打中的地方一闪白 */
        if (S.ms < 120) gfx_glow(cx, cy, 22, DF_RGB(255, 255, 255), 200);
        return;
    case DF_AN_CATCH: {
        /* 套索：从鸭子这边甩一道绳过去 */
        if (S.ms < 360) {
            int k = (int)S.ms * 256 / 360;
            int x = PL_CX + (FOE_CX - PL_CX) * k / 256;
            int y = PL_BASE - 40 + ((FOE_BASE - 30) - (PL_BASE - 40)) * k / 256 - k * (256 - k) / 700;
            gfx_rect(x - 2, y - 2, 5, 5, DF_RGB(0xb0, 0x80, 0x48));
        } else {
            gfx_glow(FOE_CX, FOE_BASE - 24, 24, DF_RGB(0xe0, 0xb0, 0x70), 120);
        }
        return;
    }
    default: return;
    }
    gfx_glow(cx, cy, 30, c, a * 3 / 4);
}

static void draw_pips(int x, int y, int en)
{
    for (int i = 0; i < 10; i++) gfx_rect(x + i * 5, y, 4, 3, i < en ? GOLD : PIP_OFF);
}

static void draw_tag(int x, int y, const char *s, uint16_t bg)
{
    int w = text_width(s, -1) + 6;
    gfx_rect(x, y, w, 14, gfx_mix(bg, 0, 60));
    gfx_rect(x + 1, y + 1, w - 2, 12, bg);
    text_draw_shadow(x + 3, y, s, -1, NAME, gfx_mix(bg, 0, 90), -1);
}

static void draw_cards(void)
{
    char nm[32], buf[24];
    const dview *f = &S.v[1], *p = &S.v[0];
    if (f->vis) {
        int x = 4, y = 3, w = 106;
        box(x, y, w, 31);
        text_ink(x + 6, y + 2, df_dino_name(&f->d, nm, sizeof nm), INK);
        snprintf(buf, sizeof buf, "%d级", f->d.level);
        text_right(x + w - 8, y + 2, buf, DIM);
        int hp = f->hp;
        if (S.has_e && S.e.kind == DF_EV_HP && S.e.side == 1 && !S.text_stage && S.dur)
            hp = f->hp_from + (f->hp_to - f->hp_from) * (int)(S.ms > S.dur ? S.dur : S.ms) / (int)S.dur;
        bar(x + 8, y + 18, w - 16, 3, hp, f->maxhp, hp * 2 > f->maxhp ? HP_G : hp * 4 > f->maxhp ? HP_Y : HP_R);
        draw_pips(x + 8, y + 24, f->d.en);
        int tx = x;
        if (f->d.status != DF_NONE && f->d.status < DF_NSTATUS) { draw_tag(tx, y + 32, DF_STATUS_NAMES[f->d.status].name, DF_RGB(0x68, 0x78, 0xb8)); tx += 40; }
        if (B.field != DF_NONE && B.field < DF_NFIELDS) draw_tag(tx, y + 32, DF_FIELDS[B.field].name, B.field_cleared ? DIM : DF_RGB(0x9a, 0x64, 0x38));
    }
    if (p->vis) {
        int x = 132, y = 67, w = 106;
        box(x, y, w, 38);
        text_ink(x + 6, y + 2, df_dino_name(&p->d, nm, sizeof nm), INK);
        snprintf(buf, sizeof buf, "%d级", p->d.level);
        text_right(x + w - 8, y + 2, buf, DIM);
        int hp = p->hp;
        if (S.has_e && S.e.kind == DF_EV_HP && S.e.side == 0 && !S.text_stage && S.dur)
            hp = p->hp_from + (p->hp_to - p->hp_from) * (int)(S.ms > S.dur ? S.dur : S.ms) / (int)S.dur;
        bar(x + 8, y + 18, w - 16, 3, hp, p->maxhp, hp * 2 > p->maxhp ? HP_G : hp * 4 > p->maxhp ? HP_Y : HP_R);
        draw_pips(x + 8, y + 24, p->d.en);
        snprintf(buf, sizeof buf, "%d/%d", hp < 0 ? 0 : hp, p->maxhp);
        gfx_text_small(x + w - 8 - (int)strlen(buf) * 4, y + 24, buf, INK);
        dview tmp = *p;
        if (S.has_e && S.e.kind == DF_EV_EXP && !S.text_stage && S.dur)
            tmp.exp = p->exp_from + (uint32_t)((uint64_t)(p->exp_to - p->exp_from) * (S.ms > S.dur ? S.dur : S.ms) / S.dur);
        bar(x + 8, y + 31, w - 16, 2, exp_ratio256(&tmp), 256, EXP_C);
        if (p->d.status != DF_NONE && p->d.status < DF_NSTATUS) draw_tag(x, y - 16, DF_STATUS_NAMES[p->d.status].name, DF_RGB(0x68, 0x78, 0xb8));
    }
}

static void draw_msg(const char *s, int arrow)
{
    box(2, DECK_Y, DF_W - 4, DF_H - DECK_Y - 2);
    if (!s) return;
    int st[6], ln[6];
    int n = text_wrap(s, DF_W - 24, st, ln, 6);
    if (n > 3) n = 3;
    for (int r = 0; r < n; r++) text_draw_shadow(10, DECK_Y + 5 + r * LINE, s + st[r], ln[r], INK, INK_SH, -1);
    if (arrow && (S.clock / 300) & 1) {
        int x = DF_W - 16, y = DF_H - 12;
        for (int i = 0; i < 4; i++) gfx_rect(x + i, y + i, 7 - i * 2, 1, INK);
    }
}

static void btn(rect r, const char *s, int hi, int dim)
{
    if (hi) { /* 按下去：往下沉一格、底下露出影子 */
        gfx_rect(r.x + 1, r.y + r.h - 1, r.w - 2, 1, gfx_mix(INK, 0, 40));
        r.y += 1; r.h -= 1;
    }
    gfx_nine(&img_ui_nine_paper, r.x, r.y, r.w, r.h, 7);
    if (hi) gfx_rect_a(r.x + 3, r.y + 3, r.w - 6, r.h - 6, DF_RGB(0xf0, 0xc0, 0x60), 110);
    int w = text_width(s, -1);
    text_ink(r.x + (r.w - w) / 2, r.y + (r.h - TEXT_H) / 2, s, dim ? DIM : INK);
}

static void draw_cmd(void)
{
    char nm[32];
    box(2, DECK_Y, 94, DF_H - DECK_Y - 2);
    text_ink(9, DECK_Y + 6, df_dino_name(df_battle_active(&B, 0), nm, sizeof nm), INK);
    text_ink(9, DECK_Y + 24, "该你出手了", INK);
    for (int i = 0; i < 4; i++) {
        int dim = i == 3 && B.kind != DF_BK_WILD;
        btn(cmd_rect(i), CMD[i], S.press == i, dim);
    }
}

/* 招式的系：按钮上一个字的小牌子 + 底色（照 games 对战里招式按钮的「对症小点」，这里换成能认的字） */
static const char *const TYPE_TAG[DF_NTYPES] = {"搏", "调", "雷", "沙", "火", "泥", "石", "热", "撞", "吼"};
static const uint32_t TYPE_COL[DF_NTYPES] = {0x9a7a5a, 0x4f9a8a, 0xd8a820, 0xc09a5a, 0xd85a30, 0x7a5a3a, 0x7a7a80, 0xe08a30, 0x8a5a7a, 0x7a5ab0};
void bs_type_tag(int x, int y, int type)
{
    uint32_t h = TYPE_COL[type];
    uint16_t c = DF_RGB((h >> 16) & 255, (h >> 8) & 255, h & 255);
    gfx_rect(x, y, 14, 14, gfx_mix(c, 0, 90));
    gfx_rect(x + 1, y + 1, 12, 12, c);
    text_draw(x + 1, y, TYPE_TAG[type], -1, DF_RGB(255, 250, 240), -1);
}

static void draw_moves(void)
{
    char buf[64];
    for (int i = 0; i < 6; i++) {
        rect r = move_rect(i);
        int id = move_id(i);
        if (S.press == i && S.sel != i) { r.y += 1; r.h -= 1; } /* 按下去沉一格 */
        gfx_nine(&img_ui_nine_paper, r.x, r.y, r.w, r.h, 7);
        if (id < 0) { text_ink(r.x + 28, r.y + 5, "——", DIM); continue; }
        df_preview pv = df_battle_preview(&B, DF_SIDE_PLAYER, move_idx(i));
        /* 打这只效果拔群：底子泛绿；效果不太好：底子发灰 */
        if (pv.kind == 1 && pv.mult >= 2) gfx_rect_a(r.x + 3, r.y + 3, r.w - 6, r.h - 6, HP_G, 90);
        else if (pv.kind == 1 && pv.mult < 1) gfx_rect_a(r.x + 3, r.y + 3, r.w - 6, r.h - 6, DF_RGB(0x80, 0x78, 0x70), 110);
        if (S.sel == i) gfx_rect_a(r.x + 3, r.y + 3, r.w - 6, r.h - 6, DF_RGB(0xf0, 0xc0, 0x60), 150);
        else if (S.press == i) gfx_rect_a(r.x + 3, r.y + 3, r.w - 6, r.h - 6, DF_RGB(0xf0, 0xc0, 0x60), 70);
        bs_type_tag(r.x + 4, r.y + 5, DF_MOVES[id].type);
        text_ink(r.x + 20, r.y + 5, DF_MOVES[id].name, pv.why == DF_WHY_OK ? INK : DIM);
        if (pv.cost) {
            snprintf(buf, sizeof buf, "%d", pv.cost);
            gfx_text_small(r.x + r.w - 8, r.y + 4, buf, df_battle_active(&B, 0)->en >= pv.cost ? GOLD : HP_R);
        }
    }
    /* 返回 */
    gfx_nine(&img_ui_nine_wood, BACK.x, BACK.y, BACK.w, BACK.h, 7);
    text_draw_center(BACK.x + BACK.w / 2, BACK.y + 3, "返回", NAME, NAME_SH);

    /* 说明框盖在我方血条牌上，所以第一行先把我方体力、元气报出来 */
    const dview *me = &S.v[0];
    box(4, 52, DF_W - 8, 52);
    snprintf(buf, sizeof buf, "体力 %d/%d　元气 %d/%d", me->hp < 0 ? 0 : me->hp, me->maxhp, me->d.en, DF_EN_MAX);
    text_ink(10, 55, buf, DIM);
    if (S.sel < 0) {
        if (why_msg) text_ink(10, 70, why_msg, HP_R);
        else text_ink(10, 70, "点一招看说明，再点一次出招", INK);
        return;
    }
    int id = move_id(S.sel);
    const df_move *mv = &DF_MOVES[id];
    df_preview pv = df_battle_preview(&B, DF_SIDE_PLAYER, move_idx(S.sel));
    const char *kind = pv.kind == 1 ? "攻击" : pv.kind == 2 ? "防守" : "辅助";
    char pow[16] = "";
    if (pv.kind == 1) snprintf(pow, sizeof pow, "　威力%d", mv->pow);
    char cost[20];
    if (pv.cost) snprintf(cost, sizeof cost, "　耗%d元气", pv.cost);
    else snprintf(cost, sizeof cost, "　不耗元气");
    snprintf(buf, sizeof buf, "%s系%s%s%s", DF_TYPES[mv->type].name, kind, pow, cost);
    text_ink(10, 70, buf, INK);
    if (why_msg) text_ink(10, 85, why_msg, HP_R);
    else if (pv.why != DF_WHY_OK) text_ink(10, 85, df_battle_why_say(pv.why), HP_R);
    else {
        /* 克制说成大白话：打对面哪一族、效果怎样 */
        const df_dino *foe = df_battle_active(&B, 1);
        const char *ln = DF_LINES[DF_SPECIES[foe->sp].line].name;
        uint16_t c = DF_RGB(0x48, 0x88, 0x50);
        if (pv.kind != 1) snprintf(buf, sizeof buf, "这招不打伤害，不讲克制");
        else if (pv.mult >= 2) snprintf(buf, sizeof buf, "打%s：效果拔群，伤害翻倍", ln);
        else if (pv.mult < 1) { snprintf(buf, sizeof buf, "打%s：效果不太好，伤害减半", ln); c = HP_R; }
        else { snprintf(buf, sizeof buf, "打%s：效果普通", ln); c = INK; }
        text_ink(10, 85, buf, c);
    }
}

void bs_draw(void)
{
    if (!R.active) return;
    draw_arena();
    fx_draw_back();
    draw_dino(1);
    draw_dino(0);
    draw_fx();
    fx_draw_front();
    fx_shake_apply(ARENA_H); /* 震屏只震场地，血条牌和按钮不动 */
    draw_cards();
    switch (S.phase) {
    case PH_CMD: draw_cmd(); break;
    case PH_MOVES: draw_moves(); break;
    default: draw_msg(S.msg, S.phase == PH_PLAY && S.text_stage); break;
    }
    if (S.phase == PH_MENU) menu_draw();
    if (S.intro_ms < 250) gfx_shade(0, 0, DF_W, DF_H, 255 - (int)S.intro_ms * 255 / 250);
    if (S.phase == PH_END) gfx_shade(0, 0, DF_W, DF_H, S.end_ms > 500 ? 255 : (int)S.end_ms * 255 / 500);
}

int bs_active(void) { return R.active; }
int bs_outcome(void) { return R.outcome; }
int bs_caught_sp(void) { return R.caught_sp; }
uint32_t bs_money(void) { return R.money; }

int bs_debug_phase(void) { return R.active ? S.phase : -1; }
