/* 整张地图拼成一张大图（BMP），看布局用。用法：build/mapshot 图 输出.bmp [x y] */
#include "df_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void nolog(const char *m) { (void)m; }
static uint16_t fb[DF_W * DF_H];

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "用法：mapshot 图 输出.bmp [x y [涂红挡路]]\n"); return 2; }
    df_platform pf = {nolog, NULL, NULL, NULL};
    df_init(&pf);
    int x = 0, y = 0;
    for (int i = 0; i < df_debug_map_count(); i++) {
        int px, py;
        const char *id = df_debug_map_at(i, &px, &py);
        if (!strcmp(id, argv[1])) { x = px; y = py; }
    }
    if (argc > 4) { x = atoi(argv[3]); y = atoi(argv[4]); }
    df_debug_warp(argv[1], x, y);
    df_touch none = {0, 0, 0};
    for (int f = 0; f < 30; f++) df_frame(16, &none, fb);
    int W, H;
    df_debug_map_size(&W, &H);
    if (W < DF_W) W = DF_W;
    if (H < DF_H) H = DF_H;
    uint16_t *big = calloc((size_t)W * H, 2);
    for (int cy = 0; cy < H; cy += DF_H)
        for (int cx = 0; cx < W; cx += DF_W) {
            int ox = cx + DF_W > W ? W - DF_W : cx, oy = cy + DF_H > H ? H - DF_H : cy;
            df_debug_render_at(ox, oy, fb);
            for (int r = 0; r < DF_H; r++)
                for (int c = 0; c < DF_W; c++) big[(oy + r) * W + ox + c] = fb[r * DF_W + c];
        }
    /* 有第 6 个参数就把挡路的格子涂红（看哪儿是墙却画成了空地） */
    if (argc > 5)
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
                if (df_debug_solid(x / 16, y / 16)) {
                    uint16_t v = big[y * W + x];
                    int r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
                    r = (r + 31) / 2; g = g / 2; b = b / 2;
                    big[y * W + x] = (uint16_t)(r << 11 | g << 5 | b);
                }
    FILE *f = fopen(argv[2], "wb");
    int rowb = W * 3, pad = (4 - rowb % 4) % 4, size = 54 + (rowb + pad) * H;
    unsigned char hd[54] = {'B', 'M'};
    *(int *)(hd + 2) = size; *(int *)(hd + 10) = 54; *(int *)(hd + 14) = 40;
    *(int *)(hd + 18) = W; *(int *)(hd + 22) = H; *(short *)(hd + 26) = 1; *(short *)(hd + 28) = 24;
    fwrite(hd, 1, 54, f);
    for (int r = H - 1; r >= 0; r--) {
        for (int c = 0; c < W; c++) {
            uint16_t v = big[r * W + c];
            unsigned char p[3] = {(unsigned char)((v & 31) * 255 / 31), (unsigned char)(((v >> 5) & 63) * 255 / 63), (unsigned char)((v >> 11) * 255 / 31)};
            fwrite(p, 1, 3, f);
        }
        fwrite("\0\0\0", 1, (size_t)pad, f);
    }
    fclose(f);
    printf("%s %dx%d\n", argv[2], W, H);
    return 0;
}
