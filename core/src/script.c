/* 剧情脚本解释器，见 df_story.h。照 port-src/systems/story.js 的 runOne 一步步做：
 * 对话排进对话框；要玩家挑的开选项框；开战交给 town.c，打完回来接着跑。
 * 教招、坐车、开店、定流派这几件事要连着问好几回，用 sub 记走到哪一步了。 */
#include "df_story.h"
#include "df_game.h"
#include "df_dialog.h"
#include "df_reward.h"
#include "df_menu.h"
#include <stdio.h>
#include <string.h>

enum { W_NONE, W_MENU, W_BATTLE };
enum { SUB_NONE, SUB_ASK, SUB_TEACH_OK, SUB_TEACH_WHO, SUB_TEACH_SLOT, SUB_TRAIN, SUB_SHUTTLE, SUB_SHOP, SUB_ARCH, SUB_BRANCH };

static const df_story_host *H;
static struct {
    int running, pc;
    int wait, sub;
    int menu_pc;            /* OP_MENU 在哪：挑完了到它后面的 OP_CHOICE 找跳到哪 */
    int who[MENU_MAX];      /* 选项对应的伙伴、道具…… */
    int target, arch_i;
    int branch_pending;     /* 有伙伴长到该分化了，等手头的事完了问 */
    int standalone;         /* 只是为了问分化才跑起来的（野外打完架），问完就停 */
    char buf[8][200];       /* 拼出来的句子：对话框只记指针，所以轮着用 8 块 */
    int bufi;
    char opt[MENU_MAX][96];
    const char *optp[MENU_MAX];
} V;

static char *line(void) { char *b = V.buf[V.bufi]; V.bufi = (V.bufi + 1) % 8; return b; }

static void say(const char *s) { dlg_add(NULL, s); }

static void sayf_sp(const char *fmt, const char *a, const char *b)
{
    char *s = line();
    snprintf(s, sizeof V.buf[0], fmt, a, b ? b : "");
    say(s);
}

static const char *sp_name(int sp) { return DF_SPECIES[sp].name; }

static void menu(const char *title, int n)
{
    for (int i = 0; i < n; i++) V.optp[i] = V.opt[i];
    menu_open(title, V.optp, n);
    V.wait = W_MENU;
}
#define OPT(i, ...) snprintf(V.opt[i], sizeof V.opt[i], __VA_ARGS__)

void story_bind(const df_story_host *h) { H = h; }

int story_find(const char *key)
{
    if (!key) return -1;
    for (int i = 0; i < DF_NENTRIES; i++)
        if (!strcmp(DF_ENTRIES[i].key, key)) return DF_ENTRIES[i].pc;
    return -1;
}

void story_run(int pc)
{
    if (pc < 0 || pc >= DF_NOPS) return;
    V.running = 1;
    V.standalone = 0;
    V.pc = pc;
    V.wait = W_NONE;
    V.sub = SUB_NONE;
}

int story_active(void) { return V.running; }

static int test(int t)
{
    switch (t) {
    case DF_T_CAN_GYM: return 1; /* 离线版没有精力，擂台随时能打 */
    case DF_T_ARCHTODO:
        for (int i = 0; i < G.nparty; i++)
            if (G.party[i].arch == DF_NONE) return 1;
        return 0;
    default: return 0; /* 龙蛋、修缮包：离线版没有 */
    }
}

int story_cond(const uint16_t *c)
{
    int st[16], n = 0;
    for (; *c; c++) {
        int kind = (*c >> 12) & 15, v = *c & 0xfff;
        switch (kind) {
        case DF_C_FLAG: st[n++] = game_flag(v); break;
        case DF_C_BADGE: st[n++] = game_badge(v); break;
        case DF_C_BADGES: st[n++] = game_nbadges() >= v; break;
        case DF_C_TEST: st[n++] = test(v); break;
        case DF_C_TR: st[n++] = game_beaten(v); break;
        case DF_C_NOT: st[n - 1] = !st[n - 1]; break;
        case DF_C_AND: case DF_C_OR: {
            int r = kind == DF_C_AND;
            for (int i = 0; i < v; i++) r = kind == DF_C_AND ? r && st[n - 1 - i] : r || st[n - 1 - i];
            n -= v;
            st[n++] = r;
            break;
        }
        }
    }
    return n ? st[n - 1] : 1;
}

