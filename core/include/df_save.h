/* 存档：游戏进度 G 加上鸭子站在哪、几点、第几天，整块写进平台给的存储。
 * 照 pokeemerald 的做法存两份轮着写：每份带计数和校验，读的时候挑校验对、计数大的那份，
 * 写到一半断电也还有上一份。平台没给存储（测试程序）就什么都不存。 */
#pragma once
#include <stdint.h>
#include "df_core.h"
#include "df_game.h"

/* 鸭子在哪、钟点 */
typedef struct {
    char map[16];
    int16_t x, y;
    uint8_t dir;
    uint8_t pad[3];
    int32_t minute, day;
    uint8_t talks[32], days_seen[32];
} df_place;

void save_bind(const df_platform *pf);
/* 有没有能读的存档；有的话把地点写进 *out（标题页「继续」底下写第几天、在哪） */
int save_peek(df_place *out);
/* 写一份：G 和 *p */
int save_write(const df_place *p);
/* 读进 G 和 *p，成功返回 1 */
int save_read(df_place *p);
