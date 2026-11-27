/* 回合制对战的规则（不画画）。照 port-src/battle/engine.js 和 ai.js 翻译，数据在 df_dinos.h。
 *
 * 用法：
 *   df_battle_start(&b, &cfg);           开打，b.ev 里是开场的事件（野生的××窜了出来……）
 *   画面一个个取 df_battle_pop，播完了再按 b.need 让玩家选：
 *     DF_NEED_ACTION  选招、道具、换龙、撤退、口诀卡，交给 df_battle_step
 *     DF_NEED_SWITCH  场上伙伴累趴了，选一只顶上，交给 df_battle_step（type 填 DF_CH_SWITCH）
 *     DF_NEED_DONE    打完了：b.outcome、b.money、df_battle_caught，b.party[0] 是打完的我方队伍
 *   升级学招遇到四招满了，会出一条 DF_EV_LEARN（sub 为 DF_LEARN_ASK），
 *   让玩家选替掉哪招后调 df_battle_learn。
 *
 * 结构里没有指针，df_dino 可以整块存进 flash；df_battle 也能整块拷贝。
 * 全部状态都在结构里，不用 malloc，不碰全局变量。
 *
 * 借鉴：
 * - Pokemon Showdown sim/battle.ts 的 requestState（'move' / 'switch'）：一回合中途伙伴累趴，
 *   对战停在「等玩家选人」上，选完接着把这回合走完。这里是 b.need。
 * - Showdown 一回合输出一串事件日志、画面照着播；这里是 b.ev，每次 step 清空重写。
 * - pokeemerald battle_main.c 的战斗状态全是定长数组（gBattleMons[MAX_BATTLERS_COUNT]），
 *   这里队伍、事件、文字缓冲都定长。
 */
#pragma once
#include <stdint.h>
#include "df_dinos.h"

#define DF_PARTY_MAX 6
#define DF_EV_MAX 192      /* 一次 step 最多多少个事件；普通回合最多 28 个，六只一起升好几级学招要上百个 */
#define DF_TEXT_BUF 6144   /* 一次 step 的文字缓冲（UTF-8 字节）；普通回合最多约 680 字节 */
#define DF_TEXT_NONE 0xFFFF

/* ---------- 恐龙 ---------- */

/* 一只恐龙。br 是分化选了第几个（DF_NONE 没选过，按第一个算）；arch 是驯养流派 DF_ARCH_* 或 DF_NONE；
 * status 是 DF_STATUS_* 或 DF_NONE；foe 为 1 是野生或对手的恐龙（能力打折、没有天性和分化）。
 * shiny、deco 只管长什么样，对战规则不看。 */
typedef struct {
    uint32_t uid;
    uint32_t exp;
    uint16_t hp;
    uint8_t sp, level, form, br, arch, en;
    uint8_t status, status_turns;
    uint8_t nmoves, moves[4];
    uint8_t foe;
    uint8_t shiny;            /* 异色：换一套配色，对战不受影响 */
    uint8_t deco;             /* 戴的装饰，0 没戴 */
} df_dino;

typedef struct { int hp, atk, def, spd; } df_stats;

/* 新的一只：form 0–3（传说恐龙总是 3），br、arch 不要就填 DF_NONE；招式按等级学到的最后四招；体力满、元气满。uid 由调用方填。 */
df_dino df_make_dino(int sp, int level, int form, int br, int arch);
/* 野生或对手的恐龙：形态按等级，招式保证有一招强攻；wild 为 0 时（对手驯龙客）招式精简成两强攻一变化 */
df_dino df_make_foe(int sp, int level, int wild);
df_stats df_stats_of(const df_dino *c);
int df_form_at(int level);                 /* 野生恐龙几级是第几形态 */
uint32_t df_exp_for_level(int level);
double df_exp_ratio(const df_dino *c);     /* 这一级的经验条走了多少，0–1 */
/* 名字：「亚成体副栉龙」「短冠镇群副栉龙」「山东龙」，写进 buf，返回 buf */
const char *df_dino_name(const df_dino *c, char *buf, int n);
int df_dino_value(const df_dino *c);       /* 天性 DF_VALUE_*，对方恐龙没有天性，返回 DF_NONE */
int df_foe_exp(const df_dino *c);          /* 打倒它给的基础经验 */
int df_foe_catch(const df_dino *c);        /* 套索难度，0 是套不了（传说恐龙） */
/* 学招：slot 0–3 替掉那一招，-1 不学。返回 1 学了 */
int df_learn_swap(df_dino *c, int slot, int move);

/* ---------- 对战 ---------- */

