/* 开场的几个立体沙盘，见 df_diorama.h。
 *
 * 地面：会转的 Mode 7。每一行先算这一行离镜头多远 d = H·F / (行 - 地平线)，再沿镜头的「右」方向一格格走，
 *   问这个沙盘的地是什么颜色（32blit-sdk graphics/mode7.cpp、Butano examples/mode_7 的同一套算法）。
 * 立着的东西：叠片（sprite stacking）。东西按高度切成一层层，画的时候每层往上抬一点叠起来，转镜头就是转每一层。
 *   - 取色用「逆向」：屏幕上每个点倒推回这一层里的 (u,v)，再问这一格是什么颜色
 *     （照 sprite-stacking-oto 的 src/stack/softwareRef.ts：先平移，再按俯角压扁，再旋转）。
 *   - 从最高一层往下画，画过的点记在 cov 里直接跳过，每个点只算一次
 *     （sprite-stack-engine 的 README 量过：叠片的开销几乎全在重复画同一个点）。
 *     东西之间也一样：从近往远画，近的挡住的点远的就不算了。
 *   - 按屏幕上每抬 1 像素画一遍，而不是一层画一遍，放大以后层和层之间不露缝。
 *   - 层不存成图：房子的墙和屋顶直接取镇上那张房子图（正面贴墙、屋顶那几行贴到坡上），树和桩子按形状现算，不占内存。
 * 恐龙、鸭子是立着的牌子，跟着离镜头远近缩放（32blit 的 world_to_scale）。 */
#include "df_diorama.h"
#include "df_core.h"
#include "df_gfx.h"
#include "df_map.h"
#include "df_dinos.h"
#include "assets.h"
#include <math.h>
#include <string.h>


#define F 160.0f /* 焦距：离镜头 F 远的东西 1 格 = 1 像素 */

static float cam_x, cam_y, H = 52, fx, fy, rx, ry; /* 镜头位置、高度、朝前、朝右 */

void dio_camera(float tx, float ty, float deg, float dist, float h)
{
    float a = deg * 3.14159265f / 180.0f;
    fx = sinf(a);
    fy = -cosf(a);
    rx = cosf(a);
    ry = sinf(a);
    cam_x = tx - fx * dist;
    cam_y = ty - fy * dist;
    H = h;
}

static uint16_t img_at(const df_img *im, int x, int y, int *ok)
{
    if (x < 0 || y < 0 || x >= im->w || y >= im->h) { *ok = 0; return 0; }
    uint8_t i = im->px[y * im->w + x];
    *ok = im->alpha[i] > 100;
    return im->pal[i];
}

static uint16_t mix(uint16_t a, uint16_t b, int t) /* t 0..256 */
{
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + ((br - ar) * t >> 8)) << 11) | ((ag + ((bg - ag) * t >> 8)) << 5) | (ab + ((bb - ab) * t >> 8)));
}

static uint32_t hash2(int x, int y)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static const uint16_t HAZE = DF_RGB(246, 196, 150);
static int fog_of(float d, int most)
{
    float a = H * 3, b = H * 13.5f;
    return d < a ? 0 : d > b ? most : (int)((d - a) * most / (b - a));
}

/* ---------- 地 ---------- */

/* 车站：车站在北边（y < -4），门口是站台木板 y ∈ [-4,6)，再往南是沿 x 铺的铁轨 [6,20)，其余是沙地 */
static uint16_t g_station(int wx, int wy)
{
    int ok;
    if (wy >= 6 && wy < 20) return img_at(&img_tiles_tiles_sheet, 80 + (wx & 15), (wy - 6) * 16 / 14, &ok);
    if (wy >= -4 && wy < 6 && wx >= -60 && wx < 60) return img_at(&img_tiles_tiles_sheet, 64 + (wx & 15), (wy + 4) * 16 / 10, &ok);
    return img_at(&img_tiles_ground_sand_64, wx & 63, wy & 63, &ok);
}

/* 小镇：就是镇上那张烘好的地面，外面接沙地 */
static uint16_t g_town(int wx, int wy)
{
    int ok;
    const df_img *bg = &img_tiles_sunset_town_bg;
    if (wx >= 0 && wy >= 0 && wx < bg->w && wy < bg->h) return bg->pal[bg->px[wy * bg->w + wx]];
    return img_at(&img_tiles_ground_sand_64, wx & 63, wy & 63, &ok);
}

/* 草和沙一块一块：按 32 格一块定草沙，边上抖一抖不那么方 */
static int grassy(int wx, int wy, int salt)
{
    int j = (int)(hash2(wx >> 2, wy >> 2) & 15) - 8;
    return (hash2(((wx + j) >> 5) + salt, (wy - j) >> 5) & 3) != 0;
}

/* 后山温泉：草地，中间一汪椭圆的热水，水边一圈湿沙 */
static uint16_t g_spring(int wx, int wy)
{
    int ok;
    int e = wx * wx * 100 / (72 * 72) + wy * wy * 100 / (46 * 46);
    if (e < 100) {
        uint32_t h = hash2((wx + (wy & 1) * 3) >> 2, wy >> 1);
        if (e > 86) return DF_RGB(120, 190, 210);
        return (h & 15) == 0 ? DF_RGB(200, 236, 240) : (h & 7) == 1 ? DF_RGB(110, 186, 214) : DF_RGB(84, 160, 200);
    }
    if (e < 120) return img_at(&img_tiles_ground_sand_64, wx & 63, wy & 63, &ok);
    return img_at(&img_tiles_ground_grass_64, wx & 63, wy & 63, &ok);
}

