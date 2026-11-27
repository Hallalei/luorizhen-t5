/* 对战里的 3D 恐龙，见 df_voxel.h。
 *
 * 搭法：每种恐龙选一副「骨架」（兽脚、鸭嘴、蜥脚、甲龙、厚头、翼龙、镰刀、角龙、背帆四足），
 * 再按物种调身长、头大小、脖子尾巴长短，加招牌零件（冠、帆、颈盾、尾锤、颈刺、四翼、驼峰……）。
 * 颜色从这只的 2D 图里数出来（最多的当身体色，最亮的当肚皮，最艳的当冠和帆），所以 3D 和图鉴里的图是一家子。
 * 光照烘在体素里：朝上露着的亮、侧面中间、肚子底下暗。 */
#include "df_voxel.h"
#include "df_dinos.h"
#include "df_gfx.h"
#include "assets.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* 材质，体素里存 (材质-1)*4 + 明暗 + 1，0 是空 */
enum { M_NONE, M_BODY, M_BELLY, M_ACCENT, M_FEAT, M_EYE, M_CLAW, M_DECO, M_DECO2, M_LEATHER, M_GOLD, M_N };

typedef struct {
    uint8_t v[VOX_Z][VOX_Y][VOX_X];
    uint16_t pal[(M_N - 1) * 4 + 1];
    uint8_t ztop;          /* 最高一层 +1 */
    uint8_t bx0[VOX_Z], bx1[VOX_Z], by0[VOX_Z], by1[VOX_Z]; /* 每层有东西的范围，画的时候只扫这一块 */
    uint8_t ready;
} model;

#define REG 112 /* 画的时候深度缓冲多大（屏幕像素，正方形） */
static model *MD[2];
static int8_t *ZB;         /* REG×REG 的深度，-128 是空 */
static uint16_t *CB;       /* REG×REG 的颜色 */

int vox_init(const df_platform *pf)
{
    if (MD[0]) return 1;
    if (!pf || !pf->big_alloc) return 0;
    MD[0] = (model *)pf->big_alloc(sizeof(model));
    MD[1] = (model *)pf->big_alloc(sizeof(model));
    ZB = (int8_t *)pf->big_alloc(REG * REG);
    CB = (uint16_t *)pf->big_alloc(REG * REG * 2);
    if (!MD[0] || !MD[1] || !ZB || !CB) { MD[0] = MD[1] = NULL; return 0; }
    MD[0]->ready = MD[1]->ready = 0;
    return 1;
}

int vox_ready(int slot) { return slot >= 0 && slot < 2 && MD[slot] && MD[slot]->ready; }

/* ---------- 搭 ---------- */

static model *B;   /* 正在搭的 */
static float K;    /* 整体缩放 */

/* 设计坐标（尾巴 0、头 47，中线 y=12，脚底 z=0）按缩放换成格子 */
static float TX(float x) { return 24 + (x - 24) * K; }
static float TY(float y) { return 12 + (y - 12) * K; }
static float TZ(float z) { return z * K; }

static void put(int x, int y, int z, int m)
{
    if (x < 0 || y < 0 || z < 0 || x >= VOX_X || y >= VOX_Y || z >= VOX_Z) return;
    B->v[z][y][x] = (uint8_t)m;
}

/* 椭球 */
static void ell(float cx, float cy, float cz, float rx, float ry, float rz, int m)
{
    cx = TX(cx); cy = TY(cy); cz = TZ(cz); rx *= K; ry *= K; rz *= K;
    for (int z = (int)(cz - rz) - 1; z <= (int)(cz + rz) + 1; z++)
        for (int y = (int)(cy - ry) - 1; y <= (int)(cy + ry) + 1; y++)
            for (int x = (int)(cx - rx) - 1; x <= (int)(cx + rx) + 1; x++) {
                float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry, dz = (z + 0.5f - cz) / rz;
                if (dx * dx + dy * dy + dz * dz <= 1) put(x, y, z, m);
            }
}

/* 两头粗细不同的圆柱（脖子、尾巴、腿） */
static void cap(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1, int m)
{
    x0 = TX(x0); y0 = TY(y0); z0 = TZ(z0); x1 = TX(x1); y1 = TY(y1); z1 = TZ(z1); r0 *= K; r1 *= K;
    float rm = r0 > r1 ? r0 : r1;
    float ax = x1 - x0, ay = y1 - y0, az = z1 - z0, L2 = ax * ax + ay * ay + az * az;
    if (L2 < 0.01f) L2 = 0.01f;
    int xa = (int)((x0 < x1 ? x0 : x1) - rm) - 1, xb = (int)((x0 > x1 ? x0 : x1) + rm) + 1;
    int ya = (int)((y0 < y1 ? y0 : y1) - rm) - 1, yb = (int)((y0 > y1 ? y0 : y1) + rm) + 1;
    int za = (int)((z0 < z1 ? z0 : z1) - rm) - 1, zb = (int)((z0 > z1 ? z0 : z1) + rm) + 1;
    for (int z = za; z <= zb; z++)
        for (int y = ya; y <= yb; y++)
            for (int x = xa; x <= xb; x++) {
                float px = x + 0.5f - x0, py = y + 0.5f - y0, pz = z + 0.5f - z0;
                float t = (px * ax + py * ay + pz * az) / L2;
                if (t < 0) t = 0;
                if (t > 1) t = 1;
                float r = r0 + (r1 - r0) * t;
                float dx = px - ax * t, dy = py - ay * t, dz = pz - az * t;
                if (dx * dx + dy * dy + dz * dz <= r * r) put(x, y, z, m);
            }
}

/* 竖着的一片（背帆、颈盾、冠）：沿 x 从 xa 到 xb，底边 z0a→z0b，高 h（中间最高），厚 t */
static void sail(float xa, float xb, float z0a, float z0b, float h, float y, float t, int m)
{
    for (float x = xa; x <= xb; x += 0.5f / K) {
        float u = (x - xa) / (xb - xa);
        float base = z0a + (z0b - z0a) * u, hh = h * sinf(3.14159f * (0.15f + 0.85f * u));
        for (float z = base; z <= base + hh; z += 0.5f / K)
            for (float dy = -t / 2; dy <= t / 2; dy += 0.5f / K) put((int)TX(x), (int)TY(y + dy), (int)TZ(z), m);
    }
}

/* 一排尖刺：从 (x,y,z) 往 (dx,dy,dz) 方向长 */
static void spike(float x, float y, float z, float dx, float dy, float dz, float r, int m)
{
    cap(x, y, z, x + dx, y + dy, z + dz, r, 0.4f, m);
}