enum { DF_BK_WILD, DF_BK_TRAINER, DF_BK_GYM };   /* 野生 / 驯龙客 / 擂台（剧情里 gym: true 的那几场） */
enum { DF_AI_GAME, DF_AI_SIMPLE };               /* 对方怎么出招：ai.js（游戏里用的）/ engine.js 里的简单版（runAutoBattle 用） */
enum { DF_SIDE_PLAYER, DF_SIDE_FOE };
enum { DF_OUT_NONE, DF_OUT_WIN, DF_OUT_LOSE, DF_OUT_RUN, DF_OUT_CAUGHT };
enum { DF_NEED_ACTION, DF_NEED_SWITCH, DF_NEED_DONE };

typedef struct {
    uint8_t kind;          /* DF_BK_* */
    uint8_t trainer;       /* DF_TR_* 或 DF_NONE */
    uint8_t field;         /* 场地 DF_FIELD_*；DF_NONE 用驯龙客自带的 */
    uint8_t ai;            /* DF_AI_* */
    uint8_t auto_switch;   /* 1：伙伴累趴自动换第一只能打的（engine.js stepBattle 的做法），不停下来问 */
    uint8_t no_lose;       /* 剧情里输了不回驿站：对战规则不看它，原样带给调用方 */
    df_dino party[DF_PARTY_MAX]; uint8_t nparty;
    df_dino foes[DF_PARTY_MAX]; uint8_t nfoes;   /* nfoes 为 0 时按驯龙客的队伍生成 */
    uint32_t seed;
    int16_t legend_cap;    /* 传说恐龙最高长到几级，-1 不限 */
    double exp_mul;        /* 经验倍率，0 当 1 */
    uint16_t bag[DF_NITEMS];
    uint8_t cards;         /* 有哪几张口诀卡，按 DF_CARD_* 的位 */
    uint8_t has_innov;     /* 1：记「奇招破局」（第一次用某系打中某族）；innov 进出都要拷 */
    uint16_t innov[DF_NLINES]; /* 每族被哪几系打中过，按 DF_TYPE_* 的位 */
} df_battle_cfg;

/* 玩家的选择 */
enum { DF_CH_MOVE, DF_CH_ITEM, DF_CH_SWITCH, DF_CH_RUN, DF_CH_CARD };
#define DF_MOVE_GATHER (-1)  /* 喘口气 */
#define DF_MOVE_BRACE (-2)   /* 扎稳硬顶 */
typedef struct {
    uint8_t type;    /* DF_CH_* */
    int8_t idx;      /* 招式 0–3 或 DF_MOVE_*；换龙换第几只 */
    uint8_t id;      /* 道具 DF_ITEM_*、口诀卡 DF_CARD_* */
    uint8_t target;  /* 道具给第几只，DF_NONE 给场上那只 */
} df_choice;

/* 事件：画面一个个播 */
enum { DF_EV_TEXT, DF_EV_ANIM, DF_EV_HP, DF_EV_REFRESH, DF_EV_EXP, DF_EV_LEVELUP, DF_EV_LEARN, DF_EV_END };
/* 动画（DF_EV_ANIM 的 sub），括号里是带的参数 */
enum {
    DF_AN_INTRO,   /* 开场 */
    DF_AN_SEND,    /* 放出来 */
    DF_AN_RECALL,  /* 收回 */
    DF_AN_FAINT,   /* 累趴 */
    DF_AN_ATTACK,  /* 出招（arg 招式） */
    DF_AN_HIT,     /* 挨打（a 伤害，b 暴击，arg 倍率×100） */
    DF_AN_BUFF,    /* 变化招（arg 招式） */
    DF_AN_STAT,    /* 能力变化（arg 1 升 0 降） */
    DF_AN_STATUS,  /* 异常（arg DF_STATUS_*） */
    DF_AN_MARK,    /* 记上标记（arg DF_MARK_*） */
    DF_AN_GUARD,   /* 守御（a 1 挡住了，arg 招式） */
    DF_AN_HEAL,    /* 回血 */
    DF_AN_GATHER,  /* 喘口气 */
    DF_AN_SPIRIT,  /* 临场绝招（arg DF_SPIRIT_*） */
    DF_AN_CARD,    /* 亮口诀卡（arg DF_CARD_*） */
    DF_AN_CATCH,   /* 甩套索（a 晃了几下，b 1 套住了） */
    DF_NAN
};
enum { DF_LEARN_NEW, DF_LEARN_ALREADY, DF_LEARN_ASK };
/* kind 是 DF_EV_*；side 哪边；slot 队伍里第几只；text 是文字在 b->text 里的位置（DF_TEXT_NONE 没有）。
 * HP：a 从多少到 b；EXP：a 从多少到 b（slot 是我方第几只）；LEVELUP：a 新等级；
 * LEARN：sub 是 DF_LEARN_*，arg 招式；END：sub 是 DF_OUT_*。所有带字的事件都有 text。 */
typedef struct {
    uint8_t kind, sub, side, slot;
    uint16_t arg, text;
    int32_t a, b;
} df_event;

typedef struct { int8_t boosts[DF_NSTAT]; uint8_t locks[4]; uint16_t guard_turn; uint8_t guarding; } df_vol;
typedef struct { uint8_t slot, turns; uint16_t amt; } df_remold;