/* 野外草原：草沙相间，一条沿 x 的铁轨 y ∈ [60,74) */
static uint16_t g_grass(int wx, int wy)
{
    int ok;
    if (wy >= 60 && wy < 74) return img_at(&img_tiles_tiles_sheet, 80 + (wx & 15), (wy - 60) * 16 / 14, &ok);
    if (grassy(wx, wy, 7)) return img_at(&img_tiles_ground_grass_64, wx & 63, wy & 63, &ok);
    return img_at(&img_tiles_ground_sand_64, wx & 63, wy & 63, &ok);
}

/* ---------- 立着的东西 ---------- */

enum { K_STATION, K_LOCO, K_CACTUS, K_BARREL, K_HOUSE, K_PINE, K_OAK, K_CYCAD, K_PALM, K_ROCK, K_STAKE, K_BONE, K_ROPE, K_LAMP };
/* w,d,h 是叠片格数；k2 是一格占世界几个单位 ×2（2 = 一格一单位） */
typedef struct { uint8_t kind, p, k2; int16_t x, y; uint8_t w, d, h; } dobj;
/* 牌子：sp 是恐龙种类，255 是鸭子；speed 每秒沿 x 走多远；alt 飞多高；size 多高（世界单位） */
typedef struct { uint8_t sp; int16_t x, y, speed, alt, size; } dbb;

/* 房子的图：屋顶从第 rt 行到 wt 行，墙从 wt 到 wb 行；fg 是山墙朝前（屋脊南北走） */
typedef struct { const df_img *im; uint8_t rt, wt, wb, fg; } htex;
static const htex HT[] = {
    {&img_buildings_station, 6, 42, 88, 1},     {&img_buildings_store_front, 12, 42, 84, 0},
    {&img_buildings_tavern, 2, 44, 108, 1},     {&img_buildings_sheriff, 12, 46, 90, 0},
    {&img_buildings_stable, 0, 44, 80, 0},      {&img_buildings_post_front, 2, 42, 84, 0},
    {&img_buildings_ranch_house, 14, 46, 90, 0}, {&img_buildings_barn, 4, 44, 80, 1},
    {&img_buildings_deng_hut, 2, 32, 70, 0},
};
#define NHT ((int)(sizeof HT / sizeof HT[0]))

static int in_circle(int a, int b, int r2) { return a * a + b * b <= r2; }

/* 一层里每个点都一样的那些数：按 (房子, 层) 记一份，同一层不用重算 */
static struct { const dobj *o; int z, roof, sy, dd, gsy; } hl = {NULL, -1, 0, 0, 0, 0};

/* *hit：2 是立面（墙、山墙，画暗一点），3 是屋顶坡面（亮） */
static uint16_t vox_house(const dobj *o, int u, int v, int z, int *hit)
{
    const htex *t = &HT[o->p];
    const df_img *im = t->im;
    int W = o->w, D = o->d, ok;
    uint16_t c;
    if (hl.o != o || hl.z != z) {
        int rows = t->wt - t->rt, hw = (t->wb - t->wt) * 85 / 100, rz = o->h - 1 - hw;
        if (rz < 1) rz = 1;
        hl.o = o; hl.z = z; hl.roof = z >= hw;
        if (!hl.roof) hl.sy = t->wb - 1 - z * (t->wb - t->wt) / hw;
        else {
            int dz = z - hw;
            hl.dd = dz * ((t->fg ? W : D) / 2) / rz;
            hl.gsy = t->wt - 1 - dz * rows / rz;
        }
    }
    if (!hl.roof) { /* 墙：正面贴原图，背面照正面反过来，两侧取墙角那几列 */
        *hit = 2;
        if (v >= D - 2) c = img_at(im, 3 + u, hl.sy, &ok);
        else if (v <= 1) c = img_at(im, 3 + W - 1 - u, hl.sy, &ok);
        else if (u <= 1 || u >= W - 2) c = img_at(im, 6 + v % 6, hl.sy, &ok);
        else return DF_RGB(90, 60, 40);
        return ok ? c : DF_RGB(70, 46, 32);
    }
    int rows = t->wt - t->rt, sy, dd = hl.dd;
    if (t->fg) { /* 山墙朝前：屋脊沿 v，横截面是个三角 */
        if (u < dd || u >= W - dd) { *hit = 0; return 0; }
        if (v >= D - 2 || v <= 1) { /* 山墙那面：原图上屋顶三角里那一行 */
            c = img_at(im, 3 + (v <= 1 ? W - 1 - u : u), hl.gsy, &ok);
            if (ok) { *hit = 2; return c; }
        }
        int e = u < W - 1 - u ? u : W - 1 - u;
        sy = t->wt - e * rows / (W / 2) + 2 + ((v >> 2) & 3);
    } else { /* 屋脊沿 u：前坡贴原图的屋顶，后坡对称 */
        if (v < dd || v >= D - dd) { *hit = 0; return 0; }
        if (u <= 1 || u >= W - 2) { *hit = 2; c = img_at(im, 6, t->wt + 4, &ok); return ok ? c : DF_RGB(90, 60, 40); }
        int e = v < D - 1 - v ? v : D - 1 - v;
        sy = t->wt - 1 - e * (rows - 1) / (D / 2);
    }
    *hit = 3;
    if (sy < t->rt) sy = t->rt;
    for (int k = 0; k < 8 && sy < t->wt; k++, sy++) { /* 烟囱、招牌那几点是透明的，往下找屋顶 */
        c = img_at(im, 3 + u, sy, &ok);
        if (ok) return c;
    }
    return DF_RGB(110, 70, 50);
}

/* 树叶、石头的明暗：一点点乱 */
static uint16_t leaf(uint16_t a, uint16_t b, uint16_t lite, int u, int v, int z)
{
    uint32_t h = hash2(u * 31 + z, v * 17 - z);
    return (h & 7) == 0 ? lite : (h & 1) ? a : b;
}

