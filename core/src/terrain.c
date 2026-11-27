/* 地形画法，照 port-src/scenes/overworld.js 的 draw()（约 1083–1760 行）逐层搬过来。
 * 原版画之前会先看图集在不在（hasB、hasCliff…），这里的图集都编进固件了，那些备用画法不搬。 */
#include "df_terrain.h"
#include "assets.h"
#include "df_core.h"
#include <stdlib.h>
#include <string.h>

#define TS DF_TS

static const df_map *M;

/* 原版 tileAt：图外面算作树（'Y'） */
static char at(int x, int y)
{
    if (x < 0 || y < 0 || x >= M->w || y >= M->h) return 'Y';
    return M->rows[y * (M->w + 1) + x];
}

static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

static int is_wall(char c) { return c && strchr("WAZLRGCIQBwH", c) != NULL; }
int terr_grass(char c) { return c == '"' || c == 'm' || c == 'u' || c == '1'; }

static int outdoor_light(void) { return M->pal == DF_PAL_LAWN || M->pal == DF_PAL_BEACH || M->pal == DF_PAL_GYM2; }

/* ---------- 47 格拼接 ---------- */

typedef int (*same_fn)(int x, int y);
static int same_road(int x, int y) { char c = at(x, y); return c == ':' || c == '='; }
static int same_stone(int x, int y) { return at(x, y) == '.'; }
static int is_fence(char c) { return c == 'W' || c == 'w' || c == 'H' || c == 'q'; }
static int same_water(int x, int y) { return at(x, y) == '~'; }
static int same_carpet(int x, int y) { char c = at(x, y); return c == 'g' || c == '='; }
static int same_rock(int x, int y) { return at(x, y) == 'X'; }

/* 一格拆成四个 8×8 角，每个角看两边和斜对角是不是同类，从图集第 yoff 行的五种角里挑
 * （照 engine/sprites.js 的 getBlobTile） */
static int blob_col(int v, int h, int d) { return !v && !h ? 1 : !v ? 2 : !h ? 3 : d ? 0 : 4; }
static void blob(const df_img *img, int yoff, same_fn same, int x, int y, int sx, int sy)
{
    int N = same(x, y - 1), E = same(x + 1, y), S = same(x, y + 1), W = same(x - 1, y);
    int q[4][3] = {{0, 0, blob_col(N, W, same(x - 1, y - 1))}, {8, 0, blob_col(N, E, same(x + 1, y - 1))},
                   {0, 8, blob_col(S, W, same(x - 1, y + 1))}, {8, 8, blob_col(S, E, same(x + 1, y + 1))}};
    for (int i = 0; i < 4; i++)
        gfx_blit(img, q[i][2] * 16 + q[i][0], yoff + q[i][1], 8, 8, sx + q[i][0], sy + q[i][1], 0);
}

/* ---------- 地图风格 ----------
 * 几张图照美国西部真实的景点换了样子，素材由 tools/style-art.py 画：
 * 红砂牧道 → 纪念碑谷（橙红沙地、砂岩边、石柱、平顶孤山）
 * 后山 → 黄石大棱镜温泉（泉心深蓝、外圈青黄橙锈红，泉边灰白钙华台地，冒白汽）
 * 白盐湾 → 博纳维尔盐滩（雪白盐壳、凸起的六角裂纹；北边远山，南边锈断的铁路路基） */
