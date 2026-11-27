#include "df_core.h"
#include "df_gfx.h"
#include <string.h>

static uint16_t *fb;

void gfx_target(uint16_t *p) { fb = p; }
uint16_t *gfx_fb(void) { return fb; }

void gfx_clear(uint16_t c)
{
    for (int i = 0; i < DF_W * DF_H; i++) fb[i] = c;
}

/* 把矩形裁到画面里；裁完是空的返回 0 */
static int clip(int *x, int *y, int *w, int *h)
{
    if (*x < 0) { *w += *x; *x = 0; }
    if (*y < 0) { *h += *y; *y = 0; }
    if (*x + *w > DF_W) *w = DF_W - *x;
    if (*y + *h > DF_H) *h = DF_H - *y;
    return *w > 0 && *h > 0;
}

void gfx_rect(int x, int y, int w, int h, uint16_t c)
{
    if (!clip(&x, &y, &w, &h)) return;
    for (int j = 0; j < h; j++) {
        uint16_t *row = fb + (y + j) * DF_W + x;
        for (int i = 0; i < w; i++) row[i] = c;
    }
}

void gfx_shade(int x, int y, int w, int h, int a)
{
    if (!clip(&x, &y, &w, &h)) return;
    int k = 256 - a;
    for (int j = 0; j < h; j++) {
        uint16_t *row = fb + (y + j) * DF_W + x;
        for (int i = 0; i < w; i++) {
            uint16_t p = row[i];
            int r = ((p >> 11) & 31) * k >> 8;
            int g = ((p >> 5) & 63) * k >> 8;
            int b = (p & 31) * k >> 8;
            row[i] = (uint16_t)((r << 11) | (g << 5) | b);
        }
    }
}

void gfx_rect_a(int x, int y, int w, int h, uint16_t c, int a)
{
    if (!clip(&x, &y, &w, &h)) return;
    for (int j = 0; j < h; j++) {
        uint16_t *row = fb + (y + j) * DF_W + x;
        for (int i = 0; i < w; i++) row[i] = gfx_mix(row[i], c, a);
    }
}