/* 搭的时候记下头、背在哪（设计坐标），装饰照着放 */
static float HX, HZ, HW, BX, BZ, BW, BR;
static void back(float x, float top, float half_w, float half_len) { BX = x; BZ = top; BW = half_w; BR = half_len; }

/* 两只眼睛：在头的两侧（顺便记下头在哪） */
static void eyes(float x, float z, float half_w)
{
    HX = x; HZ = z; HW = half_w;
    ell(x, 12 - half_w, z, 0.8f, 0.6f, 0.8f, M_EYE);
    ell(x, 12 + half_w, z, 0.8f, 0.6f, 0.8f, M_EYE);
}

/* 腿：从髋到脚，脚掌朝前 */
static void leg(float x, float y, float hip_z, float thick, float len, int bird)
{
    ell(x, y, hip_z, thick * 1.4f, thick, thick * 1.6f, M_BODY);              /* 大腿 */
    if (bird) {
        cap(x, y, hip_z - thick, x - 2, y, len * 0.45f, thick * 0.8f, thick * 0.55f, M_BODY);
        cap(x - 2, y, len * 0.45f, x, y, 1, thick * 0.55f, thick * 0.45f, M_BODY);
        cap(x - 1, y, 0.6f, x + 3, y, 0.6f, 0.9f, 0.6f, M_CLAW);               /* 脚趾 */
    } else {
        cap(x, y, hip_z - thick, x, y, 1, thick * 0.9f, thick * 0.8f, M_BODY);  /* 柱子腿 */
        ell(x + 0.5f, y, 0.8f, thick, thick, 0.9f, M_ACCENT);
    }
}

/* 一片平平的翼膜（两边对称）：前缘在 xf，后缘在 xb，从身侧 y0 张到翼尖 y1（离中线多远），高度从 z0 翘到 z1。
 * 翼尖收窄成三角 */
static void wing_sheet(float xf, float xb, float y0, float y1, float z0, float z1, int m)
{
    for (float y = y0; y <= y1; y += 0.4f / K) {
        float t = (y - y0) / (y1 - y0), z = z0 + (z1 - z0) * t;
        float x0 = xb + (xf - xb) * t * 0.8f, x1 = xf - t * 1.5f; /* 越往外后缘越往前收 */
        for (float x = x0; x <= x1; x += 0.4f / K) {
            put((int)TX(x), (int)TY(12 - y), (int)TZ(z), m);
            put((int)TX(x), (int)TY(12 + y), (int)TZ(z), m);
        }
    }
}

/* 骨架 */
enum { P_THERO, P_HADRO, P_SAURO, P_ANKY, P_DOME, P_PTERO, P_THERIZ, P_CERA, P_SAILQUAD };
/* 招牌零件 */
enum {
    F_CREST_TUBE = 1, F_SAIL = 2, F_FRILL = 4, F_CLUB = 8, F_SPIKES = 16, F_NECK_SPINES = 32, F_FEATHERS = 64,
    F_BIG_CLAW = 128, F_BIG_HEAD = 256, F_FOUR_WINGS = 512, F_FILTER_JAW = 1024, F_HUMP = 2048, F_DOME_SPIKES = 4096,
    F_CREST_FAN = 8192, F_CREST_ROUND = 16384, F_LONG_SNOUT = 32768
};
typedef struct { uint8_t plan; uint8_t size; uint16_t f; int8_t neck, tail, head; } shape;

/* 按 DF_SP_* 的顺序 */
static const shape SHAPES[DF_NSPECIES] = {
    {P_HADRO, 92, F_CREST_TUBE, 0, 0, 0},                     /* 副栉龙：后弯长管冠 */
    {P_THERO, 92, F_SAIL | F_LONG_SNOUT, 1, 1, 0},             /* 棘龙：高帆、长吻 */
    {P_PTERO, 90, F_CREST_FAN, 0, 0, 0},                       /* 古神翼龙：半圆高冠 */
    {P_PTERO, 80, F_FEATHERS, -2, 0, 1},                       /* 蛙嘴龙：小、短脸 */
    {P_THERO, 92, F_LONG_SNOUT | F_BIG_CLAW, 1, 1, 0},         /* 重爪龙：长吻、大爪 */
    {P_THERO, 72, F_FEATHERS | F_BIG_CLAW, 0, 2, -1},          /* 伶盗龙：羽毛、镰刀爪 */
    {P_SAILQUAD, 86, F_SAIL, 0, 0, 0},                         /* 帆背龙：四脚趴着的背帆 */
    {P_CERA, 80, F_FRILL, 0, 0, 0},                            /* 原角龙：颈盾 */
    {P_THERO, 74, F_FEATHERS | F_FOUR_WINGS, 0, 2, -1},        /* 小盗龙：四只翅膀 */
    {P_THERO, 74, F_CREST_ROUND, 2, 2, -1},                    /* 腔骨龙：细长 */
    {P_SAURO, 84, 0, -1, 0, 0},                                /* 板龙：短脖子的原蜥脚 */
    {P_HADRO, 92, F_CREST_ROUND, 0, 0, 0},                     /* 慈母龙：额头小冠 */
    {P_ANKY, 74, F_SPIKES, 0, 0, 0},                           /* 敏迷龙：小甲龙 */
    {P_SAURO, 84, F_NECK_SPINES, -2, 0, 0},                    /* 阿玛加龙：脖子上两排长刺 */
    {P_THERIZ, 78, 0, -2, 0, 0},                               /* 鹦鹉嘴龙：小个子 */
    {P_THERIZ, 80, F_FEATHERS, -1, 1, 0},                      /* 掘奔龙 */
    {P_PTERO, 88, F_FILTER_JAW, 0, 0, 0},                      /* 南翼龙：梳子嘴 */
    {P_DOME, 76, 0, 0, 0, -1},                                 /* 微肿头龙 */
    {P_ANKY, 86, F_SPIKES, 0, 0, 0},                           /* 北方盾龙：肩刺 */
    {P_DOME, 78, F_DOME_SPIKES, 0, 0, 0},                      /* 剑角龙：头后一圈小刺 */
    {P_DOME, 92, F_DOME_SPIKES, 0, 0, 1},                      /* 肿头龙：大圆顶 */
    {P_SAURO, 96, 0, 2, 0, 0},                                 /* 腕龙：脖子高高竖着 */
    {P_ANKY, 96, F_CLUB | F_SPIKES, 0, 0, 0},                  /* 包头龙：尾锤 */
    {P_PTERO, 76, F_LONG_SNOUT, 0, 2, 1},                      /* 双型齿翼龙：大头长尾 */
    {P_THERIZ, 86, F_FEATHERS | F_BIG_CLAW, 1, 0, 0},          /* 北票龙：大爪、羽毛、大肚子 */
    {P_HADRO, 110, F_CREST_ROUND, 0, 1, 1},                    /* 山东龙：巨大的鸭嘴龙 */
    {P_THERO, 104, F_FEATHERS | F_BIG_HEAD, 0, 1, 1},          /* 羽暴龙 */
    {P_THERO, 112, F_BIG_HEAD, -1, 1, 2},                      /* 霸王龙：大头小手 */
    {P_THERIZ, 108, F_HUMP | F_BIG_CLAW, 1, 0, 0},             /* 恐手龙：背上驼峰、长臂大爪 */
    {P_SAURO, 110, 0, 2, 2, 0},                                /* 超龙 */
    {P_SAURO, 116, 0, 1, 1, 0},                                /* 无畏巨龙 */
};