/* (u,v,z) 这一格是什么颜色；*hit 为 0 是空 */
static uint16_t vox(const dobj *o, int u, int v, int z, int *hit)
{
    int ok;
    *hit = 1;
    switch (o->kind) {
    case K_HOUSE: return vox_house(o, u, v, z, hit);
    case K_STATION: {
        const int W = 56, D = 30;
        const df_img *im = &img_buildings_station;
        if (z < 22) { /* 墙：正面贴原图的门、窗、木台阶 */
            int sy = 86 - z * 46 / 22;
            if (v >= D - 2) return img_at(im, 8 + u * 104 / W, sy, &ok);
            if (v <= 1) return img_at(im, 8 + (W - 1 - u) * 104 / W, sy, &ok);
            if (u <= 1 || u >= W - 2) return img_at(im, 38 + (v % 8), sy, &ok); /* 侧面：取正面没窗的那段木板 */
            return DF_RGB(220, 222, 228);
        }
        int d = (z - 22) * 2; /* 屋顶：前后两面山墙，往左右两边斜下去 */
        if (u < d || u >= W - d) { *hit = 0; return 0; }
        if (v >= D - 2 || v <= 1) { /* 山墙：原图的钟和屋檐 */
            uint16_t c = img_at(im, 8 + u * 104 / W, 40 - (z - 22) * 30 / 14, &ok);
            if (ok) return c;
        }
        /* 石板瓦：一排一排，每排错半块，屋脊亮一点 */
        if (u - d <= 0 || W - d - 1 - u <= 0) return DF_RGB(46, 46, 70);
        if (z >= 34) return DF_RGB(150, 150, 176);
        if (z % 3 == 0) return DF_RGB(58, 60, 88);
        return ((v + (z / 3) * 3) % 6 == 0) ? DF_RGB(66, 68, 98) : DF_RGB(92, 96, 128);
    }
    case K_LOCO: {
        static const uint16_t NAVY = DF_RGB(44, 58, 128), GOLD = DF_RGB(232, 182, 64), CAB = DF_RGB(214, 86, 44),
                              BLACK = DF_RGB(36, 34, 44), WHEEL = DF_RGB(198, 58, 40), GLASS = DF_RGB(96, 160, 214);
        if (z < 6) { /* 轮子：两侧三大一小，中间是排障器和车架 */
            if (u <= 3 && z < 5 && v >= 2 && v <= 11) return WHEEL;
            if (v <= 2 || v >= 11) {
                static const int8_t WC[4] = {9, 18, 27, 38};
                for (int i = 0; i < 4; i++) if (in_circle(u - WC[i], z - 3, i == 3 ? 9 : 14)) return in_circle(u - WC[i], z - 3, 1) ? BLACK : WHEEL;
            }
            if (z >= 4 && v >= 1 && v <= 12) return DF_RGB(70, 40, 40);
            break;
        }
        if (u >= 31) { /* 驾驶室 */
            if (z >= 22) { if (z < 24 && u >= 30) return DF_RGB(70, 34, 30); break; }
            if ((v <= 0 || v >= 13) && z >= 13 && z <= 18 && u >= 34 && u <= 40) return GLASS;
            return CAB;
        }
        if (u >= 4 && u <= 8 && v >= 4 && v <= 9 && z >= 17 && z <= 25) return BLACK;  /* 烟囱 */
        if (u >= 15 && u <= 19 && v >= 4 && v <= 9 && z >= 17 && z <= 19) return GOLD; /* 汽包 */
        if (u >= 1 && z <= 17 && in_circle(2 * v - 13, 2 * z - 23, 128)) {              /* 锅炉 */
            if (u <= 2) return DF_RGB(60, 60, 70);
            return (u == 11 || u == 21) ? GOLD : NAVY;
        }
        break;
    }
    case K_CACTUS: {
        static const uint16_t G = DF_RGB(84, 152, 74);
        if (u >= 3 && u <= 5 && v >= 3 && v <= 5) return (z + u) % 3 ? G : DF_RGB(64, 126, 60);
        if (v >= 3 && v <= 5 && ((u <= 2 && z >= 7 && z <= 9) || (u <= 1 && z >= 7 && z <= 13))) return G;
        if (v >= 3 && v <= 5 && ((u >= 6 && z >= 10 && z <= 12) || (u >= 7 && z >= 10 && z <= 15))) return G;
        break;
    }
    case K_BARREL:
        if (!in_circle(2 * u - 6, 2 * v - 6, 36)) break;
        return (z == 2 || z == 6) ? DF_RGB(70, 46, 30) : DF_RGB(150, 96, 52);
    case K_PINE: { /* 松：细干，上面一节节往上收的塔 */
        int c = o->w - 1;
        if (z < 10) { if (in_circle(2 * u - c, 2 * v - c, 9)) return DF_RGB(96, 62, 40); break; }
        int zz = z - 8, n = o->h - 8, tier = zz % 12;
        int r = (o->w / 2) * (n - zz) / n * (18 - tier) / 18 + 1;
        if (!in_circle(2 * u - c, 2 * v - c, 4 * r * r)) break;
        return leaf(DF_RGB(40, 104, 66), DF_RGB(52, 120, 72), DF_RGB(96, 160, 96), u, v, z);
    }
    case K_OAK: { /* 橡：粗干，上面一团鼓鼓的 */
        int c = o->w - 1, zc = o->h * 2 / 3, rr = o->w / 2 - 1;
        if (z < zc && in_circle(2 * u - c, 2 * v - c, 16)) return DF_RGB(110, 72, 44);
        int du = 2 * u - c, dv = 2 * v - c, dz = 2 * (z - zc) * o->w / o->h;
        int bump = (int)(hash2(u >> 2, (v >> 2) + (z >> 2) * 9) & 31);
        if (du * du + dv * dv + dz * dz > 4 * rr * rr - bump * 6) break;
        return leaf(DF_RGB(72, 140, 64), DF_RGB(90, 160, 72), DF_RGB(160, 200, 100), u, v, z);
    }
    case K_CYCAD:
    case K_PALM: { /* 苏铁、棕榈：一根干，顶上八片叶子往外拱再垂下来 */
        int c = o->w / 2, top = o->kind == K_PALM ? o->h - 10 : o->h - 12;
        int du = u - c, dv = v - c;
        if (o->kind == K_PALM) du -= z * z / (o->h * 6); /* 棕榈干有点弯 */
        if (z < top) {
            if (du * du + dv * dv <= (o->kind == K_PALM ? 3 : 6)) return (z >> 1) & 1 ? DF_RGB(120, 84, 54) : DF_RGB(88, 60, 40);
            break;
        }
        int ax = du < 0 ? -du : du, ay = dv < 0 ? -dv : dv;
        int dist = ax > ay ? ax : ay;
        int onray = ay <= 1 || ax <= 1 || (ax - ay <= 1 && ay - ax <= 1);
        int fz = top + 4 - dist * dist * (o->kind == K_PALM ? 9 : 7) / (o->w * 4);
        if (dist <= 2 && z <= top + 4) return DF_RGB(70, 120, 50);
        if (!onray || dist > o->w / 2 || z < fz - 1 || z > fz + 1) break;
        return (dist & 1) ? DF_RGB(70, 150, 70) : DF_RGB(100, 176, 80);
    }
    case K_ROCK: {
        int du = 2 * u - (o->w - 1), dv = 2 * v - (o->d - 1);
        if (du * du * 256 / (o->w * o->w) + dv * dv * 256 / (o->d * o->d) + z * z * 256 / (o->h * o->h) > 256) break;
        return leaf(DF_RGB(130, 124, 120), DF_RGB(150, 144, 136), DF_RGB(196, 190, 180), u, v, z);
    }
    case K_STAKE: /* 测绘桩：木桩，顶上一面红旗 */
        if (u <= 1 && v >= 1 && v <= 2) return z >= o->h - 3 ? DF_RGB(220, 60, 50) : (z & 3) ? DF_RGB(200, 160, 110) : DF_RGB(150, 110, 70);
        if (u >= 2 && v >= 1 && v <= 2 && z >= o->h - 9 + ((u >> 1) & 1) && z <= o->h - 4 + ((u >> 1) & 1))
            return (u + z) % 5 ? DF_RGB(226, 54, 54) : DF_RGB(250, 120, 100);
        break;
    case K_BONE: /* 骨笛派的界桩：白骨桩，顶上一截横骨，两头鼓 */
        if (in_circle(2 * u - 7, 2 * v - 7, 9) && z < o->h - 3) return (z % 6) ? DF_RGB(236, 226, 200) : DF_RGB(196, 180, 150);
        if (v >= 3 && v <= 4 && z >= o->h - 4) {
            if (u <= 1 || u >= 6) return DF_RGB(246, 238, 214);
            if (z >= o->h - 3 && z <= o->h - 2) return DF_RGB(226, 214, 186);
        }
        break;
    case K_ROPE: { /* 警戒绳：两桩之间垂下来一点，每隔一段系一块红布 */
        int sag = 20 * u * (o->w - u) / (o->w * o->w);
        int zr = o->h - 3 - sag;
        if (v > 1) break;
        if (z == zr) return (u % 3) ? DF_RGB(206, 170, 110) : DF_RGB(150, 110, 70);
        if (u % 12 == 6 && z < zr && z >= zr - 3) return DF_RGB(210, 50, 60);
        break;
    }
    case K_LAMP: /* 路灯：黑铁杆，顶上一盏黄灯 */
        if (z >= o->h - 5) return z >= o->h - 2 ? DF_RGB(50, 44, 50) : DF_RGB(255, 220, 120);
        if (u >= 1 && u <= 2 && v >= 1 && v <= 2) return DF_RGB(50, 44, 50);
        break;
    }
    *hit = 0;
    return 0;
}