/* ---------- 连着问的几件事 ---------- */

static void teach_start(int mv)
{
    int k = 0;
    for (int i = 0; i < G.nparty && k < MENU_MAX - 1; i++) {
        const df_dino *d = &G.party[i];
        int has = 0;
        for (int m = 0; m < d->nmoves; m++) has |= d->moves[m] == mv;
        if (!has) V.who[k++] = i;
    }
    if (!G.nparty) { say("队伍里还没有恐龙伙伴，等领了伙伴再来学这招吧。"); V.pc = DF_OPS[V.pc].j; return; }
    if (!k) { sayf_sp("队里伙伴都已经记住「%s」啦！", DF_MOVES[mv].name, NULL); V.pc = DF_OPS[V.pc].j; return; }
    V.target = k; /* 先记下有几只能学 */
    sayf_sp("要让哪位伙伴记下「%s」吗？", DF_MOVES[mv].name, NULL);
    V.sub = SUB_TEACH_WHO;
}

static void teach_menu_who(void)
{
    int k = V.target;
    for (int i = 0; i < k; i++) {
        const df_dino *d = &G.party[V.who[i]];
        char nm[48];
        OPT(i, "%s（%d 级）", df_dino_name(d, nm, sizeof nm), d->level);
    }
    OPT(k, "暂不学习");
    menu(NULL, k + 1);
}

static void teach_learned(int slot_or_new)
{
    const df_op *o = &DF_OPS[V.pc];
    df_dino *d = &G.party[V.target];
    if (slot_or_new < 0) d->moves[d->nmoves++] = (uint8_t)o->n;
    else d->moves[slot_or_new] = (uint8_t)o->n;
    char nm[48];
    sayf_sp("%s 学会了「%s」！", df_dino_name(d, nm, sizeof nm), DF_MOVES[o->n].name);
    V.sub = SUB_NONE;
    V.pc++; /* 学会了：往下跑 ok 那几句 */
}

/* 这只该选分化了：长到了分化那一形态、还没选过 */
static int needs_branch(const df_dino *d)
{
    const df_species *s = &DF_SPECIES[d->sp];
    return s->nbr && d->br == DF_NONE && d->form >= s->br_at;
}

void story_evolve_check(void)
{
    int need = 0;
    for (int i = 0; i < G.nparty; i++) {
        df_dino *d = &G.party[i];
        int f = game_grow_form(d->sp, d->level);
        if (d->form < f) {
            d->form = (uint8_t)f;
            sayf_sp("%s 体格长成，晋升为「%s」！", sp_name(d->sp), DF_FORMS[f].name);
        }
        need |= needs_branch(d);
    }
    if (!need) return;
    V.branch_pending = 1;
    if (!V.running) { /* 野外打完架：单独跑一下，问完就停 */
        V.running = 1;
        V.standalone = 1;
        V.wait = W_NONE;
        V.sub = SUB_NONE;
    }
}