/* 兽脚类：横着的身子、长尾巴、两条大腿 */
static void build_thero(const shape *s)
{
    float hz = 19, nk = s->neck, tl = s->tail, hd = s->head;
    ell(24, 12, hz, 10, 5.5f, 6.5f, M_BODY);
    back(24, hz + 6.5f, 5.5f, 10);
    ell(25, 12, hz - 3, 7, 4.5f, 4, M_BELLY);
    cap(15, 12, hz + 1, 1 - tl, 12, hz - 3, 5, 0.8f, M_BODY);            /* 尾巴 */
    cap(31, 12, hz + 2, 34 + nk * 0.5f, 12, hz + 7 + nk, 3.8f, 3, M_BODY); /* 脖子 */
    float hx = 37 + nk * 0.5f, hzz = hz + 9 + nk, hr = (s->f & F_BIG_HEAD) ? 5.5f + hd : 4.2f + hd * 0.5f;
    ell(hx, 12, hzz, hr, hr * 0.75f, hr * 0.8f, M_BODY);
    float sn = (s->f & F_LONG_SNOUT) ? 8 : 4.5f;
    cap(hx + 2, 12, hzz - 0.5f, hx + 2 + sn, 12, hzz - 1.5f, hr * 0.65f, hr * 0.4f, M_BODY);  /* 吻 */
    cap(hx + 2, 12, hzz - 2.5f, hx + 1.5f + sn, 12, hzz - 2.8f, hr * 0.45f, hr * 0.3f, M_BELLY); /* 下颌 */
    eyes(hx + 1, hzz + 1.2f, hr * 0.7f);
    leg(22, 8.5f, hz - 2, 2.6f, hz, 1);
    leg(22, 15.5f, hz - 2, 2.6f, hz, 1);
    float arm = (s->f & F_BIG_HEAD) ? 0.6f : 1;
    cap(30, 9, hz - 1, 32, 8.5f, hz - 5 * arm, 1.1f, 0.8f, M_BODY);
    cap(30, 15, hz - 1, 32, 15.5f, hz - 5 * arm, 1.1f, 0.8f, M_BODY);
    if (s->f & F_BIG_CLAW) { spike(32, 8.5f, hz - 5, 2, 0, -2, 0.9f, M_CLAW); spike(32, 15.5f, hz - 5, 2, 0, -2, 0.9f, M_CLAW); }
    if (s->f & F_SAIL) sail(14, 32, hz + 3, hz + 4, 13, 12, 1.6f, M_FEAT);
    if (s->f & F_CREST_ROUND) sail(hx - 3, hx + 3, hzz + 2, hzz + 1, 3, 12, 1.2f, M_FEAT);
    if (s->f & F_FEATHERS) { /* 背上一溜羽毛、尾巴尖一簇 */
        for (int i = 0; i < 6; i++) spike(16 + i * 3, 12, hz + 5.5f, -1.5f, 0, 2.2f, 1.1f, M_FEAT);
        spike(2 - tl, 12, hz - 3, -3, 0, 1.5f, 1.4f, M_FEAT);
    }
    if (s->f & F_FOUR_WINGS) { /* 前后都长着羽翼：两对平片 */
        wing_sheet(32, 24, 4, 12, hz + 1, hz + 9, M_FEAT);
        wing_sheet(22, 14, 4, 10, hz - 4, hz + 1, M_ACCENT);
    }
    /* 背上一道深色 */
    cap(14, 12, hz + 5, 31, 12, hz + 6, 1.2f, 1.2f, M_ACCENT);
}

/* 鸭嘴龙：后腿站、前腿着地、粗尾巴、鸭子嘴 */
static void build_hadro(const shape *s)
{
    float hz = 17;
    ell(23, 12, hz, 11, 6.5f, 7.5f, M_BODY);
    back(23, hz + 7.5f, 6.5f, 11);
    ell(24, 12, hz - 3.5f, 8, 5.5f, 4.5f, M_BELLY);
    cap(13, 12, hz + 1, 0, 12, hz - 1, 5.5f, 1, M_BODY);
    cap(32, 12, hz + 2, 37, 12, hz + 9, 3.8f, 3, M_BODY);
    float hx = 39.5f + s->head * 0.5f, hzz = hz + 11;
    ell(hx, 12, hzz, 4, 3, 3.2f, M_BODY);
    cap(hx + 2, 12, hzz - 1, hx + 6.5f, 12, hzz - 2.5f, 2.4f, 2.2f, M_BELLY); /* 扁扁的鸭嘴 */
    eyes(hx, hzz + 1, 2.4f);
    leg(20, 8, hz - 2, 3.2f, hz, 0);
    leg(20, 16, hz - 2, 3.2f, hz, 0);
    cap(31, 9, hz - 3, 33, 9, 1, 1.6f, 1.3f, M_BODY);
    cap(31, 15, hz - 3, 33, 15, 1, 1.6f, 1.3f, M_BODY);
    if (s->f & F_CREST_TUBE) cap(hx - 1, 12, hzz + 2, hx - 9, 12, hzz + 7, 1.7f, 1.3f, M_FEAT); /* 往后弯的长管冠 */
    if (s->f & F_CREST_ROUND) sail(hx - 2, hx + 2, hzz + 2, hzz + 2, 2.5f, 12, 1.4f, M_FEAT);
    cap(12, 12, hz + 6.5f, 32, 12, hz + 7, 1.3f, 1.3f, M_ACCENT);
}

