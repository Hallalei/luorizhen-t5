#include "df_present.h"
#include <string.h>

static inline uint16_t sw(uint16_t p, int swap) { return swap ? (uint16_t)((p >> 8) | (p << 8)) : p; }

/* 游戏画面放大后居中，屏幕比画面大时四周留黑 */
static void offsets(const df_screen *s, int *ox, int *oy)
{
    int gw = DF_W * DF_SCALE, gh = DF_H * DF_SCALE;
    int vw = s->rot ? s->scr_h : s->scr_w; /* 转过来以后的横向宽度 */
    int vh = s->rot ? s->scr_w : s->scr_h;
    *ox = (vw - gw) / 2;
    *oy = (vh - gh) / 2;
}

void df_present(const df_screen *s, const uint16_t *game, uint16_t *screen)
{
    int W = s->scr_w, H = s->scr_h, ox, oy;
    offsets(s, &ox, &oy);
    if (ox || oy)
        for (int i = 0; i < W * H; i++) screen[i] = 0;

    if (s->rot == 0) {
        for (int y = 0; y < DF_H; y++) {
            const uint16_t *src = game + y * DF_W;
            uint16_t *d0 = screen + (oy + y * 2) * W + ox;
            uint16_t *d1 = d0 + W;
            for (int x = 0; x < DF_W; x++) {
                uint16_t p = sw(src[x], s->swap);
                d0[2 * x] = d0[2 * x + 1] = p;
                d1[2 * x] = d1[2 * x + 1] = p;
            }
        }
        return;
    }
    /* 竖屏：屏幕上的一行对应游戏里的一列。按屏幕的行顺序写：
     * 先在 line 里拼好一行，再整行拷出去，下一行一模一样再拷一次。
     * 屏幕帧缓冲在板子上是外部 PSRAM，跳着写很慢（实测 60 毫秒一帧）。 */
    static uint16_t line[DF_H * DF_SCALE + 64];
    int gh2 = DF_H * DF_SCALE;
    for (int gx = 0; gx < DF_W; gx++) {
        int vx = ox + gx * 2;
        int py = s->rot == 90 ? vx : H - 2 - vx; /* 这一列落在屏幕哪一行 */
        /* rot 90：屏幕从左到右是游戏从下到上；rot 270 反过来 */
        for (int gy = 0; gy < DF_H; gy++) {
            uint16_t p = sw(game[gy * DF_W + gx], s->swap);
            int i = s->rot == 90 ? gh2 - 2 - gy * 2 : gy * 2;
            line[i] = line[i + 1] = p;
        }
        int px0 = s->rot == 90 ? W - oy - gh2 : oy;
        memcpy(screen + py * W + px0, line, sizeof(uint16_t) * (size_t)gh2);
        memcpy(screen + (py + 1) * W + px0, line, sizeof(uint16_t) * (size_t)gh2);
    }
}

int df_touch_map(const df_screen *s, int sx, int sy, int16_t *gx, int16_t *gy)
{
    int ox, oy, vx, vy;
    offsets(s, &ox, &oy);
    if (s->rot == 0) { vx = sx; vy = sy; }
    else if (s->rot == 90) { vx = sy; vy = s->scr_w - 1 - sx; }
    else { vx = s->scr_h - 1 - sy; vy = sx; }
    vx = (vx - ox) / DF_SCALE;
    vy = (vy - oy) / DF_SCALE;
    if (vx < 0 || vy < 0 || vx >= DF_W || vy >= DF_H) return 0;
    *gx = (int16_t)vx;
    *gy = (int16_t)vy;
    return 1;
}