/* 一只只问分化：两种各写一句它擅长什么 */
static void branch_next(void)
{
    for (int i = 0; i < G.nparty; i++) {
        const df_dino *d = &G.party[i];
        if (!needs_branch(d)) continue;
        const df_species *s = &DF_SPECIES[d->sp];
        for (int k = 0; k < s->nbr; k++) {
            /* 「护甲高，脚程低」照倍率写，后面接一句它长什么样 */
            static const char *const STAT[4] = {"体力", "扑击", "护甲", "脚程"};
            char hi[40] = "", lo[40] = "";
            for (int j = 0; j < 4; j++) {
                char *b = s->br[k].bias[j] > 1.01 ? hi : s->br[k].bias[j] < 0.99 ? lo : NULL;
                if (!b) continue;
                if (*b) strcat(b, "、");
                strcat(b, STAT[j]);
            }
            OPT(k, "%s：%s%s%s%s%s。%s", s->br[k].name, hi, *hi ? "高" : "", *hi && *lo ? "，" : "", lo, *lo ? "低" : "",
                s->br[k].pitch);
        }
        V.target = i;
        static char title[64];
        snprintf(title, sizeof title, "%s 长成了，往哪边长？", sp_name(d->sp));
        menu(title, s->nbr);
        V.sub = SUB_BRANCH;
        return;
    }
    V.sub = SUB_NONE;
    V.branch_pending = 0;
    if (V.standalone) { V.standalone = 0; V.running = 0; }
}

static void arch_next(void)
{
    for (; V.arch_i < G.nparty; V.arch_i++) {
        if (G.party[V.arch_i].arch != DF_NONE) continue;
        for (int k = 0; k < DF_NARCH; k++) OPT(k, "%s：%s", DF_ARCHS[k].name, DF_ARCHS[k].desc);
        static char title[64];
        snprintf(title, sizeof title, "给 %s 定个养法", sp_name(G.party[V.arch_i].sp));
        menu(title, DF_NARCH);
        V.sub = SUB_ARCH;
        return;
    }
    V.sub = SUB_NONE;
    V.pc++;
}

static void shop_menu(void)
{
    int k = 0;
    for (int i = 0; i < DF_NITEMS && k < MENU_MAX - 1; i++) {
        if (!DF_ITEMS[i].price) continue;
        V.who[k] = i;
        OPT(k, "%s　%d 银元（已有 %d）", DF_ITEMS[i].name, DF_ITEMS[i].price, G.bag[i]);
        k++;
    }
    OPT(k, "收好钱包离开");
    V.target = k;
    static char title[48];
    snprintf(title, sizeof title, "杂货柜台（银元 %lu）", (unsigned long)G.money);
    menu(title, k + 1);
    V.sub = SUB_SHOP;
}

static void train_menu(void)
{
    int k = 0;
    OPT(k, "留在落日镇"); V.who[k++] = 0;
    if (game_flag(DF_FLAG_TRIP_SALTBAY)) { OPT(k, "蒸汽支线 → 白盐湾 · 断轨老街"); V.who[k++] = 1; }
    if (game_flag(DF_FLAG_TRIP_RIFT)) { OPT(k, "装甲矿车 → 千层峡口 · 前哨站"); V.who[k++] = 2; }
    if (k == 1) {
        say("列车员：「蒸汽支线还没给散客发通行票呢，等赢得前两枚星章再来买票吧。」");
        V.pc++;
        return;
    }
    menu("落日镇月台乘车", k);
    V.sub = SUB_TRAIN;
}

