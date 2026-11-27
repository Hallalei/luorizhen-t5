/* 游戏核心对平台层的接口。
 *
 * 核心只认一块 240×160 的 RGB565 画面和一个触点，不碰任何硬件。
 * 平台层（host-sdl、host-t5）负责：每帧调 df_frame，把画面放大 2 倍刷上屏，
 * 把屏幕触点换算成游戏像素坐标传进来。
 */
#pragma once
#include <stdint.h>

#define DF_W 240
#define DF_H 160

typedef struct {
    uint8_t down;   /* 手指按着为 1 */
    int16_t x, y;   /* 游戏像素坐标（0..DF_W-1, 0..DF_H-1），没按时无意义 */
} df_touch;

/* 平台层提供给核心的东西，核心不直接调系统函数 */
typedef struct {
    void (*log)(const char *msg);
    /* 存档：两份（slot 0、1）轮着写，整块读写，返回读写了多少字节，失败 -1。不存档的平台填 NULL */
    int (*save_write)(int slot, const void *buf, uint32_t n);
    int (*save_read)(int slot, void *buf, uint32_t cap);
    /* 大块内存（对战 3D 恐龙用，约 120 KB，只拿一次不还）。板子上从 PSRAM 拿；NULL 就不画 3D */
    void *(*big_alloc)(uint32_t n);
} df_platform;

void df_init(const df_platform *pf);

/* dt_ms：距上一帧过了多少毫秒；fb：DF_W*DF_H 个像素，行优先 */
void df_frame(uint32_t dt_ms, const df_touch *touch, uint16_t *fb);

/* 调试用：把游戏钟拨到一天里的第几分钟（比如 20*60+30 是晚上 8 点半），电脑版截图测夜景用 */
/* 一行现状（图、格子、开着的界面），板子串口每 5 秒报一次 */
void df_debug_status(char *buf, int n);
void df_debug_set_clock(int minute_of_day);
/* 调试用：把鸭子放到 map 的 (x,y)，没有这张图就不动 */
void df_debug_warp(const char *map, int x, int y);
void df_debug_stage(int n); /* 主线进度拨到第 n 步 */
/* 测试用：一共几张图；第 i 张图的 id 和一个站得住的格子（第一个出入口） */
int df_debug_map_count(void);
void df_debug_check_maps(void (*out)(const char *));
/* 测试用：相机摆在 (cx,cy) 像素画一帧；当前地图的像素大小 */
void df_debug_render_at(int cx, int cy, uint16_t *fb);
void df_debug_map_size(int *w, int *h);
int df_debug_solid(int x, int y);
const char *df_debug_map_at(int i, int *x, int *y);
/* 调试用：给一队 lv 级的伙伴和几样道具 */
void df_debug_party(int lv);
/* 调试用：马上开打；wild 为 1 时 who 是恐龙编号、level 等级，否则 who 是驯龙客编号 */
void df_debug_fight(int wild, int who, int level);
