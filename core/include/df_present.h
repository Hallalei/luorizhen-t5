/* 把 240×160 的游戏画面放大 2 倍、按需旋转，写进屏幕的帧缓冲；
 * 以及反过来，把屏幕上的触点换算回游戏坐标。两个平台层共用，电脑版能测到。
 *
 * 屏幕坐标系用屏幕自己的（T5AI-Board 的 3.5 寸屏原生是竖的 320×480）。
 * rot = 0：屏幕本身是横的 480×320，不转（电脑版默认）
 * rot = 90：游戏画面顺时针转 90° 显示在竖屏上
 * rot = 270：逆时针转 90°
 */
#pragma once
#include <stdint.h>
#include "df_core.h"

#define DF_SCALE 2

typedef struct {
    int rot;          /* 0 / 90 / 270 */
    int swap;         /* 1：RGB565 高低字节对调（有的屏要） */
    int scr_w, scr_h; /* 屏幕原生宽高 */
} df_screen;

void df_present(const df_screen *s, const uint16_t *game, uint16_t *screen);

/* 屏幕坐标 → 游戏坐标，落在画面外返回 0 */
int df_touch_map(const df_screen *s, int sx, int sy, int16_t *gx, int16_t *gy);
