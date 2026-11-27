/* 地图界面，见 df_mapview.h。
 * 地图直接照每张图的 rows（每格一个字）现画：路、水、草丛、林边、墙各给一个颜色，房子按房子图屋顶的颜色涂一块。
 * 不另开缓冲（板子内存紧），每帧画。 */
#include "df_mapview.h"
#include "df_gfx.h"
#include "df_text.h"
#include "df_terrain.h"
#include "assets.h"
#include <stdlib.h>
#include <string.h>

#define TOP 18   /* 上面一条：两个页签和「关闭」 */
#define BOT 18   /* 下面一条：名字和目标 */

static struct {
    int open;
    int page;              /* 0 这一带 1 全图 */
    const df_map *show;    /* 「这一带」画的是哪张图 */
    mv_info in;
    uint8_t was_down;
    int16_t dx, dy, cx, cy; /* 按下的地方、手指现在在哪 */
    uint32_t anim;
    const char *picked;    /* 全图上点到的那块的名字，底下写出来 */
} V;

static const df_map *find(const char *id)
{
    for (int i = 0; i < V.in.nmaps; i++)
        if (!strcmp(V.in.maps[i]->id, id)) return V.in.maps[i];
    return NULL;
}

/* 地名短一点：「落日镇 · 车站前街与绿洲牧场」只写「落日镇」 */
static void short_name(const df_map *m, char *out, int cap)
{
    const char *d = strstr(m->name, " · ");
    int n = d ? (int)(d - m->name) : (int)strlen(m->name);
    if (n > cap - 1) n = cap - 1;
    memcpy(out, m->name, (size_t)n);
    out[n] = 0;
}

/* 出口写去哪儿：同一个地名开头的（落日镇的两张图）写后半截 */
static void exit_label(const df_map *from, const df_map *to, char *out, int cap)
{
    const char *d1 = strstr(to->name, " · "), *d0 = strstr(from->name, " · ");
    int a1 = d1 ? (int)(d1 - to->name) : (int)strlen(to->name);
    int a0 = d0 ? (int)(d0 - from->name) : (int)strlen(from->name);
    const char *s = to->name;
    int n = a1;
    int same = d1 && a0 == a1 && !strncmp(from->name, to->name, (size_t)a1);
    /* 这张图有两个出口通往同一个地名开头的不同地方（酒窖上去，一个车站前街、一个合院）：也写后半截才分得清 */
    for (int k = 0; !same && d1 && k < from->nportals; k++) {
        const char *o = from->portals[k].to;
        if (!strcmp(o, to->id)) continue;
        const df_map *om = find(o);
        if (om && !strncmp(om->name, to->name, (size_t)a1) && om->name[a1] == ' ') same = 1;
    }
    if (same) { s = d1 + 4; n = (int)strlen(s); }
    if (n > cap - 1) n = cap - 1;
    memcpy(out, s, (size_t)n);
    out[n] = 0;
}

/* ---------- 每格什么颜色 ---------- */

static uint16_t base_col(const df_map *m)
{
    switch (m->biome) {
    case DF_BIO_TOWN: return DF_RGB(214, 186, 128);
    case DF_BIO_COURTYARD: case DF_BIO_HOTSPRING: case DF_BIO_FOREST: case DF_BIO_LAKE: return DF_RGB(112, 168, 84);
    case DF_BIO_CELLAR: case DF_BIO_HALL: return DF_RGB(150, 102, 62);
    case DF_BIO_MINE: return DF_RGB(104, 78, 58);
    case DF_BIO_CANYON: case DF_BIO_GYM_REDROCK: return DF_RGB(204, 138, 88);
    case DF_BIO_HARBOR: case DF_BIO_BEACH: return DF_RGB(232, 212, 156);
    case DF_BIO_GYM_THUNDER: return DF_RGB(112, 104, 128);
    case DF_BIO_GYM_WIND: return DF_RGB(150, 160, 170);
    case DF_BIO_RIFT: return DF_RGB(96, 104, 92);
    case DF_BIO_LAVA: return DF_RGB(120, 66, 48);
    case DF_BIO_CRATER: return DF_RGB(150, 140, 126);
    default: return DF_RGB(120, 110, 140);
    }
}

