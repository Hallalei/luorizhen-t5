/* 软件画图：往 240×160 的 RGB565 画面上画。 */
#pragma once
#include <stdint.h>

typedef struct {
    uint16_t w, h;
    uint16_t npal;
    const uint16_t *pal;   /* RGB565 */
    const uint8_t *alpha;  /* 每个色号的不透明度：255 照画，0 不画，中间的跟底下混合 */
    const uint8_t *px;     /* 每像素一个色号 */
} df_img;

#define DF_RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

void gfx_target(uint16_t *fb);
uint16_t *gfx_fb(void);
void gfx_clear(uint16_t c);
void gfx_rect(int x, int y, int w, int h, uint16_t c);
/* 把画面按 a/256 压暗（影子） */
void gfx_shade(int x, int y, int w, int h, int a);
/* 半透明色块，a 0–255 */
void gfx_rect_a(int x, int y, int w, int h, uint16_t c, int a);
/* 两个 RGB565 颜色混合：a=255 全是 fg */
uint16_t gfx_mix(uint16_t bg, uint16_t fg, int a);
/* 从图集 img 的 (sx,sy) 取 w×h 一块，画到 (dx,dy)；flip 为 1 时左右翻 */
void gfx_blit(const df_img *img, int sx, int sy, int w, int h, int dx, int dy, int flip);
/* 同上，整块再乘一个不透明度 ga（0–255），走到树冠后面时用 */
void gfx_blit_a(const df_img *img, int sx, int sy, int w, int h, int dx, int dy, int flip, int ga);
/* 缩放着画（取最近的像素），源 sw×sh 画成 dw×dh */
void gfx_blit_scaled(const df_img *img, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh);
/* 以 (cx,cy) 为圆心的一团光，中心不透明度 a0，往外渐弱到 0 */
void gfx_glow(int cx, int cy, int r, uint16_t c, int a0);
/* 3×5 的小数字和英文大写，调试用 */
void gfx_text_small(int x, int y, const char *s, uint16_t c);
/* 九宫格面板：img 四角 b×b 照画，边和中间拉伸 */
void gfx_nine(const df_img *img, int x, int y, int w, int h, int b);
