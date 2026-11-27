/* 剧情脚本：原版 port-src/data/story 的脚本树由 tools/export-story.mjs 摊平成一串指令（core/data/story.c），
 * 这里一条条往下跑。if、选项、问句、输赢都编成了跳转，call 已经展开，所以跑到哪儿只要记一个指令位置。
 * 遇到要等的（对话框、选项、开战）就停下，等那边完了再接着跑。 */
#pragma once
#include <stdint.h>
#include "df_story_data.h"

enum {
    OP_END,     /* 整段结束 */
    OP_SAY,     /* who 镇民 id（有头像）或 NULL；s 一句话 */
    OP_SET,     /* 立标记位 n */
    OP_STARTER, /* 记下开局挑的恐龙 n */
    OP_JNOT,    /* 条件 c 不成立跳到 j */
    OP_JMP,     /* 跳到 j */
    OP_MENU,    /* 让玩家挑：后面跟 n 条 OP_CHOICE（s 选项，j 挑了跳到哪）；s 是标题或 NULL */
    OP_CHOICE,
    OP_ASK,     /* 问句 s，选「好」往下走，选「算了」跳到 j */
    OP_FIGHT,   /* 跟驯龙客 n 打，a 为 1 是擂台；赢了立「打赢过」标记往下走，没赢跳到 j */
    OP_WILD,    /* 跟野生恐龙 n（a 级）打，b 为 1 是输了也不算；输了（且 b 为 0）跳到 j */
    OP_GIVE,    /* 给道具 n（DF_ITEM_*，DF_NONE 是离线版没有的东西）a 个，s 是提示 */
    OP_DINO,    /* 恐龙 n（a 级）加入队伍 */
    OP_TEACH,   /* 教招 n，没学跳到 j */
    OP_BADGE,   /* 拿到星章 n */
    OP_ACT,     /* 做一件事 n（DF_ACT_*） */
    OP_WARP,    /* 换到图 s 的 (a,b)，朝 n */
    OP_WALK,    /* 鸭子往 n 方向退一格 */
    OP_EMOTE,   /* who 头上冒表情 n（hud_icons 第几格）；who 为 NULL 是鸭子自己 */
};
enum { DF_ACT_HEAL, DF_ACT_TRAIN, DF_ACT_SHUTTLE, DF_ACT_EVOLVE, DF_ACT_ARCH, DF_ACT_SHOP };

/* 条件：逆波兰，每个数高 4 位是种类、低 12 位是参数，0 结尾 */
enum { DF_C_FLAG = 1, DF_C_BADGE, DF_C_BADGES, DF_C_TEST, DF_C_NOT, DF_C_AND, DF_C_OR, DF_C_TR };
enum { DF_T_HASEGG, DF_T_BUNDLE_FISH, DF_T_BUNDLE_NET, DF_T_CAN_GYM, DF_T_ARCHTODO };

typedef struct {
    uint8_t op, a, b;
    uint16_t n;
    int16_t j;
    const char *s, *who;
    const uint16_t *c;
} df_op;
typedef struct { const char *key; int16_t pc; } df_entry;
/* 地图上一格能点的东西或踩上去的格子；bed 为 1 是床（看完了晚上可以睡） */
typedef struct { const char *map; uint8_t x, y; int16_t pc; uint8_t bed; } df_obj;

extern const df_op DF_OPS[];
extern const int DF_NOPS;
extern const df_entry DF_ENTRIES[];
extern const int DF_NENTRIES;
extern const df_obj DF_OBJS[];
extern const int DF_NOBJS;
extern const df_obj DF_TRIGS[];
extern const int DF_NTRIGS;
extern const char *const DF_FLAG_NAMES[DF_NFLAGS];

/* ---------- 跑脚本 ---------- */

/* 脚本要外面帮忙做的事：换图、退一格、冒表情、开战、睡觉、开店……由 town.c 提供 */
typedef struct {
    void (*warp)(const char *map, int x, int y, int dir);
    void (*walk)(int dir);
    void (*emote)(const char *who, int icon);
    /* 开战：wild 为 1 时 who 是恐龙、level 等级；否则 who 是驯龙客。打完调 story_battle_done */
    void (*battle)(int wild, int who, int level, int gym, int no_lose);
} df_story_host;

void story_bind(const df_story_host *h);
/* 按名字找入口（原版脚本名，比如 "gym1.boss"），没有返回 -1 */
int story_find(const char *key);
void story_run(int pc);
int story_active(void);
/* 每帧调：对话框、选项框收触摸；脚本往下跑到要等的地方 */
void story_update(uint32_t dt, int tapped, int down, int x, int y);
void story_draw(void);
/* 开战那边打完了：outcome 是 DF_OUT_*（df_battle.h） */
void story_battle_done(int outcome);
/* 队里伙伴到了等级就长一个形态，说一句（打赢、套到之后也要调） */
void story_evolve_check(void);
/* 条件成不成立（地图上的人什么时候出现也用它） */
int story_cond(const uint16_t *c);
