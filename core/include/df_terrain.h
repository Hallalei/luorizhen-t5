/* 地形画法：一张图除了人和房子以外的东西。照 port-src/scenes/overworld.js 的 draw() 分层：
 * 地面（底图、拼接的路/石/水/地毯、地边）→ 悬崖、矿门、木桥、北墙、挂墙的 → 地上的点
 * → 跟人一起按脚底排序的（草叶、树干、家具、帐篷、林边的树）→ 树冠、拱门、窗口的光 → 天色、光晕。 */
#pragma once
#include <stdint.h>
#include "df_map.h"

/* 地面和贴地的东西（第 1、2 层）。f 是原版的帧号（约 60 帧一秒） */
void terr_ground(const df_map *m, int cx, int cy, uint32_t f);

/* 要跟人一起排序的一块图：sort 是脚底的世界 y */
typedef struct {
    int sort;
    const df_img *img;
    int16_t sx, sy, w, h, dx, dy; /* dx、dy 是屏幕坐标 */
} df_sprite;
/* 把这一屏要排序的地形图块写进 out，返回写了几块。sway_x/sway_y 是刚被踩过的草（-1 没有） */
int terr_sprites(const df_map *m, int cx, int cy, uint32_t f, df_sprite *out, int cap);

/* 最上层：树冠（鸭子在后面时半透明）、矿洞拱门顶、白天窗口透进来的光。px、py 是鸭子的世界像素 */
void terr_front(const df_map *m, int cx, int cy, int px, int py, int minute);

/* 天色（室外重、室内轻）、矿洞压暗、灯和火把的光晕、夜里篝火 */
void terr_light(const df_map *m, int cx, int cy, uint32_t f, int minute);

/* 这一格是不是草丛（走上去可能遇到野生恐龙） */
int terr_grass(char c);
/* 换了风格的图上 (x,y) 这格画出来大概什么颜色，写进 *col。地图界面取颜色用，好跟画面对上。
 * 返回 2：这格盖着整块贴的景（泉、崖、坑），取的是格子中间那点；
 * 返回 1：只换了地面，取的是整块地面的平均色（路、草丛照旧自己的颜色）；返回 0：没换风格 */
int terr_style_col(const df_map *m, int x, int y, uint16_t *col);
