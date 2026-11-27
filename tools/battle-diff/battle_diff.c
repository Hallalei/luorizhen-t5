/* 对战规则对照测试的 C 一路：读 specs.txt，每行一场，照 run.mjs 的格式把事件和结局打出来。
 * 由 run.mjs 用 cc 编译运行，不进游戏构建。 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "df_battle.h"

static const char *SIDE[2] = {"player", "foe"};
static const char *ANIM[DF_NAN] = {"intro", "send", "recall", "faint", "attack", "hit", "buff", "stat",
                                   "status", "mark", "guard", "heal", "gather", "spirit", "card", "catch"};
static const char *OUTS[] = {"null", "win", "lose", "run", "caught"};

static void print_events(df_battle *b) {
    df_event e;
    while (df_battle_pop(b, &e)) {
        switch (e.kind) {
        case DF_EV_TEXT: printf("T %s\n", df_battle_text(b, &e)); break;
        case DF_EV_HP: printf("H %s %d %d\n", SIDE[e.side], e.a, e.b); break;
        case DF_EV_REFRESH: printf("R\n"); break;
        case DF_EV_ANIM:
            printf("A %s %s", ANIM[e.sub], SIDE[e.side]);
            switch (e.sub) {
            case DF_AN_ATTACK: case DF_AN_BUFF: printf(" %s", DF_MOVES[e.arg].id); break;
            case DF_AN_HIT: printf(" %d %d %d", e.a, e.arg, e.b); break;
            case DF_AN_STAT: printf(" %d", e.arg); break;
            case DF_AN_STATUS: printf(" %s", DF_STATUS_NAMES[e.arg].id); break;
            case DF_AN_MARK: printf(" %s", DF_MARKS[e.arg].id); break;
            case DF_AN_GUARD: printf(" %d %s", e.a, DF_MOVES[e.arg].id); break;
            case DF_AN_SPIRIT: printf(" %s", DF_SPIRITS[e.arg].name); break;
            case DF_AN_CARD: printf(" %s", DF_CARDS[e.arg].id); break;
            case DF_AN_CATCH: printf(" %d %d", e.a, e.b); break;
            }
            printf("\n");
            break;
        default: break; /* 经验、升级、学招、结束：JS 的 stepBattle 没有 */
        }
    }
}

/* run.mjs 的 policy() */
static df_choice policy(df_battle *b, double r) {
    df_choice ch = {DF_CH_MOVE, 0, 0, DF_NONE};
    df_dino *me = df_battle_active(b, DF_SIDE_PLAYER);
    if (r < 0.05) {
        for (int i = 0; i < DF_NCARDS; i++)
            if ((b->cards >> i & 1) && !(b->cards_used >> i & 1)) { ch.type = DF_CH_CARD; ch.id = (uint8_t)i; return ch; }
    } else if (r < 0.12) {
        for (int i = 0; i < b->n[0]; i++)
            if (i != b->active[0] && b->party[0][i].hp > 0) { ch.type = DF_CH_SWITCH; ch.idx = (int8_t)i; return ch; }
    } else if (r < 0.18) {
        if (me->hp < df_stats_of(me).hp)
            for (int i = 0; i < DF_NITEMS; i++)
                if (DF_ITEMS[i].use == DF_USE_HEAL && b->bag[i] > 0) { ch.type = DF_CH_ITEM; ch.id = (uint8_t)i; return ch; }
    } else if (r < 0.22) {
        if (me->status != DF_NONE && b->bag[DF_ITEM_REBOOT] > 0) { ch.type = DF_CH_ITEM; ch.id = DF_ITEM_REBOOT; return ch; }
    } else if (r < 0.3) {
        for (int i = 0; i < DF_NITEMS; i++)
            if (DF_ITEMS[i].use == DF_USE_CATCH && b->bag[i] > 0) { ch.type = DF_CH_ITEM; ch.id = (uint8_t)i; return ch; }
    } else if (r < 0.32) {
        ch.type = DF_CH_RUN;
        return ch;
    } else if (r < 0.37) {
        if (!df_battle_why_turn(b, 0, DF_MOVE_BRACE, b->turn)) { ch.idx = DF_MOVE_BRACE; return ch; }
    }
    return df_battle_auto_choice(b);
}

/* 跟 battle.c 的 rnd 一样的抽法，给 policy 用（抽完要算进对战的随机数里） */
static double draw(df_battle *b) {
    b->rng_draws++;
    uint32_t a = b->rng += 0x6d2b79f5u;
    uint32_t t = (a ^ (a >> 15)) * (1u | a);
    t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t;
    return (double)(t ^ (t >> 14)) / 4294967296.0;
}

static int cmpstr(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }

static void end_line(df_battle *b) {
    printf("E %s turn=%d money=%u caught=%s hits=%d sharp=%d bag=", OUTS[b->outcome], b->turn, b->money,
           b->outcome == DF_OUT_CAUGHT ? DF_SPECIES[b->party[1][b->caught].sp].id : "-", b->log_hits, b->log_sharp);
    for (int i = 0; i < DF_NITEMS; i++) printf(i ? ",%d" : "%d", b->bag[i]);
    printf(" innov=");
    if (!b->has_innov) printf("-");
    else {
        const char *ls[DF_NLINES];
        int nl = 0;
        for (int l = 0; l < DF_NLINES; l++) if (b->innov[l]) ls[nl++] = DF_LINES[l].id;
        qsort(ls, nl, sizeof ls[0], cmpstr);
        for (int k = 0; k < nl; k++) {
            int l = 0;
            while (strcmp(DF_LINES[l].id, ls[k])) l++;
            const char *ts[DF_NTYPES];
            int nt = 0;
            for (int t = 0; t < DF_NTYPES; t++) if (b->innov[l] >> t & 1) ts[nt++] = DF_TYPES[t].id;
            qsort(ts, nt, sizeof ts[0], cmpstr);
            printf("%s%s:", k ? ";" : "", ls[k]);
            for (int t = 0; t < nt; t++) printf(t ? "+%s" : "%s", ts[t]);
        }
    }
    printf(" |");
    for (int i = 0; i < b->n[0]; i++) {
        df_dino *c = &b->party[0][i];
        printf(" %d/%d/%u/%d/", c->hp, c->level, c->exp, c->en);
        for (int m = 0; m < c->nmoves; m++) printf(m ? ",%s" : "%s", DF_MOVES[c->moves[m]].id);
    }
    printf(" |");
    for (int i = 0; i < b->n[1]; i++) printf(" %d/%d", b->party[1][i].hp, b->party[1][i].en);
    printf("\n");
}

/* 查询函数对照，格式跟 run.mjs 的 query() 一样 */
static void query(const df_battle *b) {
    static const char *KIND[] = {"", "atk", "def", "sta"};
    static const char *WHY[] = {"ok", "none", "lock", "cooldown", "en"};
    static const char *FM[] = {"player", "foe", "tie"};
    printf("Q");
    for (int side = 0; side < 2; side++) {
        const df_dino *c = &b->party[side][b->active[side]];
        for (int i = -2; i < c->nmoves; i++) {
            df_preview p = df_battle_preview(b, side, i);
            if (p.why == DF_WHY_NONE) printf(" null");
            else printf(" %d/%s/%s/%ld", p.cost, KIND[p.kind], WHY[p.why], lround(p.mult * 1000));
        }
    }
    printf(" %s\n", FM[df_battle_first_mover(b)]);
}

int main(int argc, char **argv) {
    FILE *f = fopen(argc > 1 ? argv[1] : "specs.txt", "r");
    if (!f) { perror("specs"); return 1; }
    static df_battle b;
    int nb = 0, max_ev = 0, max_text = 0, lost = 0;
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        long v[256];
        int n = 0;
        while (*p && n < 256) {
            char *q;
            double d = strtod(p, &q);
            if (q == p) break;
            v[n] = (long)d;
            if (n == 6) v[n] = (long)(d * 1000 + 0.5); /* expMul 记成千分之 */
            n++;
            p = q;
        }
        if (n < 10) continue;
        int k = 0;
        int mode = (int)v[k++];
        df_battle_cfg cfg;
        memset(&cfg, 0, sizeof cfg);
        cfg.seed = (uint32_t)v[k++];
        cfg.kind = (uint8_t)v[k++];
        cfg.trainer = (uint8_t)v[k++];
        cfg.field = (uint8_t)v[k++];
        cfg.legend_cap = (int16_t)v[k++];
        cfg.exp_mul = v[k++] / 1000.0;
        cfg.cards = (uint8_t)v[k++];
        cfg.has_innov = (uint8_t)v[k++];
        for (int i = 0; i < DF_NITEMS; i++) cfg.bag[i] = (uint16_t)v[k++];
        cfg.nparty = (uint8_t)v[k++];
        for (int i = 0; i < cfg.nparty; i++, k += 5) cfg.party[i] = df_make_dino((int)v[k], (int)v[k + 1], (int)v[k + 2], (int)v[k + 3], (int)v[k + 4]);
        cfg.nfoes = (uint8_t)v[k++];
        for (int i = 0; i < cfg.nfoes; i++, k += 2) cfg.foes[i] = df_make_foe((int)v[k], (int)v[k + 1], cfg.kind != DF_BK_TRAINER);
        cfg.ai = mode == 1 ? DF_AI_SIMPLE : DF_AI_GAME;
        cfg.auto_switch = mode != 3;

        if (nb) printf("@@\n");
        nb++;
        df_battle_start(&b, &cfg);
        df_event e;
        while (df_battle_pop(&b, &e)) {}
        int guard = 0;
        while (!b.done && guard < 200) {
            if (b.need == DF_NEED_SWITCH) {
                df_choice sw = {DF_CH_SWITCH, 0, 0, DF_NONE};
                for (int i = 0; i < b.n[0]; i++) if (b.party[0][i].hp > 0) { sw.idx = (int8_t)i; break; }
                df_battle_step(&b, sw);
                printf("S %d %u\n", b.turn, b.rng_draws);
                print_events(&b);
                continue;
            }
            guard++;
            if (mode != 1) query(&b);
            df_choice ch = mode == 1 ? df_battle_auto_choice(&b) : policy(&b, draw(&b));
            df_battle_step(&b, ch);
            if (b.nev > max_ev) max_ev = b.nev;
            if (b.ntext > max_text) max_text = b.ntext;
            lost |= b.ev_lost;
            printf("S %d %u\n", b.turn, b.rng_draws);
            print_events(&b);
        }
        if (!b.done) b.outcome = DF_OUT_LOSE;
        end_line(&b);
    }
    printf("@@\nC 一步最多 %d 个事件、%d 字节文字%s\nsizeof(df_battle)=%zu sizeof(df_dino)=%zu sizeof(df_event)=%zu\n", max_ev, max_text,
           lost ? "，有装不下的" : "", sizeof(df_battle), sizeof(df_dino), sizeof(df_event));
    return 0;
}