typedef struct {
    const char *id;
    const df_img *ground;   /* 64×64 循环贴的底层地面，NULL 照旧 */
    uint8_t redrock;        /* 'Y' 画成砂岩，图里零星的 'Y' 立石柱，南边立孤山 */
    const df_img *decal;    /* 盖在地面上的一整块（地标），左上角在格子 (dx,dy) */
    uint8_t dx, dy;
    uint8_t steam;          /* 贴图中间往上飘白汽 */
    const df_img *decal2;   /* 第二块，左上角在格子 (dx2,dy2) */
    uint8_t dx2, dy2;
    uint8_t bare_walls;     /* 墙格不贴默认地砖，露出贴图 */
} style;
static const style STYLES[] = {
    {"wild1", &img_tiles_style_redsand_64, 1, NULL, 0, 0, 0, NULL, 0, 0, 0},
    {"backhill", NULL, 0, &img_tiles_style_prism, 11, 4, 1, NULL, 0, 0, 0},
    {"hk_street", &img_tiles_style_salt_64, 0, &img_tiles_style_salt_top, 0, 0, 0, &img_tiles_style_salt_bot, 0, 8, 1},
    {"sz_street", &img_tiles_style_canyon_64, 0, &img_tiles_style_canyon_top, 0, 0, 0, &img_tiles_style_canyon_bot, 0, 10, 1},
    {"sz_lab", NULL, 0, &img_tiles_style_crater, 0, 0, 0, NULL, 0, 0, 1},
};
static const style *ST;
static const style *style_of(const df_map *m)
{
    for (unsigned i = 0; i < sizeof STYLES / sizeof STYLES[0]; i++)
        if (!strcmp(STYLES[i].id, m->id)) return &STYLES[i];
    return NULL;
}
/* 图 im 贴在第 (tx,ty) 格起，取 (x,y) 格中间那点；出了图或是透明的返回 0 */
static int img_col(const df_img *im, int tx, int ty, int x, int y, uint16_t *col)
{
    if (!im) return 0;
    int px = (x - tx) * TS + 8, py = (y - ty) * TS + 8;
    if (px < 0 || py < 0 || px >= im->w || py >= im->h) return 0;
    int i = im->px[py * im->w + px];
    if (im->alpha && im->alpha[i] < 128) return 0;
    *col = im->pal[i];
    return 1;
}

int terr_style_col(const df_map *m, int x, int y, uint16_t *col)
{
    const style *st = style_of(m);
    if (!st) return 0;
    if (img_col(st->decal2, st->dx2, st->dy2, x, y, col)) return 2;
    if (img_col(st->decal, st->dx, st->dy, x, y, col)) return 2;
    if (st->redrock && m->rows[y * (m->w + 1) + x] == 'Y') return 2 * img_col(&img_tiles_style_redrock, x, y, x, y, col);
    if (!st->ground) return 0;
    /* 地面有裂纹、碎石，取一个点会花，取整块的平均色；记住上次算的那块 */
    static const df_img *last;
    static uint16_t avg;
    if (last != st->ground) {
        const df_img *g = st->ground;
        uint32_t r = 0, gg = 0, b = 0, n = (uint32_t)g->w * g->h;
        for (uint32_t i = 0; i < n; i++) {
            uint16_t c = g->pal[g->px[i]];
            r += c >> 11; gg += (c >> 5) & 63; b += c & 31;
        }
        avg = (uint16_t)(((r / n) << 11) | ((gg / n) << 5) | (b / n));
        last = g;
    }
    *col = avg;
    return 1;
}

/* 纪念碑谷的孤山：立在南边那排砂岩上（格子 x、第二座带「大拇指」） */
static const struct { uint8_t x, thumb; } BUTTES[] = {{6, 0}, {16, 1}};

/* ---------- 第 1、2 层：地面 ---------- */

/* 地图外面的一圈：松林、红砂、海、裂谷、室内，biome_sheet 第 6、7 行 2×2 一组 */
static void border_tile(int border, int sx, int sy, int wx, int wy, uint32_t f)
{
    static const uint8_t COL[5] = {0, 2, 4, 2, 6};
    gfx_blit(&img_tiles_biome_sheet, (COL[border] + (wx & 1)) * 16, (6 + (wy & 1)) * 16, 16, 16, sx, sy, 0);
    if (border == DF_BORDER_OCEAN && ((wx * 3 + wy * 5 + (int)(f >> 4)) & 7) == 0)
        gfx_rect_a(sx + 3, sy + 7, 6, 1, DF_RGB(255, 255, 255), 64);
}