uint16_t gfx_mix(uint16_t bg, uint16_t fg, int a)
{
    int r = ((bg >> 11) * (255 - a) + (fg >> 11) * a) / 255;
    int g = (((bg >> 5) & 63) * (255 - a) + ((fg >> 5) & 63) * a) / 255;
    int b = ((bg & 31) * (255 - a) + (fg & 31) * a) / 255;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

void gfx_blit(const df_img *img, int sx, int sy, int w, int h, int dx, int dy, int flip)
{
    gfx_blit_a(img, sx, sy, w, h, dx, dy, flip, 255);
}

void gfx_blit_a(const df_img *img, int sx, int sy, int w, int h, int dx, int dy, int flip, int ga)
{
    /* 先按画面裁，再把裁掉的量折回源图 */
    int x0 = dx, y0 = dy, cw = w, ch = h;
    if (!clip(&x0, &y0, &cw, &ch)) return;
    int offx = x0 - dx, offy = y0 - dy;
    for (int j = 0; j < ch; j++) {
        const uint8_t *src = img->px + (sy + offy + j) * img->w;
        uint16_t *dst = fb + (y0 + j) * DF_W + x0;
        for (int i = 0; i < cw; i++) {
            int u = offx + i;
            int col = flip ? sx + (w - 1 - u) : sx + u;
            uint8_t k = src[col];
            int a = img->alpha[k];
            if (ga != 255) a = a * ga / 255;
            if (a == 255) dst[i] = img->pal[k];
            else if (a) dst[i] = gfx_mix(dst[i], img->pal[k], a);
        }
    }
}

void gfx_blit_scaled(const df_img *img, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh)
{
    for (int j = 0; j < dh; j++) {
        int y = dy + j;
        if (y < 0 || y >= DF_H) continue;
        const uint8_t *src = img->px + (sy + j * sh / dh) * img->w + sx;
        uint16_t *dst = fb + y * DF_W;
        for (int i = 0; i < dw; i++) {
            int x = dx + i;
            if (x < 0 || x >= DF_W) continue;
            uint8_t k = src[i * sw / dw];
            int a = img->alpha[k];
            if (a == 255) dst[x] = img->pal[k];
            else if (a) dst[x] = gfx_mix(dst[x], img->pal[k], a);
        }
    }
}

void gfx_glow(int cx, int cy, int r, uint16_t c, int a0)
{
    int r2 = r * r;
    for (int y = cy - r; y <= cy + r; y++) {
        if (y < 0 || y >= DF_H) continue;
        int dy2 = (y - cy) * (y - cy);
        uint16_t *row = fb + y * DF_W;
        for (int x = cx - r; x <= cx + r; x++) {
            if (x < 0 || x >= DF_W) continue;
            int d2 = dy2 + (x - cx) * (x - cx);
            if (d2 >= r2) continue;
            int a = a0 * (r2 - d2) / r2;
            if (a > 0) row[x] = gfx_mix(row[x], c, a);
        }
    }
}

/* 3×5 点阵：每个字 15 位，从上到下、从左到右 */
static const struct { char ch; const char *bits; } GLYPHS[] = {
    {':', "000010000010000"}, {'0', "111101101101111"}, {'1', "010110010010111"}, {'2', "111001111100111"},
    {'3', "111001111001111"}, {'4', "101101111001001"}, {'5', "111100111001111"},
    {'6', "111100111101111"}, {'7', "111001010010010"}, {'8', "111101111101111"},
    {'9', "111101111001111"}, {'A', "010101111101101"}, {'B', "110101110101110"},
    {'C', "011100100100011"}, {'D', "110101101101110"}, {'E', "111100110100111"},
    {'F', "111100110100100"}, {'G', "011100101101011"}, {'H', "101101111101101"},
    {'I', "111010010010111"}, {'K', "101101110101101"}, {'L', "100100100100111"},
    {'M', "101111111101101"}, {'N', "110101101101101"}, {'O', "010101101101010"},
    {'P', "110101110100100"}, {'R', "110101110101101"}, {'S', "011100010001110"},
    {'T', "111010010010010"}, {'U', "101101101101111"}, {'W', "101101111111101"},
    {'X', "101101010101101"}, {'Y', "101101010010010"}, {':', "000010000010000"},
    {'.', "000000000000010"}, {'-', "000000111000000"}, {'/', "001001010100100"},
};

void gfx_text_small(int x, int y, const char *s, uint16_t c)
{
    for (; *s; s++, x += 4) {
        for (unsigned g = 0; g < sizeof GLYPHS / sizeof GLYPHS[0]; g++) {
            if (GLYPHS[g].ch != *s) continue;
            for (int k = 0; k < 15; k++)
                if (GLYPHS[g].bits[k] == '1') gfx_rect(x + k % 3, y + k / 3, 1, 1, c);
            break;
        }
    }
}

void gfx_nine(const df_img *img, int x, int y, int w, int h, int b)
{
    int sw = img->w, sh = img->h, cw = sw - 2 * b, ch = sh - 2 * b, mw = w - 2 * b, mh = h - 2 * b;
    gfx_blit(img, 0, 0, b, b, x, y, 0);
    gfx_blit(img, sw - b, 0, b, b, x + w - b, y, 0);
    gfx_blit(img, 0, sh - b, b, b, x, y + h - b, 0);
    gfx_blit(img, sw - b, sh - b, b, b, x + w - b, y + h - b, 0);
    if (mw > 0) {
        gfx_blit_scaled(img, b, 0, cw, b, x + b, y, mw, b);
        gfx_blit_scaled(img, b, sh - b, cw, b, x + b, y + h - b, mw, b);
    }
    if (mh > 0) {
        gfx_blit_scaled(img, 0, b, b, ch, x, y + b, b, mh);
        gfx_blit_scaled(img, sw - b, b, b, ch, x + w - b, y + b, b, mh);
    }
    if (mw > 0 && mh > 0) gfx_blit_scaled(img, b, b, cw, ch, x + b, y + b, mw, mh);
}
