/* 游戏进度：标记位、星章、打赢过的驯龙客、队伍、行囊、银元。
 * 全是定长数组、没有指针，整块就能存进 flash。 */
#pragma once
#include <stdint.h>
#include "df_battle.h"
#include "df_story_data.h"

#define DF_BOX_MAX 24

typedef struct {
    uint8_t flags[(DF_NFLAGS + 7) / 8];
    uint8_t beaten[(DF_NTRAINERS + 7) / 8]; /* 打赢过的驯龙客，按 DF_TR_* */
    uint8_t badges;                         /* 按 DF_BADGE_* 的位 */
    uint8_t starter;                        /* 开局挑的恐龙 DF_SP_*，DF_NONE 还没挑 */
    uint32_t money;
    uint16_t bag[DF_NITEMS];
    df_dino party[DF_PARTY_MAX];
    uint8_t nparty;
    df_dino box[DF_BOX_MAX];                /* 队伍满了送回牧场的 */
    uint8_t nbox;
    uint32_t next_uid;
    uint32_t seed;                          /* 对战用的随机数，每场往后推 */
    uint8_t seen[(DF_NSPECIES + 7) / 8];    /* 图鉴：见过的恐龙，按 DF_SP_* */
    uint8_t caught[(DF_NSPECIES + 7) / 8];  /* 图鉴：收服过的 */
} df_game;

extern df_game G;

void game_new(void);
int game_flag(int f);
void game_set(int f);
int game_beaten(int tr);
void game_beat(int tr);
int game_badge(int b);
int game_nbadges(void);
/* 按名字查标记位：badge_<id> 查星章，tr_<id> 查驯龙客，其余查 DF_FLAG_NAMES；没有这个名字返回 0 */
int game_flag_named(const char *name);
/* 加一只恐龙：队伍满了送进牧场。返回 1 进了队伍 */
int game_add_dino(int sp, int level);
void game_heal(void);
/* 自己养的恐龙按等级长到第几形态：8 级亚成体、14 级成体、22 级古王（传说种一直是古王） */
int game_grow_form(int sp, int level);
/* 图鉴 */
int game_seen(int sp);
int game_caught(int sp);
void game_mark_seen(int sp);
void game_mark_caught(int sp);
int game_can_fight(void); /* 队里有没有还站得起来的 */