/* ---------- 沙盘 ---------- */

typedef struct {
    uint16_t (*ground)(int, int);
    const dobj *o; uint8_t no;
    const dbb *bb; uint8_t nbb;
    int16_t cx, cy; /* 中心：借给裂缝那边时按中心对齐 */
    uint8_t unit;   /* 一个单位合镇上几个像素 */
} dscene;

static const dobj ST_O[] = {
    {K_STATION, 0, 2, 0, -20, 56, 30, 36}, {K_LOCO, 0, 2, -62, 13, 44, 14, 25},
    {K_BARREL, 0, 2, 34, -1, 7, 7, 9}, {K_BARREL, 0, 2, 40, 1, 7, 7, 9},
    {K_CACTUS, 0, 2, -72, 50, 9, 9, 18}, {K_CACTUS, 0, 2, 70, -50, 9, 9, 18},
    {K_CACTUS, 0, 2, 96, 46, 9, 9, 18}, {K_CACTUS, 0, 2, -100, -44, 9, 9, 18},
};
static const dbb ST_B[] = {{255, -18, 2, 0, 0, 32}};

static const dobj SP_O[] = {
    {K_ROCK, 0, 2, -70, -24, 18, 14, 10}, {K_ROCK, 0, 2, 64, 26, 22, 16, 12}, {K_ROCK, 0, 2, 20, -50, 14, 10, 8},
    {K_ROCK, 0, 2, -30, 50, 12, 10, 7},
    {K_PINE, 0, 3, -120, -90, 22, 22, 50}, {K_PINE, 0, 3, -60, -120, 22, 22, 56}, {K_PINE, 0, 3, 20, -130, 22, 22, 50},
    {K_PINE, 0, 3, 100, -100, 22, 22, 54}, {K_PINE, 0, 3, 150, -40, 22, 22, 48}, {K_PINE, 0, 3, -160, -20, 22, 22, 52},
    {K_OAK, 0, 3, 150, 30, 26, 26, 34}, {K_OAK, 0, 3, -150, 40, 26, 26, 34},
};
static const dbb SP_B[] = {
    {DF_SP_MAIASAURA, -64, 36, 0, 0, 46}, {DF_SP_PARASAUR, 40, -56, 0, 0, 50}, {DF_SP_PSITTACOSAURUS, 34, 54, 0, 0, 32},
};