static uint16_t darker(uint16_t c, int a) { return (uint16_t)(((((c >> 11) * a) >> 8) << 11) | (((((c >> 5) & 63) * a) >> 8) << 5) | (((c & 31) * a) >> 8)); }

static uint16_t tile_col(const df_map *m, int x, int y)
{
    char c = m->rows[y * (m->w + 1) + x];
    int solid = m->solid[y * m->w + x];
    int inside = m->interior || m->mine;
    /* 照景点换了画风的图：整块贴的景（泉、崖、坑）照画面取色；门、出口、铁轨照旧，好认 */
    uint16_t sc;
    int st = terr_style_col(m, x, y, &sc);
    if (st == 2 && c != 'E' && c != '#' && c != '_') return sc;
    switch (c) {
    case '~': return DF_RGB(84, 150, 206);
    case ':': case '=': return inside ? DF_RGB(176, 130, 84) : DF_RGB(236, 214, 164);
    case '"': case 'm': case 'u': case '1': return DF_RGB(62, 128, 58); /* 草丛：有野生恐龙 */
    case 'Y':
        if (m->border == DF_BORDER_CANYON) return DF_RGB(150, 84, 56);
        if (m->border == DF_BORDER_OCEAN) return DF_RGB(70, 126, 184);
        if (m->border == DF_BORDER_INTERIOR || m->border == DF_BORDER_RIFT) return DF_RGB(40, 30, 26);
        return DF_RGB(46, 96, 52);
    case 'X': return inside ? DF_RGB(40, 30, 26) : DF_RGB(128, 112, 100);
    case '#': case 'E': return DF_RGB(120, 76, 46);
    case 'H': case 'q': case 'W': case 'w': case 'T': return DF_RGB(108, 70, 40);
    case '_': return DF_RGB(110, 104, 100);
    case '.': return m->biome == DF_BIO_COURTYARD ? DF_RGB(112, 168, 84) : DF_RGB(190, 180, 160);
    }
    uint16_t b = st == 1 ? sc : base_col(m);
    if (m->bg) { /* 有烘好的整张地面（落日镇）：取格子中间那点的颜色 */
        int sx = x * DF_TS + 8, sy = y * DF_TS + 8;
        if (sx < m->bg->w && sy < m->bg->h) b = m->bg->pal[m->bg->px[sy * m->bg->w + sx]];
    }
    return solid ? darker(b, 190) : b;
}

/* 房子屋顶的颜色：房子图上面四分之一处、中间那列，第一个不透明的点 */
static uint16_t roof_col(const df_img *im)
{
    for (int y = im->h / 6; y < im->h; y++) {
        int i = im->px[y * im->w + im->w / 2];
        if (!im->alpha || im->alpha[i] > 128) return im->pal[i];
    }
    return DF_RGB(140, 80, 50);
}

/* ---------- 小图标 ---------- */

/* 这一帧已经写了哪些名字，后写的躲开先写的 */
static struct { int16_t x, y, w; } LB[24];
static int NLB;

static void label(int cx, int y, const char *s, uint16_t fg)
{
    int w = text_width(s, -1);
    int x = cx - w / 2;
    if (x < 2) x = 2;
    if (x + w > DF_W - 2) x = DF_W - 2 - w;
    for (int tries = 0; tries < 6; tries++) { /* 跟已经写的叠上了：上下挪一行 */
        int hit = 0;
        for (int i = 0; i < NLB; i++)
            if (x - 2 < LB[i].x + LB[i].w + 2 && LB[i].x - 2 < x + w + 2 && y < LB[i].y + TEXT_H + 1 && LB[i].y < y + TEXT_H + 1) hit = 1;
        if (!hit) break;
        y += (tries & 1) ? -(TEXT_H + 2) * (tries + 1) : (TEXT_H + 2) * (tries + 1);
        if (y < TOP + 1) y = TOP + 1;
        if (y > DF_H - BOT - TEXT_H - 1) y = DF_H - BOT - TEXT_H - 1;
    }
    if (NLB < 24) LB[NLB].x = (int16_t)x, LB[NLB].y = (int16_t)y, LB[NLB++].w = (int16_t)w;
    gfx_rect_a(x - 2, y, w + 4, TEXT_H + 1, DF_RGB(40, 24, 12), 190);
    text_draw_shadow(x, y + 1, s, -1, fg, DF_RGB(40, 22, 10), -1);
}