/* 选项框选好了 */
static void picked(int i)
{
    V.wait = W_NONE;
    const df_op *o = &DF_OPS[V.pc];
    switch (V.sub) {
    case SUB_NONE: /* OP_MENU */
        V.pc = DF_OPS[V.menu_pc + 1 + i].j;
        return;
    case SUB_ASK:
        V.sub = SUB_NONE;
        V.pc = i == 0 ? V.pc + 1 : o->j;
        return;
    case SUB_TEACH_WHO:
        if (i >= V.target) { V.sub = SUB_NONE; V.pc = o->j; return; }
        V.target = V.who[i];
        if (G.party[V.target].nmoves < 4) { teach_learned(-1); return; }
        for (int m = 0; m < 4; m++) OPT(m, "换掉「%s」", DF_MOVES[G.party[V.target].moves[m]].name);
        OPT(4, "不学了，留着旧招");
        menu("招满了，换掉哪一招？", 5);
        V.sub = SUB_TEACH_SLOT;
        return;
    case SUB_TEACH_SLOT:
        if (i >= 4) { V.sub = SUB_NONE; V.pc = o->j; return; }
        teach_learned(i);
        return;
    case SUB_TRAIN:
        V.sub = SUB_NONE;
        V.pc++;
        if (V.who[i] == 1 && H) H->warp("hk_street", 3, 7, 2);
        if (V.who[i] == 2 && H) H->warp("sz_street", 3, 7, 2);
        return;
    case SUB_SHUTTLE: {
        static const struct { const char *m; uint8_t x, y, d; } TO[3] = {{"route1", 8, 5, 1}, {"tower", 19, 18, 3}, {"route1", 38, 10, 1}};
        V.sub = SUB_NONE;
        V.pc++;
        if (i < 3 && H) H->warp(TO[i].m, TO[i].x, TO[i].y, TO[i].d);
        return;
    }
    case SUB_SHOP: {
        if (i >= V.target) { V.sub = SUB_NONE; V.pc++; return; }
        int it = V.who[i];
        if (G.money < DF_ITEMS[it].price) say("兜里的银元不够。");
        else {
            G.money -= DF_ITEMS[it].price;
            G.bag[it]++;
            sayf_sp("买下 %s。", DF_ITEMS[it].name, NULL);
        }
        V.sub = SUB_SHOP; /* 说完接着买 */
        V.target = -1;    /* 标记：对话框关了再开柜台 */
        return;
    }
    case SUB_BRANCH: {
        df_dino *d = &G.party[V.target];
        d->br = (uint8_t)i;
        sayf_sp("%s 定型为「%s」！", sp_name(d->sp), DF_SPECIES[d->sp].br[i].name);
        V.sub = SUB_BRANCH; /* 说完看下一只 */
        return;
    }
    case SUB_ARCH: {
        df_dino *d = &G.party[V.arch_i];
        d->arch = (uint8_t)i;
        sayf_sp("%s 今后按「%s」来养！", sp_name(d->sp), DF_ARCHS[i].name);
        V.arch_i++;
        V.sub = SUB_ARCH; /* 说完看下一只 */
        V.target = -1;
        return;
    }
    }
}

/* ---------- 一条条往下跑 ---------- */

/* 这条指令要不要等对话框说完再做 */
static int quiet_op(const df_op *o)
{
    int op = o->op;
    if (op == OP_GIVE) return o->n == DF_NONE; /* 进背包的道具要整屏亮相，先等前面的话说完；离线版没有的东西照旧一句话带过 */
    return op == OP_SET || op == OP_STARTER || op == OP_JNOT || op == OP_JMP || op == OP_SAY;
}

/* 刚加进来的那只（队伍满了就在牧场里） */
static void show_new_dino(int in_party)
{
    if (in_party) reward_dino(&G.party[G.nparty - 1], 0, 0);
    else if (G.nbox) reward_dino(&G.box[G.nbox - 1], 0, 1);
}