typedef struct {
    /* 设置 */
    uint8_t kind, trainer, field, field_cleared, ai, auto_switch, no_lose;
    int16_t legend_cap;
    double exp_mul;
    /* 双方：[0] 我方 [1] 对方 */
    df_dino party[2][DF_PARTY_MAX];
    uint8_t n[2], active[2];
    df_vol vol[2];
    uint8_t marks[2][DF_NMARKS];        /* 标记还剩几回合，0 没有 */
    uint8_t mark_order[2][DF_NMARKS], nmark[2]; /* 标记记上的先后（散去时照这个顺序说） */
    uint8_t fainted[2];                 /* 累趴已经播过的，按位 */
    uint8_t act_kind[2], act_slot[2];   /* 这回合双方出的是哪类招（0 没出招，1 强攻 2 守御 3 变化） */
    uint16_t turn;
    uint8_t run_tries;
    uint8_t parts[DF_PARTY_MAX], nparts; /* 这一只对手上场后我方出过场的，按先后 */
    uint8_t ever_out;                    /* 整场出过场的，按位 */
    uint8_t value_said[DF_PARTY_MAX];    /* 天性说过的，按 DF_VALUE_* 位 */
    uint8_t spirit;                      /* 临场绝招用过的，按 DF_SPIRIT_* 位 */
    uint8_t has_innov;
    uint16_t innov[DF_NLINES];
    uint8_t cards, cards_used, guard;
    int8_t card_boost[DF_NSTAT];
    df_remold remold[8]; uint8_t nremold; /* 胃石滩上推迟两回合的回血 */
    uint8_t phases_done[DF_PARTY_MAX];    /* 对方每只首领走过的阶段，按位 */
    uint16_t bag[DF_NITEMS];
    /* 战报：打中几次、几次效果拔群、用过哪些系、用过哪些招 */
    uint16_t log_hits, log_sharp, log_types;
    uint8_t log_used[(DF_NMOVES + 7) / 8];
    /* 进度和结果 */
    uint8_t skip_foe, pend_eot, need, done, outcome;
    int8_t caught;                        /* 套住的是对方第几只，-1 没有 */
    uint32_t money;
    uint32_t rng, rng_draws;
    /* 事件和文字，每次 step 清空 */
    df_event ev[DF_EV_MAX];
    uint16_t nev, evpos;
    uint8_t ev_lost;                      /* 这一步有事件或文字装不下丢了，调试看 */
    uint16_t ntext;
    char text[DF_TEXT_BUF];
} df_battle;

enum { DF_STEP_OK, DF_STEP_CANCEL, DF_STEP_DONE };
/* 招式为什么不能用（df_battle_why） */
enum { DF_WHY_OK, DF_WHY_NONE, DF_WHY_LOCK, DF_WHY_COOLDOWN, DF_WHY_EN };

void df_battle_start(df_battle *b, const df_battle_cfg *cfg);
/* 走一步。OK：走完了一回合（或中途停下等换人，看 b->need）；CANCEL：这步不算（撤不了、道具用不上，b->ev 里有原因）；DONE：打完了 */
int df_battle_step(df_battle *b, df_choice c);
/* 取下一个事件，没有了返回 0 */
int df_battle_pop(df_battle *b, df_event *e);
/* 事件的文字，没有返回 "" */
const char *df_battle_text(const df_battle *b, const df_event *e);
/* 四招满时学不学：slot 0–3 替掉，-1 不学。会往 b->ev 后面追加一句话 */
void df_battle_learn(df_battle *b, int party_slot, int move, int slot);

static inline df_dino *df_battle_active(df_battle *b, int side) { return &b->party[side][b->active[side]]; }
/* 下一回合这招能不能用（按钮变灰用），返回 DF_WHY_* */
int df_battle_why(const df_battle *b, int side, int idx);
/* 同上，但指定按第几回合算「刚防过」 */
int df_battle_why_turn(const df_battle *b, int side, int idx, int turn);
/* 招式预览：耗多少元气、哪类（1 强攻 2 守御 3 变化）、克制倍率、能不能用（DF_WHY_*，按下一回合算） */
typedef struct { int cost, kind, why; double mult; } df_preview;
df_preview df_battle_preview(const df_battle *b, int side, int idx);
int df_battle_cost(const df_battle *b, int side, int move);
int df_battle_first_mover(const df_battle *b); /* 0 我方快 1 对方快 2 一样快 */
/* 套住的恐龙，没有返回 0 */
int df_battle_caught(const df_battle *b, df_dino *out);
/* 「为什么不能用」的话（DF_TX_WHY_SAY_*），OK 返回 "" */
const char *df_battle_why_say(int why);

/* 自动打：engine.js 里 runAutoBattle 给我方挑招的办法（按估算伤害，偶尔乱挑） */
df_choice df_battle_auto_choice(df_battle *b);