/* 你在哪：小鸭子，脚下一圈一闪一闪 */
static void you(int x, int y)
{
    int on = (V.anim / 300) & 1;
    if (on) gfx_glow(x, y + 2, 9, DF_RGB(255, 255, 255), 200);
    gfx_blit_scaled(&img_ducks_ducks_sheet, 0, 8, 16, 24, x - 6, y - 14, 12, 18);
}

/* 目标：橙色小旗 */
static void flag(int x, int y)
{
    int bob = (V.anim / 200) & 1;
    uint16_t o = DF_RGB(255, 140, 50), w = DF_RGB(255, 250, 235);
    gfx_rect(x - 1, y - 13 - bob, 3, 14 + bob, w);
    gfx_rect(x, y - 12 - bob, 1, 12 + bob, DF_RGB(80, 50, 30));
    for (int r = 0; r < 4; r++) gfx_rect(x + 1, y - 12 - bob + r, 8 - r * 2, 1, o), gfx_rect(x + 1, y - 5 - bob - r, 8 - r * 2, 1, o);
}

/* ---------- 这一带 ---------- */

static void draw_area(void)
{
    const df_map *m = V.show;
    int aw = DF_W - 8, ah = DF_H - TOP - BOT - 4;
    int s = aw / m->w < ah / m->h ? aw / m->w : ah / m->h;
    if (s > 6) s = 6;
    if (s < 1) s = 1;
    int ox = (DF_W - m->w * s) / 2, oy = TOP + 2 + (ah - m->h * s) / 2;
    gfx_rect(ox - 2, oy - 2, m->w * s + 4, m->h * s + 4, DF_RGB(92, 58, 34));
    for (int y = 0; y < m->h; y++)
        for (int x = 0; x < m->w; x++) gfx_rect(ox + x * s, oy + y * s, s, s, tile_col(m, x, y));
    /* 树：深绿圆点 */
    for (int i = 0; i < m->ntrees; i++) {
        int tx = ox + m->trees[i].x * s + s / 2, ty = oy + m->trees[i].y * s;
        gfx_glow(tx, ty, s + 2, DF_RGB(34, 84, 40), 230);
    }
    /* 房子：按屋顶颜色涂一块，描个深边 */
    for (int i = 0; i < m->nhouses; i++) {
        const df_house *h = &m->houses[i];
        uint16_t c = roof_col(h->img);
        int hx = ox + h->x * s, hy = oy + h->y * s, hw = h->w * s, hh = h->h * s;
        gfx_rect(hx, hy, hw, hh, darker(c, 150));
        gfx_rect(hx + 1, hy + 1, hw - 2, hh - 2, c);
        gfx_rect(hx + 1, hy + hh * 2 / 3, hw - 2, hh - hh * 2 / 3 - 1, darker(c, 200));
    }
    /* 出入口：门口一个亮黄方块；每个去处写一次名字 */
    int pulse = (int)(V.anim / 25 % 128);
    pulse = pulse < 64 ? pulse : 127 - pulse;
    const char *done[16];
    int ndone = 0;
    for (int i = 0; i < m->nportals; i++) {
        const df_portal *p = &m->portals[i];
        int x = ox + p->x * s, y = oy + p->y * s;
        gfx_rect(x - 1, y - 1, s + 2, s + 2, DF_RGB(90, 50, 20));
        gfx_rect_a(x, y, s, s, DF_RGB(255, 226, 110), 180 + pulse);
    }
    for (int i = 0; i < m->nportals; i++) {
        const df_portal *p = &m->portals[i];
        int seen = 0;
        for (int k = 0; k < ndone; k++) if (!strcmp(done[k], p->to)) seen = 1;
        if (seen || ndone >= 16) continue;
        done[ndone++] = p->to;
        const df_map *to = find(p->to);
        if (!to) continue;
        char nm[48];
        exit_label(m, to, nm, sizeof nm);
        int x = ox + p->x * s + s / 2, y = oy + p->y * s;
        int ly = p->y == 0 ? y + s + 1 : p->y >= m->h - 2 ? y - TEXT_H - 2 : y + s + 1;
        if (p->x == 0 || p->x == m->w - 1) ly = y - TEXT_H / 2;
        int lx = p->x == 0 ? x + text_width(nm, -1) / 2 + 4 : p->x == m->w - 1 ? x - text_width(nm, -1) / 2 - 4 : x;
        if (ly < TOP + 1) ly = TOP + 1;
        if (ly > DF_H - BOT - TEXT_H - 1) ly = DF_H - BOT - TEXT_H - 1;
        label(lx, ly, nm, DF_RGB(255, 236, 150));
    }
    /* 目标 */
    if (m == V.in.cur && V.in.gx >= 0) flag(ox + V.in.gx * s + s / 2, oy + V.in.gy * s + s);
    else if (V.in.goal_map && !strcmp(m->id, V.in.goal_map) && V.in.gmx >= 0) flag(ox + V.in.gmx * s + s / 2, oy + V.in.gmy * s + s);
    if (m == V.in.cur) you(ox + V.in.px * s + s / 2, oy + V.in.py * s + s / 2);
}