static const dobj GR_O[] = {
    {K_CYCAD, 0, 3, -130, -60, 30, 30, 26}, {K_CYCAD, 0, 3, 120, -80, 30, 30, 26}, {K_PALM, 0, 3, -40, -110, 34, 34, 56},
    {K_PALM, 0, 3, 60, -130, 34, 34, 56}, {K_CYCAD, 0, 3, 170, 110, 30, 30, 26}, {K_PALM, 0, 3, -170, 120, 34, 34, 56},
    {K_ROCK, 0, 2, 20, -40, 20, 14, 10},
    /* 测绘桩一排插在铁轨北边，骨笛派的绳子从桩子中间横穿过去 */
    {K_STAKE, 0, 2, -90, 42, 12, 4, 24}, {K_STAKE, 0, 2, -30, 44, 12, 4, 24}, {K_STAKE, 0, 2, 30, 42, 12, 4, 24},
    {K_STAKE, 0, 2, 90, 44, 12, 4, 24},
    {K_BONE, 0, 2, -120, 46, 8, 8, 22}, {K_BONE, 0, 2, -60, 46, 8, 8, 22}, {K_BONE, 0, 2, 0, 46, 8, 8, 22},
    {K_BONE, 0, 2, 60, 46, 8, 8, 22}, {K_BONE, 0, 2, 120, 46, 8, 8, 22},
    {K_ROPE, 0, 2, -90, 50, 60, 2, 20}, {K_ROPE, 0, 2, -30, 50, 60, 2, 20}, {K_ROPE, 0, 2, 30, 50, 60, 2, 20},
    {K_ROPE, 0, 2, 90, 50, 60, 2, 20},
};
static const dbb GR_B[] = {
    {DF_SP_AMARGASAURUS, 60, -10, -16, 0, 70}, {DF_SP_PLATEOSAURUS, 130, 10, -19, 0, 54}, {DF_SP_PSITTACOSAURUS, 190, 24, -24, 0, 30},
    {DF_SP_PARASAUR, 0, -30, -12, 0, 50}, {DF_SP_PROTOCERATOPS, 100, -40, -14, 0, 32},
};

/* 小镇：照 route1 摆房子、树、路灯，开场时现搭一次 */
static dobj TW_O[40];
static uint8_t tw_n;
static const dbb TW_B[] = {
    {DF_SP_BRACHIOSAURUS, 150, 146, 10, 0, 110}, {DF_SP_PARASAUR, 110, 140, 14, 0, 46},
    {DF_SP_PROTOCERATOPS, 190, 152, 18, 0, 30}, {DF_SP_DIMORPHODON, 0, 150, 46, 56, 28},
};

static void town_build(void)
{
    if (tw_n) return;
    const df_map *m = &MAP_ROUTE1;
    for (int i = 0; i < m->nhouses && tw_n < 40; i++) {
        const df_house *h = &m->houses[i];
        dobj *o = &TW_O[tw_n];
        int cx = (h->x * 2 + h->w) * DF_TS / 2;
        if (h->img == &img_buildings_locomotive) {
            *o = (dobj){K_LOCO, 0, 2, (int16_t)cx, 14, 44, 14, 25};
            tw_n++;
            continue;
        }
        int k = 0;
        while (k < NHT && HT[k].im != h->img) k++;
        if (k == NHT) continue;
        const htex *t = &HT[k];
        int W = h->img->w - 6, D = (t->wt - t->rt) * 14 / 10, hw = (t->wb - t->wt) * 85 / 100;
        int hr = hw + (t->wt - t->rt) * (t->fg ? 90 : 55) / 100;
        int front = (h->y + h->h) * DF_TS - (h->img->h - t->wb);
        *o = (dobj){K_HOUSE, (uint8_t)k, 2, (int16_t)cx, (int16_t)(front - D / 2), (uint8_t)W, (uint8_t)D, (uint8_t)(hr + 1)};
        tw_n++;
    }
    for (int i = 0; i < m->ntrees && tw_n < 40; i++) {
        const df_tree *t = &m->trees[i];
        int x = t->x * DF_TS + 8, y = t->y * DF_TS + 8;
        TW_O[tw_n++] = t->kind == 0 ? (dobj){K_PINE, 0, 3, (int16_t)x, (int16_t)y, 22, 22, 50}
                     : t->kind == 1 ? (dobj){K_OAK, 0, 3, (int16_t)x, (int16_t)y, 26, 26, 34}
                                    : (dobj){K_CYCAD, 0, 3, (int16_t)x, (int16_t)y, 30, 30, 26};
    }
    for (int i = 0; i < m->nlamps && tw_n < 40; i++)
        TW_O[tw_n++] = (dobj){K_LAMP, 0, 3, (int16_t)(m->lamps[i].x * DF_TS + 8), (int16_t)(m->lamps[i].y * DF_TS + 12), 4, 4, 14};
    static const int16_t CAC[][2] = {{400, 40}, {610, 300}, {150, 400}, {470, 410}, {640, 120}};
    for (int i = 0; i < 5 && tw_n < 40; i++) TW_O[tw_n++] = (dobj){K_CACTUS, 0, 4, CAC[i][0], CAC[i][1], 9, 9, 18};
    if (tw_n < 39) {
        TW_O[tw_n++] = (dobj){K_BARREL, 0, 4, 268, 132, 7, 7, 9};
        TW_O[tw_n++] = (dobj){K_BARREL, 0, 4, 284, 136, 7, 7, 9};
    }
}