/* 蜥脚类：大肚子、四条柱子腿、长脖子长尾巴、小脑袋 */
static void build_sauro(const shape *s)
{
    float hz = 19, nk = s->neck;
    ell(22, 12, hz, 11, 7, 8, M_BODY);
    back(22, hz + 8, 7, 11);
    ell(23, 12, hz - 4, 8, 6, 4, M_BELLY);
    cap(12, 12, hz + 1, -2 - s->tail, 12, hz - 6, 5, 0.8f, M_BODY);
    float nx = 38 + (nk < 0 ? nk : 0), nz = hz + 14 + nk * 2;
    cap(30, 12, hz + 3, nx, 12, nz, 4.2f, 2.2f, M_BODY);
    ell(nx + 1.5f, 12, nz + 0.5f, 3, 2, 2, M_BODY);
    cap(nx + 2.5f, 12, nz, nx + 5, 12, nz - 0.5f, 1.6f, 1.4f, M_BODY);
    eyes(nx + 2, nz + 1, 1.5f);
    leg(15, 8, hz - 3, 3, hz, 0);
    leg(15, 16, hz - 3, 3, hz, 0);
    leg(29, 8, hz - 3, 3, hz, 0);
    leg(29, 16, hz - 3, 3, hz, 0);
    if (s->f & F_NECK_SPINES) /* 脖子上两排往后斜的长刺 */
        for (int i = 0; i < 6; i++) {
            float t = i / 6.0f, x = 31 + (nx - 31) * t, z = hz + 5 + (nz - hz - 5) * t;
            spike(x, 11, z + 2, -3, -0.5f, 6 - i * 0.5f, 0.7f, M_FEAT);
            spike(x, 13, z + 2, -3, 0.5f, 6 - i * 0.5f, 0.7f, M_FEAT);
        }
    cap(12, 12, hz + 7, 30, 12, hz + 7.5f, 1.4f, 1.4f, M_ACCENT);
}

/* 甲龙：又宽又矮，背上一块块甲，四条短腿 */
static void build_anky(const shape *s)
{
    float hz = 10;
    ell(23, 12, hz, 12, 8.5f, 5.5f, M_BODY);
    back(23, hz + 5.5f, 8.5f, 12);
    ell(23, 12, hz - 2.5f, 9, 7, 2.5f, M_BELLY);
    cap(12, 12, hz, 1, 12, hz - 1, 3.5f, 1.2f, M_BODY);
    ell(37, 12, hz, 4, 4, 3, M_BODY);
    cap(39, 12, hz - 0.5f, 41.5f, 12, hz - 1.5f, 2.2f, 1.6f, M_BODY);
    eyes(38.5f, hz + 1, 3);
    leg(16, 6.5f, hz - 2, 2.2f, hz, 0);
    leg(16, 17.5f, hz - 2, 2.2f, hz, 0);
    leg(30, 6.5f, hz - 2, 2.2f, hz, 0);
    leg(30, 17.5f, hz - 2, 2.2f, hz, 0);
    for (int i = 0; i < 6; i++) /* 背甲：三排小鼓包 */
        for (int j = -1; j <= 1; j++) ell(14 + i * 3.5f, 12 + j * 4.5f, hz + 4.5f - (j ? 1 : 0), 1.5f, 1.5f, 1.2f, M_ACCENT);
    if (s->f & F_SPIKES)
        for (int i = 0; i < 5; i++) {
            spike(15 + i * 4, 4, hz + 1, 0, -2.5f, 1, 1, M_FEAT);
            spike(15 + i * 4, 20, hz + 1, 0, 2.5f, 1, 1, M_FEAT);
        }
    if (s->f & F_CLUB) ell(0.5f, 12, hz - 1, 2.6f, 3.6f, 2.2f, M_ACCENT);
}

/* 厚头龙：两条腿，头顶一个圆骨顶 */
static void build_dome(const shape *s)
{
    float hz = 17;
    ell(24, 12, hz, 8.5f, 5.5f, 6.5f, M_BODY);
    back(24, hz + 6.5f, 5.5f, 8.5f);
    ell(25, 12, hz - 3, 6, 4.5f, 3.5f, M_BELLY);
    cap(16, 12, hz + 1, 3, 12, hz - 1, 4.5f, 1, M_BODY);
    cap(30, 12, hz + 2, 33, 12, hz + 7, 3.5f, 3, M_BODY);
    float hx = 35.5f, hzz = hz + 9, dr = 4 + s->head;
    ell(hx, 12, hzz, 4, 3.2f, 3.2f, M_BODY);
    cap(hx + 2, 12, hzz - 1, hx + 5, 12, hzz - 2, 2, 1.2f, M_BODY);
    ell(hx - 0.5f, 12, hzz + 2.5f, dr, dr * 0.85f, dr * 0.9f, M_FEAT); /* 骨顶 */
    eyes(hx + 1.5f, hzz + 0.5f, 2.6f);
    if (s->f & F_DOME_SPIKES)
        for (int i = 0; i < 5; i++) spike(hx - dr + 0.5f, 12 - 3 + i * 1.5f, hzz + 1, -2, (i - 2) * 0.6f, 0.5f, 0.6f, M_ACCENT);
    leg(22, 8.5f, hz - 2, 2.6f, hz, 1);
    leg(22, 15.5f, hz - 2, 2.6f, hz, 1);
    cap(29, 9.5f, hz - 1, 31, 9, hz - 4, 1, 0.7f, M_BODY);
    cap(29, 14.5f, hz - 1, 31, 15, hz - 4, 1, 0.7f, M_BODY);
}

/* 翼龙：小身子、长嘴，两片翼膜平平张开 */
static void build_ptero(const shape *s)
{
    float hz = 20;
    ell(23, 12, hz, 5.5f, 3.5f, 3.5f, M_BODY);
    back(23, hz + 3.5f, 3.5f, 5.5f);
    ell(24, 12, hz - 1.5f, 4, 3, 2, M_BELLY);
    cap(29, 12, hz + 2, 31, 12, hz + 5, 2.2f, 2, M_BODY);
    float hx = 33, hzz = hz + 6, bl = (s->f & F_LONG_SNOUT) ? 6 : (s->f & F_FILTER_JAW) ? 12 : s->head > 0 ? 4 : 9;
    ell(hx, 12, hzz, 2.8f, 2.2f, 2.4f, M_BODY);
    cap(hx + 1.5f, 12, hzz - 0.5f, hx + 1.5f + bl, 12, hzz - (s->f & F_FILTER_JAW ? -2 : 1.5f), 1.5f, 0.5f, M_CLAW);
    if (s->f & F_FILTER_JAW) for (int i = 0; i < 6; i++) spike(hx + 3 + i * 1.6f, 12, hzz - 1 + i * 0.3f, 0, 0, -1.6f, 0.4f, M_CLAW);
    eyes(hx + 0.5f, hzz + 0.8f, 1.7f);
    if (s->f & F_CREST_FAN) sail(hx - 3, hx + 5, hzz + 1.5f, hzz + 1, 7, 12, 1, M_FEAT);
    wing_sheet(27, 18, 3, 12, hz + 1, hz + 12, M_FEAT); /* 两片翼膜，往外高高扬起：侧面看也看得见 */
    cap(27, 9, hz + 1, 25.5f, 0, hz + 12, 0.9f, 0.6f, M_ACCENT); /* 前缘的翼骨 */
    cap(27, 15, hz + 1, 25.5f, 24, hz + 12, 0.9f, 0.6f, M_ACCENT);
    cap(18, 12, hz, 12 - s->tail * 3, 12, hz - 1, 1, 0.5f, M_BODY);
    if (s->tail > 0) ell(12 - s->tail * 3, 12, hz - 1, 1, 0.5f, 1.5f, M_FEAT);
    leg(21, 10, hz - 3, 1.3f, hz, 1);
    leg(21, 14, hz - 3, 1.3f, hz, 1);
    if (s->f & F_FEATHERS) ell(23, 12, hz + 1.5f, 4.5f, 3.6f, 2.5f, M_ACCENT);
}