static void step(void)
{
    for (int guard = 0; guard < 400 && V.running && V.wait == W_NONE; guard++) {
        if (reward_active()) return; /* 领奖展示演着：后面的话等它演完再说 */
        /* 连着问的事：对话框说完再开下一个框 */
        if (V.sub != SUB_NONE) {
            if (dlg_active()) return;
            if (V.sub == SUB_ASK) { V.optp[0] = "好"; V.optp[1] = "算了"; menu_open(DF_OPS[V.pc].s, V.optp, 2); V.wait = W_MENU; return; }
            if (V.sub == SUB_TEACH_WHO) { teach_menu_who(); return; }
            if (V.sub == SUB_SHOP) { shop_menu(); return; }
            if (V.sub == SUB_ARCH) { arch_next(); continue; }
            if (V.sub == SUB_BRANCH) { branch_next(); if (!V.running) return; continue; }
            return;
        }
        if (V.branch_pending) { /* 有伙伴该选分化了：插在这条指令前面问 */
            V.sub = SUB_BRANCH;
            continue;
        }
        const df_op *o = &DF_OPS[V.pc];
        if (!quiet_op(o) && dlg_active()) return;
        switch (o->op) {
        case OP_END: V.running = 0; return;
        case OP_SAY: dlg_add(o->who, o->s); V.pc++; break;
        case OP_SET: game_set(o->n); V.pc++; break;
        case OP_STARTER: G.starter = (uint8_t)o->n; V.pc++; break;
        case OP_JNOT: V.pc = story_cond(o->c) ? V.pc + 1 : o->j; break;
        case OP_JMP: V.pc = o->j; break;
        case OP_MENU:
            for (int i = 0; i < o->n && i < MENU_MAX; i++) V.optp[i] = DF_OPS[V.pc + 1 + i].s;
            V.menu_pc = V.pc;
            menu_open(o->s, V.optp, o->n);
            V.wait = W_MENU;
            return;
        case OP_ASK: V.sub = SUB_ASK; break; /* 问句写在选项框的标题上 */
        case OP_FIGHT:
            V.wait = W_BATTLE;
            if (H) H->battle(0, o->n, 0, o->a, 0);
            return;
        case OP_WILD:
            V.wait = W_BATTLE;
            if (H) H->battle(1, o->n, o->a, 0, o->b);
            return;
        case OP_GIVE:
            if (o->n != DF_NONE && o->n < DF_NITEMS) {
                G.bag[o->n] = (uint16_t)(G.bag[o->n] + o->a);
                reward_item(o->n, o->a);
            } else say(o->s);
            V.pc++;
            break;
        case OP_DINO:
            show_new_dino(game_add_dino(o->n, o->a));
            V.pc++;
            break;
        case OP_TEACH: teach_start(o->n); break;
        case OP_BADGE:
            if (!game_badge(o->n)) {
                G.badges |= (uint8_t)(1 << o->n);
                reward_badge(o->n);
            }
            V.pc++;
            break;
        case OP_ACT:
            switch (o->n) {
            case DF_ACT_HEAL: game_heal(); V.pc++; break;
            case DF_ACT_EVOLVE: story_evolve_check(); V.pc++; break;
            case DF_ACT_ARCH: V.arch_i = 0; V.sub = SUB_ARCH; break;
            case DF_ACT_SHOP: V.target = 0; shop_menu(); return;
            case DF_ACT_TRAIN: train_menu(); if (V.wait) return; break;
            case DF_ACT_SHUTTLE:
                OPT(0, "绿洲池塘边"); OPT(1, "镇公所合院"); OPT(2, "红砂牧道东口"); OPT(3, "不坐了");
                menu("短途马车驿站", 4);
                V.sub = SUB_SHUTTLE;
                return;
            default: V.pc++;
            }
            break;
        case OP_WARP: if (H) H->warp(o->s, o->a, o->b, o->n); V.pc++; break;
        case OP_WALK: if (H) H->walk(o->n); V.pc++; break;
        case OP_EMOTE: if (H) H->emote(o->who, o->n); V.pc++; break;
        default: V.pc++;
        }
    }
}

void story_update(uint32_t dt, int tapped, int down, int x, int y)
{
    (void)dt;
    if (V.wait == W_MENU) {
        if (menu_active()) menu_touch(down, tapped, x, y);
        int i = menu_take();
        if (i >= 0) picked(i);
        else return;
    }
    if (V.running && V.wait == W_NONE) step();
}

void story_draw(void) { menu_draw(); }

void story_battle_done(int outcome)
{
    if (V.wait != W_BATTLE) return;
    V.wait = W_NONE;
    const df_op *o = &DF_OPS[V.pc];
    if (o->op == OP_FIGHT) {
        if (outcome == DF_OUT_WIN) { game_beat(o->n); V.pc++; }
        else V.pc = o->j;
    } else {
        if (outcome == DF_OUT_LOSE && !o->b) V.pc = o->j;
        else V.pc++;
    }
}