static dscene SC[5] = {
    {0},
    {g_station, ST_O, sizeof ST_O / sizeof ST_O[0], ST_B, 1, -12, -2, 2},
    {g_town, TW_O, 0, TW_B, sizeof TW_B / sizeof TW_B[0], 330, 150, 1},
    {g_spring, SP_O, sizeof SP_O / sizeof SP_O[0], SP_B, sizeof SP_B / sizeof SP_B[0], 0, 0, 1},
    {g_grass, GR_O, sizeof GR_O / sizeof GR_O[0], GR_B, sizeof GR_B / sizeof GR_B[0], 0, 0, 1},
};
static const dscene *cur = &SC[DIO_STATION], *alt;
static float ka; /* 那边一个单位合这边几个 */

void dio_scene(int scene, int a, int show)
{
    town_build();
    SC[DIO_TOWN].no = tw_n;
    SC[DIO_STATION].nbb = (uint8_t)(show ? 1 : 0);
    SC[DIO_TOWN].nbb = (uint8_t)(show ? sizeof TW_B / sizeof TW_B[0] : 0);
    cur = &SC[scene];
    alt = a ? &SC[a] : NULL;
    ka = alt ? (float)alt->unit / cur->unit : 1;
}

static const int16_t *alt_l, *alt_r;
void dio_alt_rows(const int16_t *l, const int16_t *r) { alt_l = l; alt_r = r; }

void dio_ground(int top, int bot)
{
    uint16_t *fb = gfx_fb();
    for (int y = top > DIO_HY + 1 ? top : DIO_HY + 1; y < bot; y++) {
        float d = H * F / (float)(y - DIO_HY);
        /* 这一行最左边那点和往右一像素走多少，16.16 定点 */
        float wx0 = cam_x + fx * d - rx * d * (DF_W / 2) / F, wy0 = cam_y + fy * d - ry * d * (DF_W / 2) / F;
        int32_t u = (int32_t)(wx0 * 65536.0f), v = (int32_t)(wy0 * 65536.0f);
        int32_t du = (int32_t)(rx * d / F * 65536.0f), dv = (int32_t)(ry * d / F * 65536.0f);
        int fog = fog_of(d, 230);
        uint16_t *out = fb + y * DF_W;
        int xl = 0, xr = 0;
        if (alt && alt_l && alt_l[y] < alt_r[y]) { xl = alt_l[y]; xr = alt_r[y]; }
        uint16_t (*g)(int, int) = cur->ground;
        for (int x = 0; x < DF_W; x++, u += du, v += dv) {
            uint16_t c;
            if (x >= xl && x < xr) /* 裂缝里：同一块地，换成那边的年代 */
                c = alt->ground((int)(((u >> 16) - cur->cx) / ka) + alt->cx, (int)(((v >> 16) - cur->cy) / ka) + alt->cy);
            else c = g(u >> 16, v >> 16);
            out[x] = fog ? mix(c, HAZE, fog) : c;
        }
    }
}

/* 第 z 层实心的部分落在哪个 [ua,ub)×[va,vb) 里：只在这个框里取色，屋顶、树冠外面那些空格不用一格格问 */
static void zbox(const dobj *o, int z, int *ua, int *ub, int *va, int *vb)
{
    int W = o->w, D = o->d;
    *ua = 0; *ub = W; *va = 0; *vb = D;
    switch (o->kind) {
    case K_HOUSE: {
        const htex *t = &HT[o->p];
        int hw = (t->wb - t->wt) * 85 / 100, rz = o->h - 1 - hw;
        if (rz < 1) rz = 1;
        if (z < hw) return;
        if (t->fg) { int dd = (z - hw) * (W / 2) / rz; *ua = dd; *ub = W - dd; }
        else { int dd = (z - hw) * (D / 2) / rz; *va = dd; *vb = D - dd; }
        return;
    }
    case K_STATION:
        if (z >= 22) { *ua = (z - 22) * 2; *ub = W - (z - 22) * 2; }
        return;
    case K_PINE: {
        int c = (W - 1) / 2, r = 2;
        if (z >= 10) { int zz = z - 8, n = o->h - 8; r = (W / 2) * (n - zz) / n + 2; }
        *ua = *va = c - r; *ub = *vb = c + r + 2;
        break;
    }
    case K_CYCAD:
    case K_PALM: {
        int top = o->kind == K_PALM ? o->h - 10 : o->h - 12, c = W / 2;
        if (z >= top) return;
        int b = o->kind == K_PALM ? z * z / (o->h * 6) : 0;
        *ua = c + b - 3; *ub = c + b + 4; *va = c - 3; *vb = c + 4;
        break;
    }
    case K_OAK: {
        int c = (W - 1) / 2, zc = o->h * 2 / 3;
        if (z < zc - (W / 2)) { *ua = *va = c - 3; *ub = *vb = c + 4; }
        break;
    }
    case K_STAKE: *va = 1; *vb = 3; return;
    case K_ROPE: *vb = 2; return;
    case K_LAMP: if (z < o->h - 5) { *ua = *va = 1; *ub = *vb = 3; } return;
    }
    if (*ua < 0) *ua = 0;
    if (*va < 0) *va = 0;
    if (*ub > W) *ub = W;
    if (*vb > D) *vb = D;
}

static uint8_t cov[DF_W * DF_H / 8]; /* 已经被更近的东西占了的点 */
#define COV(b) (cov[(b) >> 3] & (1 << ((b) & 7)))
#define SETCOV(b) (cov[(b) >> 3] |= (uint8_t)(1 << ((b) & 7)))

/* 0 不管裂缝；1 只画裂缝外；2 只画裂缝里 */
static int clip_mode;
static int clipped(int x, int y)
{
    if (!clip_mode) return 0;
    int in = x >= alt_l[y] && x < alt_r[y];
    return clip_mode == 1 ? in : !in;
}