static void ground_tile(int x, int y, int sx, int sy, uint32_t f)
{
    const df_img *g64 = &img_tiles_grounds_64, *bs = &img_tiles_biome_sheet;
    int b = M->biome;
    char ch = at(x, y);
    if (M->interior && ch == 'X') { gfx_rect(sx, sy, TS, TS, DF_RGB(0x12, 0x0d, 0x0a)); return; }
    if (M->mine && ch == 'X') {
        gfx_rect(sx, sy, TS, TS, DF_RGB(0x10, 0x0c, 0x14));
        blob(&img_tiles_cliffs_cave_sheet, 48, same_rock, x, y, sx, sy);
        return;
    }
    /* 1a. 底下一层地：64×64 一块循环贴 */
    if (ST && ST->ground)
        gfx_blit(ST->ground, (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else if (M->interior)
        gfx_blit(&img_tiles_interior_sheet, M->floor_x + (x & 1) * 16, 48 + (y & 1) * 16, 16, 16, sx, sy, 0);
    else if (M->mine)
        gfx_blit(g64, 192 + (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else if (b == DF_BIO_CANYON || b == DF_BIO_RIFT || M->pal == DF_PAL_GYM2)
        gfx_blit(g64, 64 + (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else if (b == DF_BIO_HARBOR || b == DF_BIO_BEACH || b == DF_BIO_LAKE || M->pal == DF_PAL_BEACH)
        gfx_blit(g64, 128 + (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else if (b == DF_BIO_COURTYARD) /* 离线版：合院铺平整草坪，跟主街一样，不用林地那种深色纹 */
        gfx_blit(&img_tiles_ground_grass_64, (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else if (b == DF_BIO_HOTSPRING || b == DF_BIO_FOREST)
        gfx_blit(g64, (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else if (M->pal == DF_PAL_LAWN)
        gfx_blit(&img_tiles_ground_grass_64, (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 0);
    else /* 风洞、回音谷：室内石板 */
        gfx_blit(bs, 48, 48, 16, 16, sx, sy, 0);

    /* 1b. 拼接的路、石、水、地毯 */
    const df_img *at_ = &img_tiles_autotile_sheet;
    if (!M->mine && !M->interior && ch == ':') blob(at_, 0, same_road, x, y, sx, sy);
    else if (!M->mine && !M->interior && ch == '.' && b != DF_BIO_COURTYARD) blob(at_, 16, same_stone, x, y, sx, sy);
    /* 合院的 '.' 是院子里的空地：离线版不铺满石板，留草地，好跟土路、栅栏分开 */
    else if (ch == '~') {
        int ocean = b == DF_BIO_BEACH || b == DF_BIO_HARBOR || !strncmp(M->id, "hk_", 3);
        int row = b == DF_BIO_HOTSPRING ? 48 : ocean ? 64 : 32;
        blob(at_, row, same_water, x, y, sx, sy);
        if (row == 64 && ((x + (int)(f >> 4)) & 3) == 0)
            gfx_rect_a(sx + 3, sy + 6 + (((int)(f >> 4) + x) & 1), 8, 1, DF_RGB(244, 252, 255), 89);
        else if (row != 64 && (x * 3 + y * 5 + (int)(f >> 4)) % 7 == 0)
            gfx_rect_a(sx + 4, sy + 7, 6, 1, DF_RGB(255, 255, 255), 82);
    } else if (M->interior && (ch == 'g' || ch == '=')) blob(at_, 112, same_carpet, x, y, sx, sy);

    /* 1c. 矿车轨道；没有桥和悬崖的图上，'=' 是一段木板路 */
    if (M->mine && (ch == '_' || ch == '=')) gfx_blit(bs, (ch == '=' ? 7 : 6) * 16, 32, 16, 16, sx, sy, 0);
    else if (!M->interior && ch == '=' && !M->nbridges && !M->ncliffs) gfx_blit(bs, 80, 0, 16, 16, sx, sy, 0);

    /* 纪念碑谷：'Y' 是砂岩 */
    if (ST && ST->redrock && ch == 'Y') {
        gfx_blit(&img_tiles_style_redrock, ((x * 7 + y * 3) & 3) * 16, 0, 16, 16, sx, sy, 0);
        return;
    }
    /* 1d. 大约 16% 的空地撒点小东西：三叶草、碎石、落叶、贝壳；换了风格的地面自己有花纹，不撒 */
    if (!M->interior && !(ST && ST->ground) && (ch == ',' || ch == ' ' || ch == 'a')) {
        uint32_t h = ((uint32_t)x * 73856093u) ^ ((uint32_t)y * 19349663u);
        if (h % 100 < 16) {
            int d;
            if (M->mine) d = 1;
            else if (b == DF_BIO_CANYON || b == DF_BIO_RIFT) d = (h & 1) ? 1 : 2;
            else if (b == DF_BIO_BEACH || b == DF_BIO_HARBOR) d = 3;
            else if (b == DF_BIO_FOREST || b == DF_BIO_HOTSPRING) d = h % 3 == 0 ? 2 : 0;
            else d = h & 1;
            gfx_blit(&img_tiles_interior_sheet, 128 + d * 16, 136, 16, 16, sx, sy, 0);
        }
    }
}

/* gfx 没有原点平移，这里自己减镜头 */
static int CX, CY;
#define BL(img, sx, sy, w, h, x, y) gfx_blit(img, sx, sy, w, h, (x) - CX, (y) - CY, 0)

static int in_house(int x, int y)
{
    for (int i = 0; i < M->nhouses; i++) {
        const df_house *h = &M->houses[i];
        if (x >= h->x && x < h->x + h->w && y >= h->y && y < h->y + h->h) return 1;
    }
    return 0;
}
static int has_tree(int x, int y)
{
    for (int i = 0; i < M->ntrees; i++)
        if (M->trees[i].x == x && M->trees[i].y == y) return 1;
    return 0;
}

/* 户外的店面、门、木箱、木桶、路牌这些格子：原版 overworld.js 的 SHEET_IDX 查 tiles_sheet（8 列 16×16）。
   移植时漏了，街上的店面和合院里的木箱都成了看不见的墙。 */
static void sheet_tile(char ch, int x, int y, int wx, int wy)
{
    int i;
    switch (ch) {
    case '<': case '>': case '[': case ']': i = 12; break; /* 红布店面 */
    case 'E':
        if (M->biome == DF_BIO_HOTSPRING || M->biome == DF_BIO_FOREST) { BL(&img_tiles_biome_sheet, 112, 0, 16, 16, wx, wy); return; }
        i = 13; break;                                      /* 木门 */
    case 'w': case 'p': case 'i': i = 9; break;             /* 木板墙 */
    case 'H': case 'q': i = 10; break;                      /* 栅栏 */
    case 'F': i = 15; break;                                /* 仙人掌 */
    case '_': i = 5; break;                                 /* 铁轨 */
    case 'K': case 'b': i = 24; break;                      /* 木箱 */
    case 'S': case 'v': case 'y': i = 25; break;            /* 木桶 */
    case 'P': i = 26; break;                                /* 石头 */
    case 'N': i = 28; break;                                /* 路牌 */
    case 'U': i = 29; break;
    case 'h': case 't': i = 31; break;                      /* 路灯 */
    case 'T': if (has_tree(x, y)) return; i = 31; break;
    default: return;
    }
    BL(&img_tiles_tiles_sheet, (i % 8) * 16, (i / 8) * 16, 16, 16, wx, wy);
}

/* 北墙（室内）和矿洞的岩壁、梯子：墙图往上伸，所以往下多看两行 */
static void walls_cam(int x0, int y0, int x1, int y1)
{
    const df_img *cl = &img_tiles_cliffs_cave_sheet, *in = &img_tiles_interior_sheet;
    for (int y = y0 < 0 ? 0 : y0; y <= y1 + 2 && y < M->h; y++)
        for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < M->w; x++) {
            char ch = at(x, y);
            int wx = x * TS, wy = y * TS;
            if (M->mine) {
                int v = ((x * 13 + y * 7) & 7) == 0 ? 3 : ((x * 5 + y * 11) & 3) == 0 ? 2 : (x & 1);
                if (ch == 'H' || ch == 'E') {
                    BL(cl, (ch == 'H' || y * 2 > M->h) ? 112 : 96, 80, 16, 16, wx, wy);
                } else if (ch == 'W' || ch == 'B' || ch == '>') {
                    char b = at(x, y + 1);
                    if (b != 'W' && b != 'B' && b != '>' && b != 'X') BL(cl, v * 16, 64, 16, 32, wx, wy - 16);
                    else if (b == 'X') BL(cl, (x & 1) * 16, 64, 16, 16, wx, wy);
                } else if (ch != 'X' && at(x, y - 1) == 'X' && at(x, y - 2) == 'X') {
                    BL(cl, v * 16, 64, 16, 32, wx, wy - 32);
                }
            } else if (M->interior) {
                if (is_wall(ch)) {
                    char b = at(x, y + 1);
                    if (b != 'X' && !is_wall(b) && b != 'E') BL(in, M->wall_x + (x & 1) * 16, 0, 16, 48, wx, wy - 32);
                    else if (at(x, y - 1) == 'X' || y == 0) gfx_rect(wx - CX, wy - CY, TS, TS, DF_RGB(0x24, 0x17, 0x10));
                } else if (ch == 'E' || ch == 'H') {
                    BL(in, M->wall_x + (x & 1) * 16, 0, 16, 48, wx, wy - 32);
                    BL(cl, 112, 80, 16, 16, wx, wy);
                } else if (ch == 'D') {
                    BL(in, 96, 32, 32, 16, wx - 8, wy);
                }
            } else if (M->biome == DF_BIO_COURTYARD && is_fence(ch)) {
                /* 离线版自己加的：合院的墙和栅栏原版在户外不画，看着像迷宫；这里画成木栅栏，
                   左右连着就是横栏，单独一格是桩子 */
                int h = is_fence(at(x - 1, y)) || is_fence(at(x + 1, y));
                BL(&img_tiles_props_sheet, h ? 32 : 48, 32, 16, 16, wx, wy);
            } else if (!M->ncliffs && (ch == 'W' || ch == 'B' || ch == 'G' || ch == 'C' || ch == 'I' || ch == 'A')) {
                if (ST && ST->bare_walls) continue; /* 换了风格的图：墙格上是贴图画的远山、岩壁 */
                /* 原版：没有悬崖的户外图，墙格贴一块地砖 */
                BL(&img_tiles_biome_sheet, (M->biome == DF_BIO_CANYON || M->biome == DF_BIO_RIFT) ? 32 : 0, 16, 16, 16, wx, wy);
            } else if (!in_house(x, y)) {
                sheet_tile(ch, x, y, wx, wy);
            }
        }
}

void terr_ground(const df_map *m, int cx, int cy, uint32_t f)
{
    M = m;
    ST = style_of(m);
    CX = cx;
    CY = cy;
    if (m->bg) {
        gfx_blit(m->bg, cx, cy, DF_W, DF_H, 0, 0, 0);
        /* 绿洲池塘的水光（原版只在这一块闪） */
        for (int y = 19; y <= 24; y++)
            for (int x = 9; x <= 16; x++)
                if (at(x, y) == '~' && (x + y + (int)(f >> 4)) % 5 == 0)
                    gfx_rect_a(x * TS - cx + 3, y * TS - cy + 6, 6, 1, DF_RGB(255, 255, 255), 89);
        return;
    }
    int x0 = fdiv(cx, TS) - 1, y0 = fdiv(cy, TS) - 1;
    int x1 = fdiv(cx + DF_W + TS - 1, TS) + 1, y1 = fdiv(cy + DF_H + TS - 1, TS) + 1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int sx = x * TS - cx, sy = y * TS - cy;
            if (x < 0 || y < 0 || x >= m->w || y >= m->h) {
                if (m->mine) gfx_rect(sx, sy, TS, TS, DF_RGB(0x10, 0x0c, 0x14));
                else if (m->interior) gfx_rect(sx, sy, TS, TS, DF_RGB(0x12, 0x0d, 0x0a));
                else border_tile(m->border == DF_BORDER_OCEAN && y < 0 ? DF_BORDER_FOREST : m->border, sx, sy, x, y, f);
            } else {
                ground_tile(x, y, sx, sy, f);
            }
        }

    /* 地标贴图：盖在地面上，悬崖、大门、木桥还画在它上面 */
    if (ST && ST->decal) BL(ST->decal, 0, 0, ST->decal->w, ST->decal->h, ST->dx * TS, ST->dy * TS);
    if (ST && ST->decal2) BL(ST->decal2, 0, 0, ST->decal2->w, ST->decal2->h, ST->dx2 * TS, ST->dy2 * TS);

    /* 第 2 层：悬崖、矿洞大门、木桥 */
    const df_img *cl = &img_tiles_cliffs_cave_sheet;
    for (int i = 0; i < m->ncliffs; i++) {
        const df_cliff *c = &m->cliffs[i];
        int base = c->kind ? 128 : 0;
        for (int dx = 0; dx < c->w; dx++) {
            int x = c->x + dx;
            if (c->stair != 255 && (x == c->stair || x == c->stair + 1)) {
                int st = c->kind ? 176 : 48 + (x - c->stair) * 16;
                BL(cl, st, 0, 16, 48, x * TS, c->y * TS);
            } else {
                int seg = dx == 0 ? 0 : dx == c->w - 1 ? 32 : 16;
                BL(cl, base + seg, 0, 16, 48, x * TS, c->y * TS);
            }
        }
    }
    if (m->gate.x != 255) BL(cl, 80, 0, 48, 48, m->gate.x * TS, m->gate.y * TS);
    for (int i = 0; i < m->nbridges; i++) {
        const df_bridge *b = &m->bridges[i];
        if (b->vert) {
            for (int dy = 0; dy < b->h; dy++) {
                int tip = dy == b->h - 1;
                BL(cl, 160, 72, 32, tip ? 24 : 16, b->x * TS - (b->w < 2 ? 8 : 0), (b->y + dy) * TS);
            }
        } else {
            for (int dx = 0; dx < b->w; dx++) BL(cl, 128 + (dx % 2) * 16, 72, 16, 24, (b->x + dx) * TS, b->y * TS - 4);
        }
    }
    walls_cam(x0, y0, x1, y1);
    /* 挂墙上的：窗、画、通缉令、化石牌 */
    for (int i = 0; i < m->nfurn; i++) {
        const df_furn *u = &m->furn[i];
        if (u->layer == 1) BL(&img_tiles_interior_sheet, u->sx, u->sy, u->sw, u->sh, u->x * TS, u->y * TS - (u->sh - 16));
    }
    /* 地上的点：矿石、化石、石碑、神龛；线索一闪一闪 */
    for (int i = 0; i < m->nspots; i++) {
        const df_spot *s = &m->spots[i];
        int wx = s->x * TS, wy = s->y * TS;
        if (s->kind == SPOT_ORE) BL(&img_tiles_biome_sheet, 48, 32, 16, 16, wx, wy);
        else if (s->kind == SPOT_FOSSIL) BL(&img_tiles_biome_sheet, 64, 32, 16, 16, wx, wy);
        else if (s->kind == SPOT_TABLET || s->kind == SPOT_SHRINE) BL(&img_tiles_biome_sheet, 80, 32, 16, 16, wx, wy);
        else if (s->kind == SPOT_CLUE && (f >> 4) % 2 == 0) gfx_rect_a(wx - cx + 6, wy - cy + 6, 4, 4, DF_RGB(253, 230, 162), 191);
    }
}

/* ---------- 第 3 层：跟人一起排序的 ---------- */

static df_sprite *OUT;
static int NOUT, CAP;
static void put(int sort, const df_img *img, int sx, int sy, int w, int h, int wx, int wy)
{
    if (NOUT >= CAP) return;
    OUT[NOUT++] = (df_sprite){sort, img, (int16_t)sx, (int16_t)sy, (int16_t)w, (int16_t)h, (int16_t)(wx - CX), (int16_t)(wy - CY)};
}

static int sway(uint32_t f, int x, int y)
{
    /* round(sin(f*0.05 + x*0.8 + y*0.5) * 0.7)：只有 -1、0、1，正弦过 ±0.714 才偏一格 */
    int ph = (int)((f * 5 + (uint32_t)(x * 80 + y * 50)) % 628); /* 百分之一弧度，2π≈628 */
    if (ph > 79 && ph < 235) return 1;    /* sin > 0.714：0.795–2.346 */
    if (ph > 393 && ph < 549) return -1;  /* sin < -0.714 */
    return 0;
}

int terr_sprites(const df_map *m, int cx, int cy, uint32_t f, df_sprite *out, int cap)
{
    M = m;
    ST = style_of(m);
    CX = cx;
    CY = cy;
    OUT = out;
    NOUT = 0;
    CAP = cap;
    const df_img *cl = &img_tiles_cliffs_cave_sheet, *in = &img_tiles_interior_sheet, *bs = &img_tiles_biome_sheet;
    for (int i = 0; i < m->ntrees; i++) {
        const df_tree *t = &m->trees[i];
        int xo = t->kind == 1 ? 48 : t->kind == 2 ? 96 : 0;
        put((t->y + 1) * TS, cl, xo, 140, 48, 20, t->x * TS - 16, (t->y + 1) * TS - 20);
    }
    for (int i = 0; i < m->nfurn; i++) {
        const df_furn *u = &m->furn[i];
        int wx = u->x * TS, wy = u->y * TS;
        if (u->layer == 0) {
            int lift = u->sh > 24 ? u->sh - 24 : 0;
            put(wy + (u->sh - 8 > 16 ? u->sh - 8 : 16), in, u->sx, u->sy, u->sw, u->sh, wx, wy - lift);
        } else if (u->layer == 3) put(wy + 2 * TS, cl, u->sx, u->sy, u->sw, u->sh, wx, wy - 4);
        else if (u->layer == 4) put(wy + TS + 6, cl, u->sx, u->sy, u->sw, u->sh, wx, wy - 8);
        else if (u->layer == 5) put(wy + TS, cl, u->sx, u->sy, u->sw, u->sh, wx, wy);
    }
    if (m->bg) return NOUT;
    int x0 = fdiv(cx, TS) - 1, y0 = fdiv(cy, TS) - 1;
    int x1 = fdiv(cx + DF_W + TS - 1, TS) + 1, y1 = fdiv(cy + DF_H + TS - 1, TS) + 1;
    /* 草叶：野草微微摆，矿洞里是一簇亮晶晶的矿晶 */
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < m->h; y++)
        for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < m->w; x++) {
            char ch = at(x, y);
            if ((ch == '"' || ch == 'u') && !m->mine) {
                int v = (x * 7 + y * 13) % 3;
                put((y + 1) * TS - 3, cl, 128 + v * 16, 48, 16, 24, x * TS + sway(f, x, y), (y + 1) * TS - 22);
            } else if (m->mine && (ch == 'u' || ch == '"')) {
                put((y + 1) * TS - 3, cl, 176, 48, 16, 24, x * TS, (y + 1) * TS - 22);
            }
        }
    /* 林边：图外面零星的树或石柱；图里没写 trees 的 'Y' 格画成树；海滩的 ';' 是棕榈 */
    int b = m->biome;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int oob = x < 0 || y < 0 || x >= m->w || y >= m->h;
            if (oob && !m->mine && !m->interior) {
                int border = m->border == DF_BORDER_OCEAN && y < 0 ? DF_BORDER_FOREST : m->border;
                if ((border == DF_BORDER_FOREST || border == DF_BORDER_CANYON) && ((x * 7 + y * 13) & 7) == 0)
                    put((y + 1) * TS, bs, border == DF_BORDER_CANYON ? 32 : 0, 64, 32, 32, x * TS - 8, (y + 1) * TS - 30);
            } else if (!oob && !m->mine && !m->interior) {
                char ch = at(x, y);
                if (ST && ST->redrock && ch == 'Y' && x > 0 && y > 0 && x < m->w - 1 && y < m->h - 1) {
                    /* 纪念碑谷：图里零星的 'Y' 立一根细高的石柱 */
                    put((y + 1) * TS, &img_tiles_style_redrock, ((x + y) & 1) ? 88 : 64, 0, 24, 48, x * TS - 4, (y + 1) * TS - 48);
                } else if (!m->ntrees && ch == 'Y' && (b == DF_BIO_HOTSPRING || b == DF_BIO_FOREST || b == DF_BIO_LAKE || b == DF_BIO_CANYON)) {
                    int bx = b == DF_BIO_CANYON ? 32 : (b == DF_BIO_FOREST && ((x + y) & 1)) ? 64 : 0;
                    put((y + 1) * TS, bs, bx, 64, 32, 32, x * TS - 8, (y + 1) * TS - 28);
                } else if (b == DF_BIO_BEACH && ch == ';') {
                    int inner = y > 0 && x > 0 && x < m->w - 1;
                    if (inner || (y == 0 && (x & 1) == 0) || (y > 0 && (y & 1) == 0))
                        put((y + 1) * TS, bs, 0, 64, 32, 32, x * TS - 8, (y + 1) * TS - 28);
                }
            }
        }
    for (int i = 0; i < m->nspots; i++)
        if (m->spots[i].kind == SPOT_CAMPFIRE)
            put((m->spots[i].y + 1) * TS, bs, 96, 64, 32, 32, m->spots[i].x * TS - 8, m->spots[i].y * TS - 12);
    return NOUT;
}

/* ---------- 第 4、5 层 ---------- */

void terr_front(const df_map *m, int cx, int cy, int px, int py, int minute)
{
    M = m;
    CX = cx;
    CY = cy;
    ST = style_of(m);
    const df_img *cl = &img_tiles_cliffs_cave_sheet;
    /* 纪念碑谷的孤山：立在南边那排砂岩上，比人高得多，总画在最前面；鸭子走到后面时变半透明 */
    if (ST && ST->redrock)
        for (unsigned i = 0; i < sizeof BUTTES / sizeof BUTTES[0]; i++) {
            int bx = BUTTES[i].x * TS + 8 - 40, by = m->h * TS - 96;
            int a = px + 8 > bx + 12 && px + 8 < bx + 68 && py + 16 > by + 4 ? 110 : 255;
            gfx_blit_a(&img_tiles_style_redrock, BUTTES[i].thumb ? 192 : 112, 0, 80, 96, bx - cx, by - cy + 6, 0, a);
        }
    for (int i = 0; i < m->ntrees; i++) {
        const df_tree *t = &m->trees[i];
        int xo = t->kind == 1 ? 48 : t->kind == 2 ? 96 : 0;
        int dx = (px + 8) - (t->x * TS + 8), dy = py - t->y * TS;
        int a = abs(dx) < 22 && dy >= -44 && dy <= 4 ? 107 : 255;
        gfx_blit_a(cl, xo, 96, 48, 44, t->x * TS - 16 - cx, (t->y + 1) * TS - 64 - cy, 0, a);
    }
    int h = minute / 60;
    for (int i = 0; i < m->nfurn; i++) {
        const df_furn *u = &m->furn[i];
        if (u->layer == 5) BL(cl, 64, 64, 32, 16, u->x * TS, u->y * TS - 16);
        else if (u->layer == 2 && h >= 6 && h < 18)
            gfx_blit_a(&img_tiles_interior_sheet, u->sx, u->sy, u->sw, u->sh, u->x * TS - cx, u->y * TS - cy, 0, 166);
    }
}

void terr_light(const df_map *m, int cx, int cy, uint32_t f, int minute)
{
    M = m;
    ST = style_of(m);
    /* 温泉的白汽：几团从泉面冒起来，往上飘、慢慢散 */
    if (ST && ST->steam && ST->decal) {
        int w = ST->decal->w, h = ST->decal->h;
        for (int i = 0; i < 7; i++) {
            int life = 2600, t = (int)((f * 17 + (uint32_t)i * 977) % (uint32_t)life);
            int bx = ST->dx * TS + w * (2 + i * 2) / 18 + (i * 37 % 11), by = ST->dy * TS + h * (3 + i % 3) / 8;
            int x = bx + (int)((t / 180) % 3) - 1 - cx, y = by - t * 34 / life - cy;
            int a = t < 400 ? t * 70 / 400 : (life - t) * 70 / (life - 400);
            gfx_glow(x, y, 9 + t * 8 / life, DF_RGB(250, 250, 250), a);
        }
    }
    /* 天色：原版 season.drawTint，室外重、室内轻 */
    int out = outdoor_light();
    if (minute >= 21 * 60) gfx_rect_a(0, 0, DF_W, DF_H, DF_RGB(12, 18, 52), out ? 117 : 46);
    else if (minute >= 19 * 60 + 30) gfx_rect_a(0, 0, DF_W, DF_H, DF_RGB(20, 26, 72), out ? 87 : 31);
    else if (minute >= 17 * 60 + 30) gfx_rect_a(0, 0, DF_W, DF_H, DF_RGB(245, 126, 42), out ? 46 : 15);
    else if (minute < 7 * 60 + 30 && out) gfx_rect_a(0, 0, DF_W, DF_H, DF_RGB(255, 224, 160), 20);
    if (m->mine) gfx_rect_a(0, 0, DF_W, DF_H, DF_RGB(14, 10, 22), 61);

    for (int i = 0; i < m->nlights; i++) {
        const df_light *l = &m->lights[i];
        int lx = l->x * TS + 8 - cx, ly = l->y * TS + 8 - cy, r = l->r;
        if (l->kind == 1 || l->kind == 2) { /* 火把、壁炉的光一跳一跳 */
            int ph = (int)((f * 16 / 100 + l->x * 3 + l->y * 5) % 8);
            r = r * (100 + (ph < 4 ? ph : 8 - ph) * 3 - 6) / 100;
        }
        if (l->kind == 1)
            gfx_blit(&img_tiles_cliffs_cave_sheet, 96 + (int)((f >> 3) & 1) * 16, 64, 16, 16, l->x * TS - cx, l->y * TS - cy - 4, 0);
        if (l->kind == 3) gfx_glow(lx, ly, r, DF_RGB(255, 198, 72), 71);
        else gfx_glow(lx, ly, r, DF_RGB(255, 206, 110), 87);
    }
    if (minute >= 19 * 60)
        for (int i = 0; i < m->nspots; i++)
            if (m->spots[i].kind == SPOT_CAMPFIRE) {
                int ph = (int)((f * 18 / 100 + m->spots[i].x) % 8);
                int r = 38 * (100 + (ph < 4 ? ph : 8 - ph) * 3 - 6) / 100;
                gfx_glow(m->spots[i].x * TS - cx + 8, m->spots[i].y * TS - cy + 4, r, DF_RGB(255, 194, 92), 92);
            }
}