/* 镰刀龙一类：直着站、肚子大、长脖子小脑袋 */
static void build_theriz(const shape *s)
{
    float hz = 16;
    ell(24, 12, hz + 2, 7.5f, 6, 8, M_BODY);
    back(24, hz + 10, 6, 7.5f);
    ell(25.5f, 12, hz - 1, 6, 5, 5, M_BELLY);
    cap(18, 12, hz, 6, 12, hz - 2, 4, 1, M_BODY);
    cap(28, 12, hz + 7, 31 + s->neck, 12, hz + 15 + s->neck, 3, 2.2f, M_BODY);
    float hx = 32.5f + s->neck, hzz = hz + 16 + s->neck;
    ell(hx, 12, hzz, 3, 2.4f, 2.5f, M_BODY);
    cap(hx + 1.5f, 12, hzz - 0.5f, hx + 4, 12, hzz - 1.5f, 1.6f, 1, M_CLAW);
    eyes(hx + 0.5f, hzz + 0.8f, 1.8f);
    leg(22, 8.5f, hz - 1, 2.7f, hz, 1);
    leg(22, 15.5f, hz - 1, 2.7f, hz, 1);
    float al = (s->f & F_BIG_CLAW) ? 8 : 4;
    cap(29, 8.5f, hz + 5, 32, 7.5f, hz + 5 - al, 1.3f, 1, M_BODY);
    cap(29, 15.5f, hz + 5, 32, 16.5f, hz + 5 - al, 1.3f, 1, M_BODY);
    if (s->f & F_BIG_CLAW) { spike(32, 7.5f, hz + 5 - al, 3, 0, -3, 0.8f, M_CLAW); spike(32, 16.5f, hz + 5 - al, 3, 0, -3, 0.8f, M_CLAW); }
    if (s->f & F_FEATHERS) for (int i = 0; i < 6; i++) spike(20 + i * 1.5f, 12, hz + 9 - i * 0.5f, -1.5f, 0, 2, 1.2f, M_FEAT);
    if (s->f & F_HUMP) sail(18, 30, hz + 8, hz + 9, 8, 12, 2.5f, M_FEAT);
}

/* 角龙：四条腿、大脑袋、后面一块颈盾 */
static void build_cera(const shape *s)
{
    (void)s;
    float hz = 12;
    ell(22, 12, hz, 10, 6.5f, 6.5f, M_BODY);
    back(22, hz + 6.5f, 6.5f, 10);
    ell(22, 12, hz - 3, 8, 5.5f, 3, M_BELLY);
    cap(13, 12, hz, 3, 12, hz - 2, 4, 1, M_BODY);
    float hx = 35, hzz = hz + 3;
    ell(hx, 12, hzz, 5, 4, 4, M_BODY);
    cap(hx + 3, 12, hzz - 1, hx + 7, 12, hzz - 3, 2.5f, 1.2f, M_CLAW); /* 鹦鹉嘴 */
    eyes(hx + 2, hzz + 1, 3);
    for (int z = 0; z < 9; z++) /* 颈盾：竖着的半圆片，朝后斜 */
        for (int y = -7; y <= 7; y++)
            if (y * y + (z - 1) * (z - 1) * 1.2f < 60) ell(hx - 3 - z * 0.35f, 12 + y, hzz + 2 + z, 0.8f, 0.7f, 0.7f, M_FEAT);
    leg(16, 7.5f, hz - 2, 2.6f, hz, 0);
    leg(16, 16.5f, hz - 2, 2.6f, hz, 0);
    leg(28, 7.5f, hz - 2, 2.4f, hz, 0);
    leg(28, 16.5f, hz - 2, 2.4f, hz, 0);
}

/* 帆背龙：四脚趴地、背上一面大帆 */
static void build_sailquad(const shape *s)
{
    (void)s;
    float hz = 9;
    ell(23, 12, hz, 11, 6, 5, M_BODY);
    back(23, hz + 5, 6, 11);
    ell(23, 12, hz - 2, 8.5f, 5, 2.5f, M_BELLY);
    cap(13, 12, hz, 0, 12, hz - 3, 3.5f, 0.8f, M_BODY);
    ell(37, 12, hz + 1, 4, 3, 3, M_BODY);
    cap(39, 12, hz, 42, 12, hz - 0.5f, 2, 1.5f, M_BODY);
    eyes(38.5f, hz + 2, 2.2f);
    leg(16, 6.5f, hz - 1, 2, hz, 0);
    leg(16, 17.5f, hz - 1, 2, hz, 0);
    leg(30, 6.5f, hz - 1, 2, hz, 0);
    leg(30, 17.5f, hz - 1, 2, hz, 0);
    sail(13, 33, hz + 3, hz + 3, 16, 12, 1.6f, M_FEAT);
    for (int i = 0; i < 7; i++) cap(14 + i * 3, 12, hz + 3, 14 + i * 3, 12, hz + 3 + 15 * sinf(3.14159f * (0.15f + 0.85f * i / 6.5f)), 0.6f, 0.5f, M_ACCENT);
}