/* 世界坐标 (wx,wy) 投到屏幕：返回离镜头多远，<= 0 在身后 */
static float project(float wx, float wy, float *sx, float *sy)
{
    float ex = wx - cam_x, ey = wy - cam_y;
    float d = ex * fx + ey * fy, l = ex * rx + ey * ry;
    if (d <= 1) return 0;
    *sx = DF_W / 2 + l * F / d;
    *sy = DIO_HY + H * F / d;
    return d;
}

/* 一个叠片：中心在 (wx,wy)，一格占 k 个单位 */
static void draw_stack(const dobj *o, float wx, float wy, float k, int top, int bot)
{
    float ax, ay, d = project(wx, wy, &ax, &ay);
    if (d < H * 1.6f) return; /* 脚底远在画面下面、贴着镜头的：又大又费，不画 */
    const int W = o->w, D = o->d, HT_ = o->h;
    float s = F / d, sq = H / d; /* 横向一单位几像素；地面往远处压扁多少 */
    float hw = W * k / 2, hd = D * k / 2;
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (int c = 0; c < 4; c++) { /* 占地四个角在屏幕上的范围 */
        float cx = c & 1 ? hw : -hw, cy = c & 2 ? hd : -hd;
        float l = cx * rx + cy * ry, dd = cx * fx + cy * fy;
        float sx = ax + s * l, sy = ay - s * sq * dd;
        if (sx < x0) x0 = sx;
        if (sx > x1) x1 = sx;
        if (sy < y0) y0 = sy;
        if (sy > y1) y1 = sy;
    }
    int lmax = (int)(HT_ * k * s);
    int ix0 = (int)x0 - 1, ix1 = (int)x1 + 1;
    if (ix0 < 0) ix0 = 0;
    if (ix1 > DF_W - 1) ix1 = DF_W - 1;
    if (ix0 > ix1 || y1 + 1 < top || y0 - lmax - 1 > bot) return;
    uint16_t *fb = gfx_fb();
    int fog = fog_of(d, 200);
    /* 每行记一段已经被这个东西盖满的连续区间，下一层落在这段里的点整段跳过（实心的墙一行要被几十层扫过） */
    static int16_t rl[DF_H], rr[DF_H];
    for (int y = top; y < bot; y++) { rl[y] = 1; rr[y] = 0; }
    /* 逆向：屏幕点 (px,py)、抬了 L 像素 → 这一层里的 (u,v)，单位是格 */
    float inv_s = 1.0f / s, inv_ssq = 1.0f / (s * sq), ik = 1.0f / k;
    float du = rx * inv_s * ik, dv = ry * inv_s * ik;
    int32_t duf = (int32_t)(du * 65536.0f), dvf = (int32_t)(dv * 65536.0f);
    int has_du = du > 1e-6f || du < -1e-6f, has_dv = dv > 1e-6f || dv < -1e-6f;
    float idu = has_du ? 1.0f / du : 0, idv = has_dv ? 1.0f / dv : 0;
    /* 只走投到 [top,bot) 里的那几层 */
    int Lhi = (int)(y1 - top) + 1, Llo = (int)(y0 - bot) - 1;
    if (Lhi < lmax) lmax = Lhi;
    for (int L = lmax; L >= 0 && L >= Llo; L--) {
        int z = (int)(L * inv_s * ik);
        if (z >= HT_) continue;
        int ua, ub, va, vb;
        zbox(o, z, &ua, &ub, &va, &vb);
        if (ua >= ub || va >= vb) continue;
        int ya = (int)(y0 - L) - 1, yb = (int)(y1 - L) + 1;
        if (ya < top) ya = top;
        if (yb > bot - 1) yb = bot - 1;
        for (int py = ya; py <= yb; py++) {
            float dd = -(py + L - ay) * inv_ssq;
            /* 这一行上 (u,v) 随 px 线性变：u = u0 + px·du。先算出落在占地里的那一段 px，只走这一段 */
            float u0 = (rx * (-ax * inv_s) + fx * dd) * ik + W / 2.0f, v0 = (ry * (-ax * inv_s) + fy * dd) * ik + D / 2.0f;
            float pa = (float)ix0, pb = (float)ix1 + 1;
            if (has_du) {
                float a = (ua - u0) * idu, b = (ub - u0) * idu;
                if (a > b) { float t = a; a = b; b = t; }
                if (a > pa) pa = a;
                if (b < pb) pb = b;
            } else if (u0 < ua || u0 >= ub) continue;
            if (has_dv) {
                float a = (va - v0) * idv, b = (vb - v0) * idv;
                if (a > b) { float t = a; a = b; b = t; }
                if (a > pa) pa = a;
                if (b < pb) pb = b;
            } else if (v0 < va || v0 >= vb) continue;
            int pxa = (int)pa, pxb = (int)pb + 1;
            if (pxa < ix0) pxa = ix0;
            if (pxb > ix1) pxb = ix1;
            int cl = rl[py], cr = rr[py];
            if (cl <= cr) {
                if (pxa >= cl && pxb <= cr) continue;
                if (pxa >= cl && pxa <= cr + 1) pxa = cr + 1;
                else if (pxb >= cl - 1 && pxb <= cr) pxb = cl - 1;
            }
            if (pxa > pxb) continue;
            int full = 1;
            int32_t uf = (int32_t)((u0 + du * pxa) * 65536.0f), vf = (int32_t)((v0 + dv * pxa) * 65536.0f);
            int row = py * DF_W;
            for (int px = pxa; px <= pxb; px++, uf += duf, vf += dvf) {
                int bit = row + px;
                if (COV(bit)) continue;
                int u = uf >> 16, v = vf >> 16;
                if (uf < 0 || vf < 0 || u < ua || v < va || u >= ub || v >= vb) { full = 0; continue; }
                if (clipped(px, py)) { full = 0; continue; }
                int hit;
                uint16_t c = vox(o, u, v, z, &hit);
                if (!hit) { full = 0; continue; }
                if (hit == 2) c = mix(c, DF_RGB(40, 24, 30), 50); /* 侧面暗一点 */
                else if (hit == 1 && z + 1 < HT_) { /* 上面还有东西，这一点是侧面 */
                    int above;
                    vox(o, u, v, z + 1, &above);
                    if (above) c = mix(c, DF_RGB(40, 24, 30), 50);
                }
                if (fog) c = mix(c, HAZE, fog);
                fb[bit] = c;
                SETCOV(bit);
            }
            if (full) {
                if (cl > cr) { rl[py] = (int16_t)pxa; rr[py] = (int16_t)pxb; }
                else if (pxa <= cr + 1 && pxb >= cl - 1) {
                    if (pxa < cl) rl[py] = (int16_t)pxa;
                    if (pxb > cr) rr[py] = (int16_t)pxb;
                }
            }
        }
    }
}

