/* 地图界面：点右上角钟底下的地图按钮打开，游戏停住。
 * 「这一带」画眼下这张图（路、水、草丛、房子、树），标出你在哪、每个出口通哪儿、目标在哪；
 * 「全图」把 20 张图按方位摆在一起，点一块看那一带。照 pokeemerald 的 region_map.c：你在的地方一闪一闪，
 * 点到哪块就在底下写它的名字。 */
#pragma once
#include <stdint.h>
#include "df_core.h"
#include "df_map.h"

typedef struct {
    const df_map *const *maps; /* 全部地图 */
    int nmaps;
    const df_map *cur;         /* 你在哪张图 */
    int px, py;                /* 你在哪格 */
    int gx, gy;                /* 当前图上该往哪格走（目标本身，或者通向目标的出口、火车头），-1 没有 */
    const char *goal_map;      /* 目标最后在哪张图，NULL 没有 */
    int gmx, gmy;              /* 目标在 goal_map 上哪格，-1 不知道 */
    const char *goal_text;     /* 底下写的目标，NULL 不写 */
    uint8_t far;               /* 坐车能去的地方：1 白盐湾 2 千层峡 */
} mv_info;

void mv_open(const mv_info *in);
int mv_active(void);
void mv_update(uint32_t dt, const df_touch *t);
void mv_draw(uint32_t anim_ms);
/* 钟底下的地图按钮，左上角 (x,y)，大小 MV_BTN_W×MV_BTN_H */
#define MV_BTN_W 32
#define MV_BTN_H 17
void mv_button_draw(int x, int y);