/* 装饰（编号见 core/data/dex.c 的 DF_DECOS）：照搭的时候记下的头、背放 */
static void build_deco(int deco)
{
    /* 脖子根：身子前头和头之间，偏身子那头 */
    float nx = BX + BR * 0.8f + (HX - BX - BR * 0.8f) * 0.3f, nz = BZ - 2 + (HZ - BZ) * 0.3f;
    float hr = HW * 1.3f; /* 头大概多大 */
    switch (deco) {
    case 5: /* 铜皮护甲：背上一整块弧形甲片，三颗铆钉 */
        for (float x = BX - BR * 0.6f; x <= BX + BR * 0.5f; x += 0.5f)
            for (float y = -BW - 0.5f; y <= BW + 0.5f; y += 0.5f) {
                float zz = BZ + 0.6f - (y * y) / (BW * BW) * 3.5f;
                put((int)TX(x), (int)TY(12 + y), (int)TZ(zz), M_DECO);
                put((int)TX(x), (int)TY(12 + y), (int)TZ(zz - 1), M_DECO);
            }
        for (int i = -1; i <= 1; i++) ell(BX + i * BR * 0.35f, 12, BZ + 1.3f, 0.8f, 0.8f, 0.8f, M_GOLD);
        break;
    case 1: /* 红领巾：脖子一圈，前面垂一个角 */
        cap(nx - 0.5f, 12, nz, nx + 0.5f, 12, nz + 0.8f, HW + 2.2f, HW + 2.2f, M_DECO2);
        cap(nx + 1, 12, nz - 1, nx + 2.5f, 12, nz - 4.5f, 2, 0.5f, M_DECO2);
        break;
    case 2: /* 牛仔帽：头顶一圈帽檐、一个帽顶 */
        for (float x = -hr - 1.5f; x <= hr + 1.5f; x += 0.5f)
            for (float y = -hr - 1.5f; y <= hr + 1.5f; y += 0.5f)
                if (x * x + y * y <= (hr + 1.5f) * (hr + 1.5f)) put((int)TX(HX - 0.5f + x), (int)TY(12 + y), (int)TZ(HZ + hr * 0.8f), M_LEATHER);
        ell(HX - 0.5f, 12, HZ + hr * 0.8f + 1.8f, hr * 0.7f, hr * 0.7f, 2, M_LEATHER);
        cap(HX - 0.5f - hr * 0.7f, 12, HZ + hr * 0.8f + 0.8f, HX - 0.5f + hr * 0.7f, 12, HZ + hr * 0.8f + 0.8f, hr * 0.72f, hr * 0.72f, M_DECO2);
        break;
    case 3: /* 铃铛项圈：皮项圈，前面挂个金铃 */
        cap(nx - 0.4f, 12, nz, nx + 0.4f, 12, nz + 0.6f, HW + 2, HW + 2, M_LEATHER);
        ell(nx + 2.2f, 12, nz - 2.5f, 1.6f, 1.6f, 1.8f, M_GOLD);
        break;
    case 4: /* 皮鞍：背上一块鞍、两边垂着脚蹬 */
        for (float x = BX - 3.5f; x <= BX + 3.5f; x += 0.5f)
            for (float y = -BW * 0.75f; y <= BW * 0.75f; y += 0.5f) {
                float zz = BZ + 0.7f - (y * y) / (BW * BW) * 2.5f + ((x < BX - 2.5f || x > BX + 2.5f) ? 1 : 0);
                put((int)TX(x), (int)TY(12 + y), (int)TZ(zz), M_LEATHER);
                put((int)TX(x), (int)TY(12 + y), (int)TZ(zz - 1), M_LEATHER);
            }
        cap(BX, 12 - BW, BZ - 2, BX, 12 - BW - 0.8f, BZ - 7, 0.5f, 0.5f, M_LEATHER);
        cap(BX, 12 + BW, BZ - 2, BX, 12 + BW + 0.8f, BZ - 7, 0.5f, 0.5f, M_LEATHER);
        ell(BX, 12 - BW - 1, BZ - 7.5f, 1, 0.8f, 0.6f, M_GOLD);
        ell(BX, 12 + BW + 1, BZ - 7.5f, 1, 0.8f, 0.6f, M_GOLD);
        break;
    case 6: /* 骨角头盔：头顶扣个盔，两边往上弯的角 */
        ell(HX - 0.5f, 12, HZ + hr * 0.45f, hr * 0.95f, hr * 0.95f, hr * 0.6f, M_DECO);
        cap(HX - 0.5f, 12 - hr * 0.8f, HZ + hr * 0.5f, HX - 1.5f, 12 - hr - 3, HZ + hr + 3, 1.2f, 0.4f, M_CLAW);
        cap(HX - 0.5f, 12 + hr * 0.8f, HZ + hr * 0.5f, HX - 1.5f, 12 + hr + 3, HZ + hr + 3, 1.2f, 0.4f, M_CLAW);
        break;
    default: break;
    }
}

/* 每只自己的花纹：按编号定是素的、横纹还是斑点（只画在背上半身） */
static void markings(uint32_t seed)
{
    uint32_t h = seed * 2654435761u;
    int kind = (int)(h >> 29) % 3, phase = (int)(h >> 8) & 7, step = 3 + (int)((h >> 12) & 1);
    if (!kind) return;
    for (int z = 0; z < VOX_Z; z++)
        for (int y = 0; y < VOX_Y; y++)
            for (int x = 0; x < VOX_X; x++) {
                if (B->v[z][y][x] != M_BODY || z < TZ(BZ) - 4 * K) continue;
                int on;
                if (kind == 1) on = (x + phase) / step % 2 == 0; /* 横纹 */
                else { /* 斑点 */
                    uint32_t q = ((uint32_t)(x / 2) * 73856093u) ^ ((uint32_t)(y / 2) * 19349663u) ^ ((uint32_t)(z / 2) * 83492791u) ^ h;
                    on = (q >> 7) % 7 == 0;
                }
                if (on) B->v[z][y][x] = M_ACCENT;
            }
}

/* ---------- 颜色 ---------- */