/* 牌子：脚底在 (wx,wy)，高 size；flip 左右翻 */
static void draw_bb(const dbb *b, float wx, float wy, float k, uint32_t t, int top, int bot)
{
    float ax, ay, d = project(wx, wy, &ax, &ay);
    if (d < H * 0.4f) return;
    float s = F / d;
    int hpx = (int)(b->size * k * s), wpx = b->sp == 255 ? hpx / 2 : hpx;
    if (hpx < 2) return;
    const df_img *im;
    int sx, sy, sw, sh;
    if (b->sp == 255) { im = &img_ducks_ducks_sheet; sx = 0; sy = 0; sw = 16; sh = 32; }
    else {
        static const df_img *const SH[3] = {&img_dinos_dinos_early, &img_dinos_dinos_wild, &img_dinos_dinos_legends};
        const df_species *sp = &DF_SPECIES[b->sp];
        im = SH[sp->sheet]; sx = sp->col * 64; sy = sp->row * 64; sw = 64; sh = 64;
    }
    int bob = b->speed || b->sp == 255 ? (int)((t / (b->alt ? 120 : 200) + b->x) & 1) * (b->alt ? 2 : 1) : 0;
    int flip = b->speed * rx > 0; /* 图朝左；往屏幕右边走就翻过来 */
    int x0 = (int)ax - wpx / 2, y0 = (int)ay - hpx + 2 - bob - (int)(b->alt * k * s);
    int fog = fog_of(d, 200);
    uint16_t *fb = gfx_fb();
    for (int y = 0; y < hpx; y++) {
        int py = y0 + y;
        if (py < top || py >= bot) continue;
        int ty = sy + y * sh / hpx;
        for (int x = 0; x < wpx; x++) {
            int px = x0 + x;
            if (px < 0 || px >= DF_W) continue;
            int bit = py * DF_W + px;
            if (COV(bit) || clipped(px, py)) continue;
            int tx = sx + (flip ? wpx - 1 - x : x) * sw / wpx;
            uint8_t i = im->px[ty * im->w + tx];
            if (im->alpha[i] < 100) continue;
            fb[bit] = fog ? mix(im->pal[i], HAZE, fog) : im->pal[i];
            SETCOV(bit);
        }
    }
}

typedef struct { float d, wx, wy, k; uint8_t bb, clip; const void *p; } item;

static int collect(item *it, int n, const dscene *sc, int is_alt, uint32_t t)
{
    float f = is_alt ? ka : 1;
    for (int i = 0; i < sc->no + sc->nbb && n < 64; i++) {
        item *e = &it[n];
        float ox, oy;
        if (i < sc->no) {
            const dobj *o = &sc->o[i];
            e->bb = 0; e->p = o; e->k = o->k2 * 0.5f * f;
            ox = o->x; oy = o->y;
        } else {
            const dbb *b = &sc->bb[i - sc->no];
            e->bb = 1; e->p = b; e->k = f;
            ox = b->x + (float)b->speed * (float)t / 1000.0f; oy = b->y;
        }
        if (is_alt) { ox = cur->cx + (ox - sc->cx) * f; oy = cur->cy + (oy - sc->cy) * f; }
        e->wx = ox; e->wy = oy;
        e->clip = (uint8_t)(alt_l && alt ? (is_alt ? 2 : 1) : 0);
        float sx, sy;
        e->d = project(ox, oy, &sx, &sy);
        if (e->d <= 0) continue;
        n++;
    }
    return n;
}

void dio_objects(int top, int bot, uint32_t t)
{
    static item it[64];
    int n = collect(it, 0, cur, 0, t);
    if (alt && alt_l) n = collect(it, n, alt, 1, t);
    /* 近的先画，画过的点远的就跳过 */
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && it[j].d < it[j - 1].d; j--) { item x = it[j]; it[j] = it[j - 1]; it[j - 1] = x; }
    for (int q = 0; q < n; q++) { /* 牌子的影子先落在地上，再盖东西 */
        if (!it[q].bb || it[q].clip == 2) continue;
        const dbb *b = (const dbb *)it[q].p;
        float sx, sy;
        project(it[q].wx, it[q].wy, &sx, &sy);
        int w = (int)(b->size * it[q].k * F / it[q].d) * (b->sp == 255 ? 1 : 2) / 3;
        if (sy < bot) gfx_shade((int)sx - w / 2, (int)sy - 1, w, 3, b->alt ? 40 : 70);
    }
    memset(cov, 0, sizeof cov);
    for (int q = 0; q < n; q++) {
        clip_mode = it[q].clip;
        if (it[q].bb) draw_bb((const dbb *)it[q].p, it[q].wx, it[q].wy, it[q].k, t, top, bot);
        else draw_stack((const dobj *)it[q].p, it[q].wx, it[q].wy, it[q].k, top, bot);
    }
    clip_mode = 0;
}