/* ---------- 全图 ----------
 * 野外按方位摆，一格一个像素；室内、擂台、帐篷画成门口旁边的小方块。坐车去的白盐湾、千层峡摆在右边，虚线连到车站。 */

/* 野外摆在全图哪（左上角），名字写在哪（中心 x、上沿 y）：名字放在地块旁边的空地上，不压着地块 */
typedef struct { const char *id; int16_t x, y, lx, ly; } wnode;
static const wnode AREAS[] = {
    {"route1", 44, 57, 60, 86},     {"backhill", 47, 22, 110, 28},  {"westwood", 2, 58, 20, 88},
    {"reedlake", 47, 101, 116, 108}, {"wild1", 92, 60, 112, 84},    {"route2", 130, 74, 162, 87},
    {"hk_street", 170, 30, 200, 44}, {"hk_beach", 200, 28, -1, -1}, {"sz_street", 180, 100, 196, 117},
};
#define NAREAS ((int)(sizeof AREAS / sizeof AREAS[0]))

static int far_of(const char *id)
{
    if (!strncmp(id, "hk_", 3)) return 1;
    if (!strncmp(id, "sz_", 3)) return 2;
    return 0;
}
static int locked(const char *id) { int f = far_of(id); return f && !(V.in.far & f); }

static int area_at(const char *id)
{
    for (int i = 0; i < NAREAS; i++) if (!strcmp(AREAS[i].id, id)) return i;
    return -1;
}

/* 一张图在全图上的位置（左上角）和大小；室内的画成 7×7 的方块，挨着通往它的门 */
static int place_of(const df_map *m, int *x, int *y, int *w, int *h, int depth)
{
    int a = area_at(m->id);
    if (a >= 0) { *x = AREAS[a].x; *y = AREAS[a].y; *w = m->w; *h = m->h; return 1; }
    if (depth > 3) return 0;
    for (int i = 0; i < V.in.nmaps; i++) {
        const df_map *p = V.in.maps[i];
        if (p == m) continue;
        for (int k = 0; k < p->nportals; k++) {
            if (strcmp(p->portals[k].to, m->id)) continue;
            int px, py, pw, ph;
            if (area_at(p->id) >= 0) {
                place_of(p, &px, &py, &pw, &ph, depth + 1);
                *x = px + p->portals[k].x - 3;
                *y = py + p->portals[k].y - 3;
                if (p->portals[k].y == p->h - 1) *y += 6;
                else if (p->portals[k].y <= 1) *y -= 5;
                *w = *h = 7;
                return 1;
            }
            if (place_of(p, &px, &py, &pw, &ph, depth + 1) && pw == 7) {
                *x = px + 8; *y = py; *w = *h = 7; /* 门里头的门：挨着摆 */
                return 1;
            }
        }
    }
    return 0;
}

static void dashed(int x0, int y0, int x1, int y1, uint16_t c)
{
    int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    for (int i = 0; i <= n; i++) {
        if ((i / 3) & 1) continue;
        gfx_rect(x0 + (x1 - x0) * i / (n ? n : 1), y0 + (y1 - y0) * i / (n ? n : 1), 1, 1, c);
    }
}

