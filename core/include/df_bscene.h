/* 对战画面：拿 df_battle.h 的规则开一场，播事件、收玩家的选择，打完把队伍、行囊、银元写回 G。 */
#pragma once
#include <stdint.h>
#include "df_core.h"

typedef struct {
    uint8_t wild;     /* 1 野生，0 驯龙客 */
    uint8_t who;      /* 野生是恐龙 DF_SP_*，否则驯龙客 DF_TR_* */
    uint8_t level;    /* 野生的等级 */
    uint8_t gym;      /* 剧情里的擂台战 */
    uint8_t no_lose;  /* 输了也不算（剧情里的教学战） */
    uint8_t bg;       /* 战场背景，地图的 pal（DF_PAL_*） */
} df_fight;

void bs_start(const df_fight *f);
/* 招式系的小牌子（14×14，一个字带底色）：对战的招式按钮、图鉴的克制页共用 */
void bs_type_tag(int x, int y, int type);
int bs_active(void);
void bs_update(uint32_t dt, const df_touch *t);
void bs_draw(void);
/* 刚打完那场的结果：DF_OUT_*；套到的恐龙已经进了队伍或牧场，caught_sp 是它的种类（没有是 DF_NONE） */
int bs_outcome(void);
int bs_caught_sp(void);
uint32_t bs_money(void);
/* 测试用：现在在哪个阶段（0 播事件 1 选指令 2 选招 3 选项框 4 收尾），没在打返回 -1 */
int bs_debug_phase(void);
/* 测试用：1 = 替玩家点（照自动打的挑法出招，字和动画一下过去） */
void bs_debug_auto(int on);
/* 测试用：开到现在被逼换人、学招问句各出现过几次 */
void bs_debug_counts(int *sw, int *learn);