static int lum(uint16_t c) { return (c >> 11) * 2 * 3 + ((c >> 5) & 63) * 6 + (c & 31) * 2; }
static int sat(uint16_t c)
{
    int r = (c >> 11) * 2, g = (c >> 5) & 63, b = (c & 31) * 2;
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    return mx - mn;
}
static uint16_t scale(uint16_t c, int k) /* k/256 */
{
    int r = (c >> 11) * k / 256, g = ((c >> 5) & 63) * k / 256, b = (c & 31) * k / 256;
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static uint16_t toward(uint16_t a, uint16_t b, int k)
{
    int r = (a >> 11) + (((b >> 11) - (a >> 11)) * k >> 8), g = ((a >> 5) & 63) + ((((b >> 5) & 63) - ((a >> 5) & 63)) * k >> 8);
    int bl = (a & 31) + (((b & 31) - (a & 31)) * k >> 8);
    return (uint16_t)((r << 11) | (g << 5) | bl);
}
static uint16_t hue_shift(uint16_t c) /* 异色：红→绿→蓝→红，跟图鉴里一样 */
{
    int r = c >> 11, g = (c >> 5) & 63, b = c & 31;
    return (uint16_t)((b << 11) | ((r * 2) << 5) | (g >> 1));
}

/* 从 2D 图里数颜色：身体（最多的）、肚皮（最亮的几种之一）、深色（最暗但不是描边）、冠帆（最艳的） */
static void colors_of(int sp, uint16_t out[4])
{
    static const df_img *const SH[3] = {&img_dinos_dinos_early, &img_dinos_dinos_wild, &img_dinos_dinos_legends};
    const df_species *s = &DF_SPECIES[sp];
    const df_img *im = SH[s->sheet % 3];
    uint16_t cnt[256];
    memset(cnt, 0, sizeof cnt);
    for (int j = 0; j < 56; j++) /* 底下 8 行是影子，不数 */
        for (int i = 0; i < 64; i++) {
            int k = im->px[(s->row * 64 + j) * im->w + s->col * 64 + i];
            if (im->alpha && im->alpha[k] < 128) continue;
            cnt[k]++;
        }
    int top[8], nt = 0;
    for (int n = 0; n < 8; n++) {
        int best = -1;
        for (int k = 0; k < 256; k++) {
            int used = 0;
            for (int q = 0; q < nt; q++) used |= top[q] == k;
            if (!used && cnt[k] > 6 && (best < 0 || cnt[k] > cnt[best])) best = k;
        }
        if (best < 0) break;
        top[nt++] = best;
    }
    uint16_t body = nt ? im->pal[top[0]] : DF_RGB(160, 120, 80);
    if (nt && lum(body) < 120 && nt > 1) body = im->pal[top[1]]; /* 最多的是描边：换下一个 */
    uint16_t belly = body, dark = scale(body, 150), feat = body;
    int bl = lum(body), dl = 9999, fs = -1;
    for (int q = 0; q < nt; q++) {
        uint16_t c = im->pal[top[q]];
        int L = lum(c);
        if (L > bl + 40) { bl = L; belly = c; }
        if (L > 110 && L < lum(body) - 30 && L < dl) { dl = L; dark = c; }
        if (sat(c) > fs && c != body && (abs(L - lum(body)) > 20 || sat(c) > sat(body) + 10)) { fs = sat(c); feat = c; }
    }
    if (feat == body) feat = toward(body, DF_RGB(230, 120, 60), 140);
    out[0] = body; out[1] = belly; out[2] = dark; out[3] = feat;
}

static void make_palette(int sp, int shiny)
{
    uint16_t c[M_N];
    uint16_t base[4];
    colors_of(sp, base);
    c[M_BODY] = base[0]; c[M_BELLY] = base[1]; c[M_ACCENT] = base[2]; c[M_FEAT] = base[3];
    c[M_EYE] = DF_RGB(24, 16, 18);
    c[M_CLAW] = DF_RGB(236, 222, 190);
    c[M_DECO] = DF_RGB(196, 120, 60);  /* 铜 */
    c[M_DECO2] = DF_RGB(200, 52, 44);  /* 红布 */
    c[M_LEATHER] = DF_RGB(120, 72, 40); /* 皮 */
    c[M_GOLD] = DF_RGB(240, 196, 64);  /* 金 */
    if (shiny) for (int m = M_BODY; m <= M_FEAT; m++) c[m] = hue_shift(c[m]);
    B->pal[0] = 0;
    for (int m = 1; m < M_N; m++) {
        B->pal[(m - 1) * 4 + 1] = scale(c[m], 150);                       /* 暗：肚子底下 */
        B->pal[(m - 1) * 4 + 2] = scale(c[m], 205);                       /* 侧面偏暗 */
        B->pal[(m - 1) * 4 + 3] = c[m];                                    /* 侧面 */
        B->pal[(m - 1) * 4 + 4] = toward(c[m], DF_RGB(255, 250, 230), 70); /* 朝上露着：亮 */
    }
}

/* 把材质换成「材质 + 明暗」：朝上露着亮，朝下露着暗，侧面看左右 */
static void bake_light(void)
{
    for (int z = 0; z < VOX_Z; z++)
        for (int y = 0; y < VOX_Y; y++)
            for (int x = 0; x < VOX_X; x++) {
                int m = B->v[z][y][x];
                if (!m) continue;
                int up = z + 1 >= VOX_Z || !B->v[z + 1][y][x];
                int dn = z > 0 && !B->v[z - 1][y][x];
                int far = y == 0 || !B->v[z][y - 1][x];   /* 背对镜头那面 */
                int sh = up ? 3 : dn ? 0 : far ? 1 : 2;
                if (m == M_EYE) sh = 1;
                B->v[z][y][x] = (uint8_t)((m - 1) * 4 + sh + 1);
            }
}

int vox_build(int slot, int sp, int shiny, int deco, uint32_t seed)
{
    if (slot < 0 || slot > 1 || !MD[slot] || sp < 0 || sp >= DF_NSPECIES) return 0;
    B = MD[slot];
    memset(B->v, 0, sizeof B->v);
    const shape *s = &SHAPES[sp];
    K = s->size / 100.0f;
    switch (s->plan) {
    case P_THERO: build_thero(s); break;
    case P_HADRO: build_hadro(s); break;
    case P_SAURO: build_sauro(s); break;
    case P_ANKY: build_anky(s); break;
    case P_DOME: build_dome(s); break;
    case P_PTERO: build_ptero(s); break;
    case P_THERIZ: build_theriz(s); break;
    case P_CERA: build_cera(s); break;
    default: build_sailquad(s); break;
    }
    markings(seed);
    if (deco) build_deco(deco);
    make_palette(sp, shiny);
    bake_light();
    B->ztop = 0;
    for (int z = 0; z < VOX_Z; z++) {
        int x0 = VOX_X, x1 = -1, y0 = VOX_Y, y1 = -1;
        for (int y = 0; y < VOX_Y; y++)
            for (int x = 0; x < VOX_X; x++)
                if (B->v[z][y][x]) {
                    if (x < x0) x0 = x;
                    if (x > x1) x1 = x;
                    if (y < y0) y0 = y;
                    if (y > y1) y1 = y;
                }
        if (x1 < 0) { B->bx0[z] = 1; B->bx1[z] = 0; continue; }
        B->bx0[z] = (uint8_t)x0; B->bx1[z] = (uint8_t)x1; B->by0[z] = (uint8_t)y0; B->by1[z] = (uint8_t)y1;
        B->ztop = (uint8_t)(z + 1);
    }
    B->ready = 1;
    return 1;
}

/* ---------- 画 ---------- */

/* 镜头抬高约 27 度：每层往上错 0.9 像素，地上的深度压成 0.45（都乘 256） */
#define UPZ 230
#define SQY 115

static const int8_t SIN64[65] = { /* sin 0..90 度，64 份，×127 */
    0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, 49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78,
    81, 83, 85, 88, 90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120,
    121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127};

static int isin(int deg) /* ×127 */
{
    deg %= 360;
    if (deg < 0) deg += 360;
    int q = deg / 90, r = deg % 90, k = r * 64 / 90;
    switch (q) {
    case 0: return SIN64[k];
    case 1: return SIN64[64 - k];
    case 2: return -SIN64[k];
    default: return -SIN64[64 - k];
    }
}

static const uint8_t BAYER4[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};

void vox_draw(int slot, int cx, int base, const vox_pose *p)
{
    if (!vox_ready(slot)) return;
    const model *m = MD[slot];
    int sn = isin(p->yaw), cs = isin(p->yaw + 90);
    int zm = p->zoom ? p->zoom : 256;
    int ox = REG / 2, oy = REG - 12;           /* 区域里脚底中心在哪 */
    int rx0 = cx - ox, ry0 = base - oy;         /* 区域左上角在屏幕的位置 */
    memset(ZB, 0x80, REG * REG);
    int stretch = p->stretch ? p->stretch : 256;
    int sqy = SQY * zm / 256;                   /* 放大以后一格深度压成几像素（×256） */
    for (int z = 0; z < m->ztop; z++) {
        if (m->bx1[z] < m->bx0[z]) continue; /* 这层空的 */
        int zo = z * stretch / 256 * UPZ / 256 * zm / 256 + p->lift;  /* 这层往上错多少 */
        int zo1 = (z + 1) * stretch / 256 * UPZ / 256 * zm / 256 + p->lift;
        int thick = zo1 - zo < 1 ? 1 : zo1 - zo;                      /* 放大了一层占几行：都画上，层间不漏缝 */
        int sh = p->lean * z / 32;                                     /* 前倾：往头的方向错 */
        for (int tk = 0; tk < thick; tk++) {
            int rowc = oy - zo - tk;                                   /* 这层「中线」在区域里哪一行 */
            /* 这层有东西的那块，四个角转过去，围出屏幕上要扫的范围 */
            int xa = 1 << 30, xb = -(1 << 30), ya = 1 << 30, yb = -(1 << 30);
            for (int k = 0; k < 4; k++) {
                int dx = (k & 1 ? m->bx1[z] + 1 : m->bx0[z]) - 24 + sh, dy = (k & 2 ? m->by1[z] + 1 : m->by0[z]) - 12;
                int X = (dx * cs - dy * sn) / 127 * zm / 256, Y = (dx * sn + dy * cs) / 127;
                int r = rowc + Y * sqy / 256;
                if (X < xa) xa = X;
                if (X > xb) xb = X;
                if (r < ya) ya = r;
                if (r > yb) yb = r;
            }
            for (int ry = ya - 2; ry <= yb + 2; ry++) {
                if (ry < 0 || ry >= REG) continue;
                for (int rx = ox + xa - 3; rx <= ox + xb + 3; rx++) {
                    if (rx < 0 || rx >= REG) continue;
                    int X = (rx - ox) * 256 / zm;
                    /* 一行像素在地上管 256/sqy 格深：从近到远试三下，取最近的那格 */
                    for (int sb = 2; sb >= 0; sb--) {
                        int Y2 = ((ry - rowc) * 3 + (sb - 1)) * 256 / (sqy * 3); /* 地上的深度（朝镜头为正） */
                        int dx = (cs * X + sn * Y2) / 127, dy = (-sn * X + cs * Y2) / 127;
                        int vx = 24 + dx - sh, vy = 12 + dy;
                        if (vx < 0 || vy < 0 || vx >= VOX_X || vy >= VOX_Y) continue;
                        int v = m->v[z][vy][vx];
                        if (!v) continue;
                        int d = Y2 * 2 + z; /* 深度：越大越近 */
                        if (d > 127) d = 127;
                        if (d < -127) d = -127;
                        int i = ry * REG + rx;
                        if (ZB[i] == (int8_t)0x80 || d >= ZB[i]) { ZB[i] = (int8_t)d; CB[i] = m->pal[v]; }
                        break;
                    }
                }
            }
        }
    }
    /* 往屏幕上贴：描边、闪色、透明 */
    uint16_t ink = DF_RGB(34, 20, 16);
    for (int ry = 0; ry < REG; ry++) {
        int sy = ry0 + ry;
        if (sy < 0 || sy >= DF_H) continue;
        for (int rx = 0; rx < REG; rx++) {
            int sx = rx0 + rx;
            if (sx < 0 || sx >= DF_W) continue;
            int i = ry * REG + rx;
            if (p->alpha < 255 && BAYER4[(sy & 3) * 4 + (sx & 3)] * 16 >= p->alpha) continue;
            if (ZB[i] == (int8_t)0x80) {
                int edge = (rx > 0 && ZB[i - 1] != (int8_t)0x80) || (rx < REG - 1 && ZB[i + 1] != (int8_t)0x80) ||
                           (ry > 0 && ZB[i - REG] != (int8_t)0x80) || (ry < REG - 1 && ZB[i + REG] != (int8_t)0x80);
                if (edge) gfx_rect(sx, sy, 1, 1, p->flash > 160 ? p->tint : ink);
                continue;
            }
            uint16_t c = CB[i];
            if (p->flash) c = toward(c, p->tint, p->flash);
            gfx_rect(sx, sy, 1, 1, c);
        }
    }
}

#ifdef VOX_DEBUG
#include <stdio.h>
void vox_debug_dump(int slot)
{
    const model *m = MD[slot];
    int cnt[M_N] = {0};
    for (int z = 0; z < VOX_Z; z++) for (int y = 0; y < VOX_Y; y++) for (int x = 0; x < VOX_X; x++) if (m->v[z][y][x]) cnt[(m->v[z][y][x] - 1) / 4 + 1]++;
    for (int k = 1; k < M_N; k++) printf("mat %d: %d\n", k, cnt[k]);
    printf("ztop %d\n", m->ztop);
    for (int y = 0; y < VOX_Y; y++) { for (int x = 0; x < VOX_X; x++) { int c = 0; for (int z = 0; z < VOX_Z; z++) if (m->v[z][y][x]) c = (m->v[z][y][x] - 1) / 4 + 1; putchar(c ? '0' + c : '.'); } putchar('\n'); }
}
#endif