static void draw_world(void)
{
    /* 铁路：车站（落日镇 (4,1)）往左出镇，一条往上绕去白盐湾，一条往下绕去千层峡 */
    int sx = AREAS[0].x + 4, sy = AREAS[0].y + 1;
    uint16_t rail = DF_RGB(92, 58, 34), railx = DF_RGB(170, 150, 120);
    uint16_t r1 = V.in.far & 1 ? rail : railx, r2 = V.in.far & 2 ? rail : railx;
    dashed(sx, sy, 41, sy, rail);
    dashed(41, sy, 41, 20, r1);
    dashed(41, 20, AREAS[6].x + 15, 20, r1);
    dashed(AREAS[6].x + 15, 20, AREAS[6].x + 15, AREAS[6].y, r1);
    dashed(41, sy, 41, 136, r2);
    dashed(41, 136, AREAS[8].x + 16, 136, r2);
    dashed(AREAS[8].x + 16, 136, AREAS[8].x + 16, AREAS[8].y + 11, r2);
    /* 野外 */
    for (int i = 0; i < NAREAS; i++) {
        const df_map *m = find(AREAS[i].id);
        if (!m) continue;
        int x0 = AREAS[i].x, y0 = AREAS[i].y;
        gfx_rect(x0 - 1, y0 - 1, m->w + 2, m->h + 2, DF_RGB(92, 58, 34));
        if (locked(m->id)) { gfx_rect(x0, y0, m->w, m->h, DF_RGB(176, 160, 132)); continue; }
        for (int y = 0; y < m->h; y++)
            for (int x = 0; x < m->w; x++) gfx_rect(x0 + x, y0 + y, 1, 1, tile_col(m, x, y));
        for (int k = 0; k < m->nhouses; k++) {
            const df_house *h = &m->houses[k];
            gfx_rect(x0 + h->x, y0 + h->y, h->w, h->h, roof_col(h->img));
        }
    }
    /* 室内、擂台：小方块 */
    for (int i = 0; i < V.in.nmaps; i++) {
        const df_map *m = V.in.maps[i];
        int x, y, w, h;
        if (area_at(m->id) >= 0 || !place_of(m, &x, &y, &w, &h, 0)) continue;
        int gym = strstr(m->name, "擂台") != NULL;
        uint16_t c = locked(m->id) ? DF_RGB(176, 160, 132) : gym ? DF_RGB(206, 70, 54) : m->mine ? DF_RGB(70, 52, 40) : DF_RGB(150, 96, 58);
        gfx_rect(x, y, w, h, DF_RGB(60, 36, 20));
        gfx_rect(x + 1, y + 1, w - 2, h - 2, c);
        if (gym && !locked(m->id)) gfx_rect(x + 3, y + 2, 1, 3, DF_RGB(255, 236, 150));
    }
    /* 名字：野外每块写一个 */
    for (int i = 0; i < NAREAS; i++) {
        const df_map *m = find(AREAS[i].id);
        if (!m) continue;
        char nm[40];
        if (locked(m->id)) strcpy(nm, "？？？");
        else short_name(m, nm, sizeof nm);
        if (AREAS[i].lx < 0) continue; /* 白垩浅海滩跟白盐湾挨着，写一个就够 */
        label(AREAS[i].lx, AREAS[i].ly, nm, DF_RGB(255, 244, 222));
    }
    /* 目标、你 */
    int x, y, w, h;
    const df_map *g = V.in.goal_map ? find(V.in.goal_map) : NULL;
    if (g && place_of(g, &x, &y, &w, &h, 0)) {
        int fx = x + w / 2, fy = y + h / 2;
        if (w > 7 && V.in.gmx >= 0) fx = x + V.in.gmx, fy = y + V.in.gmy;
        flag(fx, fy);
    }
    if (place_of(V.in.cur, &x, &y, &w, &h, 0)) {
        if (w > 7) you(x + V.in.px, y + V.in.py);
        else you(x + w / 2, y + h / 2);
    }
}

/* 全图上点到了哪张图：先找小方块（压在野外上面），再找野外 */
static const df_map *world_hit(int px, int py)
{
    for (int i = 0; i < V.in.nmaps; i++) {
        const df_map *m = V.in.maps[i];
        int x, y, w, h;
        if (area_at(m->id) >= 0 || !place_of(m, &x, &y, &w, &h, 0)) continue;
        if (px >= x - 2 && px < x + w + 2 && py >= y - 2 && py < y + h + 2) return m;
    }
    for (int i = 0; i < NAREAS; i++) {
        const df_map *m = find(AREAS[i].id);
        if (m && px >= AREAS[i].x && px < AREAS[i].x + m->w && py >= AREAS[i].y && py < AREAS[i].y + m->h) return m;
    }
    return NULL;
}

/* ---------- 外框、按钮 ---------- */

static void tab(int x, const char *s, int on)
{
    int w = text_width(s, -1) + 12;
    gfx_rect(x, 2, w, TOP - 2, on ? DF_RGB(255, 244, 222) : DF_RGB(150, 102, 62));
    gfx_rect(x, 2, w, 1, DF_RGB(60, 36, 20));
    gfx_rect(x, 2, 1, TOP - 2, DF_RGB(60, 36, 20));
    gfx_rect(x + w - 1, 2, 1, TOP - 2, DF_RGB(60, 36, 20));
    text_draw(x + 6, 3, s, -1, on ? DF_RGB(110, 60, 30) : DF_RGB(255, 236, 200), -1);
}

#define TAB0_X 4
#define TAB1_X 60
#define CLOSE_X (DF_W - 46)

void mv_draw(uint32_t anim_ms)
{
    V.anim = anim_ms;
    NLB = 0;
    gfx_rect(0, 0, DF_W, DF_H, DF_RGB(222, 198, 150));
    gfx_rect(0, TOP, DF_W, 1, DF_RGB(60, 36, 20));
    tab(TAB0_X, "这一带", V.page == 0);
    tab(TAB1_X, "全图", V.page == 1);
    gfx_rect(CLOSE_X, 2, 42, TOP - 3, DF_RGB(92, 58, 34));
    text_draw(CLOSE_X + 7, 2, "关闭", -1, DF_RGB(255, 244, 222), -1);
    if (V.page == 0) draw_area();
    else draw_world();
    /* 底下一条：这块地叫什么，目标是什么 */
    gfx_rect(0, DF_H - BOT, DF_W, BOT, DF_RGB(92, 58, 34));
    const char *nm = V.page == 0 ? V.show->name : V.picked ? V.picked : "点一块地方，看看那一带";
    if (V.page == 0 && locked(V.show->id)) nm = "？？？";
    text_draw_shadow(4, DF_H - BOT + 2, nm, -1, DF_RGB(255, 244, 222), DF_RGB(40, 22, 10), -1);
}

void mv_button_draw(int x, int y)
{
    uint16_t wood = DF_RGB(92, 58, 34), paper = DF_RGB(255, 244, 222);
    gfx_rect(x + 1, y, MV_BTN_W - 2, MV_BTN_H, wood);
    gfx_rect(x, y + 1, MV_BTN_W, MV_BTN_H - 2, wood);
    gfx_rect(x + 2, y + 2, MV_BTN_W - 4, MV_BTN_H - 4, DF_RGB(150, 102, 62));
    text_draw_shadow(x + 4, y + 1, "地图", -1, paper, DF_RGB(40, 22, 10), -1);
}

void mv_open(const mv_info *in)
{
    V.in = *in;
    V.open = 1;
    V.page = 0;
    V.show = in->cur;
    V.picked = NULL;
    V.was_down = 0; /* 地图是松手那一下打开的，这时手指已经离开了 */
}

int mv_active(void) { return V.open; }

static void tap(int x, int y)
{
    if (y < TOP) {
        if (x >= CLOSE_X) { V.open = 0; return; }
        if (x >= TAB0_X && x < TAB1_X) { V.page = 0; V.show = V.in.cur; return; }
        if (x >= TAB1_X && x < TAB1_X + 44) { V.page = 1; V.picked = NULL; return; }
        return;
    }
    if (V.page == 1) {
        const df_map *m = world_hit(x, y);
        if (!m) { V.picked = NULL; return; }
        if (locked(m->id)) { V.picked = "还没去过，坐车才能到"; return; }
        V.show = m; /* 点哪块看哪一带 */
        V.page = 0;
    }
}

void mv_update(uint32_t dt, const df_touch *t)
{
    (void)dt;
    int down = t && t->down;
    if (down && !V.was_down) { V.dx = V.cx = t->x; V.dy = V.cy = t->y; }
    else if (down) { V.cx = t->x; V.cy = t->y; }
    else if (V.was_down && abs(V.cx - V.dx) + abs(V.cy - V.dy) < 12) tap(V.dx, V.dy);
    V.was_down = (uint8_t)down;
}
