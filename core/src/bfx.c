/* 对战特效和打击感，见 df_bfx.h。粒子用定长池子（不分配内存），坐标乘 16 存。 */
#include "df_bfx.h"
#include "df_core.h"
#include "df_dinos.h"
#include "df_gfx.h"
#include "df_text.h"
#include <stdio.h>
#include <string.h>

/* 两边恐龙的位置（跟 bscene.c 对上）：脚底中心、身子中间 */
#define FOE_X 176
#define FOE_Y 64
#define PL_X 62
#define PL_Y 104
static int cx_of(int side) { return side ? FOE_X : PL_X; }
static int cy_of(int side) { return side ? FOE_Y - 20 : PL_Y - 26; }

enum { K_DOT, K_SPARK, K_RING, K_GLOW, K_SLASH, K_ROCK, K_ARROW, K_PLUS, K_STAR, K_ZZZ, K_RAY, K_PUFF };
typedef struct {
    int32_t x, y, vx, vy;    /* ×16 */
    int16_t ay;              /* 重力 ×16 每秒 */
    int16_t life, max;       /* 毫秒 */
    int16_t delay;           /* 过多久才出现 */
    uint16_t c;
    uint8_t kind, size, back; /* back：画在恐龙后面 */
    int16_t a;               /* 角度、半径之类各用各的 */
} part;

#define NP 160
static part P[NP];

/* 飞过去的东西（火球、泥团）：从 a 飞到 b，沿路撒尾巴 */
typedef struct { int on, type, from; int32_t t, dur, delay; } shot;
static shot SH;

/* 雷：从天上劈下来的折线 */
static struct { int on; int32_t t, delay; int x, y; uint32_t seed; } BOLT;

static int32_t hitstop, shake_t, shake_amp, flash_t;
static uint16_t flash_c;
static uint32_t rng = 12345;
static int rnd(int n) { rng = rng * 1103515245u + 12345u; return n > 0 ? (int)((rng >> 16) % (uint32_t)n) : 0; }

/* 跳出来的数字 */
typedef struct { int on, side, crit; int32_t t; char s[12]; uint16_t c; } num;
static num NUMS[4];
static int last_crit;

void fx_reset(void)
{
    memset(P, 0, sizeof P);
    memset(&SH, 0, sizeof SH);
    memset(&BOLT, 0, sizeof BOLT);
    memset(NUMS, 0, sizeof NUMS);
    hitstop = shake_t = shake_amp = flash_t = 0;
}

static part *spawn(int kind, int x, int y, int vx, int vy, int life, uint16_t c)
{
    for (int i = 0; i < NP; i++)
        if (P[i].life <= 0) {
            part *p = &P[i];
            memset(p, 0, sizeof *p);
            p->kind = (uint8_t)kind;
            p->x = x * 16; p->y = y * 16; p->vx = vx; p->vy = vy;
            p->life = p->max = (int16_t)life;
            p->c = c;
            p->size = 2;
            return p;
        }
    return NULL;
}

static void shake(int amp, int ms) { if (amp > shake_amp || shake_t <= 0) { shake_amp = amp; shake_t = ms; } }
static void flash(uint16_t c, int ms) { flash_c = c; flash_t = ms; }

/* 一把火花：从 (x,y) 往四周溅 */
static void sparks(int x, int y, int n, uint16_t c, int speed, int delay)
{
    for (int i = 0; i < n; i++) {
        int a = rnd(360), v = speed / 2 + rnd(speed);
        int s = (int)(((a % 180) < 90 ? (a % 90) : 90 - (a % 90)) * 16 / 90); /* 粗略的 sin，0..16 */
        int cc = 16 - s;
        int vx = (a < 90 || a >= 270 ? cc : -cc) * v, vy = (a < 180 ? -s : s) * v;
        part *p = spawn(K_SPARK, x, y, vx, vy, 220 + rnd(160), c);
        if (p) { p->ay = 200 * 16; p->delay = (int16_t)delay; }
    }
}

static void ring(int x, int y, uint16_t c, int life, int delay, int r1)
{
    part *p = spawn(K_RING, x, y, 0, 0, life, c);
    if (p) { p->delay = (int16_t)delay; p->a = (int16_t)r1; }
}

static void puffs(int x, int y, int n, uint16_t c, int spread, int delay, int back)
{
    for (int i = 0; i < n; i++) {
        part *p = spawn(K_PUFF, x + rnd(spread * 2 + 1) - spread, y - rnd(4), (rnd(41) - 20) * 16, -(rnd(20) + 5) * 16, 380 + rnd(200), c);
        if (p) { p->delay = (int16_t)delay; p->size = (uint8_t)(3 + rnd(3)); p->back = (uint8_t)back; }
    }
}

/* ---------- 出招：每个系一套 ---------- */

void fx_attack(int side, int type, uint32_t dur)
{
    int t = !side, x0 = cx_of(side), y0 = cy_of(side) - 4, x1 = cx_of(t), y1 = cy_of(t);
    int impact = (int)dur * 55 / 100; /* 扑击类在动作这个点打到 */
    switch (type) {
    case DF_TYPE_THUNDER: /* 雷：蓄一下，从天上劈下来，满屏一亮 */
        for (int i = 0; i < 10; i++) {
            part *p = spawn(K_SPARK, x0 + rnd(21) - 10, y0 + rnd(11), (rnd(21) - 10) * 16, -(20 + rnd(30)) * 16, 260, DF_RGB(255, 240, 120));
            if (p) p->delay = (int16_t)rnd(200);
        }
        BOLT.on = 1; BOLT.t = 0; BOLT.delay = (int32_t)dur * 6 / 10; BOLT.x = x1; BOLT.y = y1; BOLT.seed = rng;
        break;
    case DF_TYPE_WILDFIRE: /* 火球飞过去，一路掉火星 */
    case DF_TYPE_MUDSLIDE: /* 泥团抛过去 */
        SH.on = 1; SH.type = type; SH.from = side; SH.t = 0; SH.delay = (int32_t)dur * 25 / 100; SH.dur = (int32_t)dur * 75 / 100;
        break;
    case DF_TYPE_ROCKFALL: /* 石头从天上砸到对方头上，弹一下 */
        for (int i = 0; i < 5; i++) {
            part *p = spawn(K_ROCK, x1 + rnd(31) - 15, -10 - rnd(20), (rnd(11) - 5) * 16, 120 * 16, 900, i & 1 ? DF_RGB(120, 100, 84) : DF_RGB(150, 128, 104));
            if (p) { p->ay = 900 * 16; p->delay = (int16_t)(dur * 3 / 10 + i * 60); p->size = (uint8_t)(6 + rnd(4)); p->a = (int16_t)(y1 + 14); }
        }
        break;
    case DF_TYPE_SANDSTORM: /* 一股沙从出招的身边卷起来、打着旋扫过对方 */
        for (int i = 0; i < 70; i++) {
            int sx = x0 + rnd(21) - 10, sy = y0 - 10 + rnd(24), T = 300 + rnd(120);
            int ty = y1 - 20 + rnd(36);
            part *p = spawn(K_DOT, sx, sy, (x1 - sx) * 16 * 1000 / T, (ty - sy) * 16 * 1000 / T, T + 260, rnd(3) ? DF_RGB(214, 180, 120) : DF_RGB(176, 140, 90));
            if (p) { p->delay = (int16_t)(dur / 5 + rnd(dur / 4)); p->size = (uint8_t)(2 + rnd(2)); p->a = (int16_t)(1 + rnd(359)); }
        }
        break;
    case DF_TYPE_SCORCH: /* 一束热浪照过去 */
        for (int i = 0; i < 7; i++) {
            part *p = spawn(K_RAY, x0, y0, 0, 0, 420, DF_RGB(255, 170, 70));
            if (p) { p->delay = (int16_t)(dur * 3 / 10 + i * 30); p->a = (int16_t)(i * 3 - 9); }
        }
        break;
    case DF_TYPE_ROAR: /* 一圈圈声浪从嘴边往对面推，越走越大 */
        for (int i = 0; i < 4; i++) {
            int sx = x0 + (side ? -14 : 14), sy = y0 - 8, life = 460;
            part *p = spawn(K_RING, sx, sy, (x1 - sx) * 16 * 1000 / life, (y1 - sy) * 16 * 1000 / life, life, DF_RGB(255, 240, 210));
            if (p) { p->delay = (int16_t)(dur / 5 + i * 80); p->a = 20; p->size = 3; }
        }
        break;
    case DF_TYPE_CRASH: /* 冲撞：脚下扬起尘土，打到时一圈冲击波 */
        puffs(x0, side ? FOE_Y : PL_Y, 6, DF_RGB(200, 170, 130), 12, (int)dur / 5, 1);
        ring(x1, y1, DF_RGB(255, 250, 230), 300, impact, 30);
        break;
    case DF_TYPE_CARE: break; /* 调息系不打人 */
    case DF_TYPE_STRIKE: default: { /* 搏击：对方身上三道爪痕 */
        for (int i = 0; i < 3; i++) {
            part *p = spawn(K_SLASH, x1 - 10 + i * 8, y1 - 4 + i * 2, 0, 0, 260, DF_RGB(255, 255, 255));
            if (p) { p->delay = (int16_t)(impact + i * 35); p->a = (int16_t)(side ? 1 : 0); }
        }
        break;
    }
    }
}

/* 打中：顿帧、震屏、火花、一闪 */
void fx_hit(int side, int crit, int mult)
{
    int x = cx_of(side), y = cy_of(side);
    last_crit = crit;
    hitstop = crit ? 130 : mult > 100 ? 95 : 65;
    shake(crit ? 5 : mult > 100 ? 4 : 2, crit ? 380 : 260);
    sparks(x, y, crit ? 18 : 11, DF_RGB(255, 250, 220), 70, 0);
    sparks(x, y, crit ? 8 : 4, DF_RGB(255, 200, 90), 50, 0);
    ring(x, y, DF_RGB(255, 255, 255), 220, 0, crit ? 30 : 22);
    if (crit) flash(DF_RGB(255, 255, 255), 90);
}

void fx_hp(int side, int from, int to)
{
    if (from == to) return;
    num *n = &NUMS[0];
    for (int i = 0; i < 4; i++) if (!NUMS[i].on) { n = &NUMS[i]; break; }
    n->on = 1; n->side = side; n->t = 0;
    n->crit = to < from && last_crit;
    if (to < from) { snprintf(n->s, sizeof n->s, "-%d", from - to); n->c = n->crit ? DF_RGB(255, 220, 80) : DF_RGB(255, 250, 240); }
    else { snprintf(n->s, sizeof n->s, "+%d", to - from); n->c = DF_RGB(140, 240, 140); }
    last_crit = 0;
}

void fx_guard(int side, int blocked)
{
    int x = cx_of(side), y = cy_of(side);
    for (int i = 0; i < 3; i++) ring(x, y, DF_RGB(140, 200, 255), 360, i * 70, 26 + i * 3);
    if (blocked) { /* 挡住了：火花往外弹，叮一下 */
        sparks(x + (side ? -16 : 16), y, 12, DF_RGB(200, 230, 255), 60, 120);
        shake(2, 150);
        hitstop = 60;
    }
}

void fx_heal(int side)
{
    int x = cx_of(side), y = cy_of(side);
    for (int i = 0; i < 9; i++) {
        part *p = spawn(K_PLUS, x - 16 + rnd(33), y + 10 - rnd(10), 0, -(25 + rnd(20)) * 16, 700, DF_RGB(130, 230, 130));
        if (p) p->delay = (int16_t)rnd(300);
    }
}

void fx_gather(int side)
{
    int x = cx_of(side), y = cy_of(side);
    for (int i = 0; i < 12; i++) { /* 金色的小光点往身上聚 */
        int a = rnd(2) ? 1 : -1, b = rnd(2) ? 1 : -1;
        part *p = spawn(K_STAR, x + a * (18 + rnd(10)), y + b * (10 + rnd(8)), -a * (40 + rnd(20)) * 16, -b * (25 + rnd(10)) * 16, 500, DF_RGB(255, 220, 100));
        if (p) p->delay = (int16_t)rnd(250);
    }
}

void fx_stat(int side, int up)
{
    int x = cx_of(side), y = cy_of(side);
    for (int i = 0; i < 6; i++) {
        part *p = spawn(K_ARROW, x - 18 + i * 7, y + (up ? 14 : -16), 0, (up ? -40 : 40) * 16, 600, up ? DF_RGB(255, 210, 90) : DF_RGB(110, 150, 230));
        if (p) { p->delay = (int16_t)(i * 50); p->a = (int16_t)up; }
    }
}

void fx_status(int side, int status)
{
    int x = cx_of(side), y = cy_of(side) - 18;
    if (status == DF_STATUS_DROWSE) {
        for (int i = 0; i < 3; i++) {
            part *p = spawn(K_ZZZ, x + 6 + i * 5, y - i * 6, 12 * 16, -14 * 16, 900, DF_RGB(200, 210, 255));
            if (p) p->delay = (int16_t)(i * 180);
        }
    } else { /* 受惊：头上转圈的小星星 */
        for (int i = 0; i < 4; i++) {
            part *p = spawn(K_STAR, x, y, 0, 0, 900, DF_RGB(255, 236, 120));
            if (p) { p->a = (int16_t)(i * 90); p->kind = K_STAR; p->ay = -1; } /* ay=-1：绕头转 */
        }
    }
}

void fx_faint(int side) { puffs(cx_of(side), side ? FOE_Y : PL_Y, 10, DF_RGB(190, 170, 150), 18, 200, 0); }

void fx_land(int side)
{
    int y = side ? FOE_Y : PL_Y;
    puffs(cx_of(side), y, 8, DF_RGB(210, 186, 150), 20, 0, 1);
    shake(side ? 1 : 2, 160);
}

void fx_burst(int side, uint16_t c)
{
    int x = cx_of(side), y = cy_of(side);
    for (int i = 0; i < 12; i++) {
        part *p = spawn(K_RAY, x, y, 0, 0, 500, c);
        if (p) { p->a = (int16_t)(i * 30); p->size = 1; } /* size 1：放射一圈 */
    }
    ring(x, y, c, 400, 0, 34);
    flash(c, 80);
}

/* ---------- 每帧 ---------- */

int fx_update(uint32_t dt)
{
    if (hitstop > 0) { hitstop -= (int32_t)dt; return 1; } /* 顿帧：什么都停住 */
    if (shake_t > 0) shake_t -= (int32_t)dt;
    if (flash_t > 0) flash_t -= (int32_t)dt;
    for (int i = 0; i < NP; i++) {
        part *p = &P[i];
        if (p->life <= 0) continue;
        if (p->delay > 0) { p->delay -= (int16_t)dt; continue; }
        p->life -= (int16_t)dt;
        if (p->kind == K_STAR && p->ay == -1) { p->a = (int16_t)(p->a + (int)dt * 360 / 700); continue; }
        p->vy += p->ay * (int32_t)dt / 1000;
        p->x += p->vx * (int32_t)dt / 1000;
        p->y += p->vy * (int32_t)dt / 1000;
        if (p->kind == K_ROCK && p->y / 16 >= p->a && p->vy > 0) { /* 砸到：弹一下、扬尘、震 */
            p->y = p->a * 16;
            p->vy = -p->vy / 3;
            p->vx = p->vx / 2;
            if (p->vy < -40 * 16) { puffs(p->x / 16, p->a, 2, DF_RGB(180, 160, 130), 4, 0, 0); shake(3, 140); }
        }
        if (p->kind == K_DOT && p->a) p->y += (((p->a + p->life) % 120 < 60) ? 1 : -1) * 40 * 16 * (int32_t)dt / 1000; /* 沙打旋：上下晃着走 */
    }
    /* 飞过去的火球、泥团 */
    if (SH.on) {
        if (SH.delay > 0) SH.delay -= (int32_t)dt;
        else {
            SH.t += (int32_t)dt;
            int k = SH.t * 256 / (SH.dur ? SH.dur : 1);
            if (k >= 256) {
                int t = !SH.from;
                if (SH.type == DF_TYPE_WILDFIRE) {
                    sparks(cx_of(t), cy_of(t), 14, DF_RGB(255, 180, 60), 60, 0);
                    puffs(cx_of(t), cy_of(t) + 6, 6, DF_RGB(120, 90, 80), 10, 0, 0);
                } else
                    sparks(cx_of(t), cy_of(t), 14, DF_RGB(120, 84, 50), 50, 0);
                SH.on = 0;
            } else {
                int s = SH.from, t = !s;
                int x = cx_of(s) + (cx_of(t) - cx_of(s)) * k / 256, y = cy_of(s) + (cy_of(t) - cy_of(s)) * k / 256 - k * (256 - k) / 1400;
                uint16_t c = SH.type == DF_TYPE_WILDFIRE ? (rnd(2) ? DF_RGB(255, 200, 70) : DF_RGB(240, 100, 40)) : DF_RGB(110, 76, 46);
                part *p = spawn(K_DOT, x + rnd(5) - 2, y + rnd(5) - 2, (rnd(21) - 10) * 16, (SH.type == DF_TYPE_WILDFIRE ? -30 : 20) * 16, 260, c);
                if (p) p->size = (uint8_t)(2 + rnd(2));
                part *g = spawn(K_GLOW, x, y, 0, 0, 40, SH.type == DF_TYPE_WILDFIRE ? DF_RGB(255, 170, 60) : DF_RGB(130, 92, 58));
                if (g) g->size = SH.type == DF_TYPE_WILDFIRE ? 8 : 6;
            }
        }
    }
    if (BOLT.on) {
        if (BOLT.delay > 0) { BOLT.delay -= (int32_t)dt; if (BOLT.delay <= 0) { flash(DF_RGB(255, 250, 200), 90); shake(3, 200); sparks(BOLT.x, BOLT.y, 12, DF_RGB(255, 240, 140), 70, 0); } }
        else if ((BOLT.t += (int32_t)dt) > 260) BOLT.on = 0;
    }
    for (int i = 0; i < 4; i++)
        if (NUMS[i].on && (NUMS[i].t += (int32_t)dt) > 900) NUMS[i].on = 0;
    return 0;
}

static void draw_part(const part *p)
{
    int x = p->x / 16, y = p->y / 16, k = p->max ? p->life * 256 / p->max : 0; /* k：还剩多少，256→0 */
    switch (p->kind) {
    case K_DOT: gfx_rect(x, y, p->size, p->size, p->c); break;
    case K_SPARK: { /* 沿速度方向的短线 */
        int dx = p->vx / 16 / 12, dy = p->vy / 16 / 12;
        for (int i = 1; i <= 4; i++) gfx_rect(x - dx * i / 4, y - dy * i / 4, 1, 1, p->c);
        gfx_rect(x, y, 2, 2, p->c); /* 头粗一点 */
        break;
    }
    case K_RING: { /* 一圈往外扩的环 */
        int r = p->a * (256 - k) / 256 + 3, al = k;
        if (p->size == 3) { r = 6 + p->a * (256 - k) / 256; al = k > 200 ? 255 : k * 255 / 200; } /* 声浪：边走边变大 */
        for (int i = 0; i < 48; i++) {
            static const int8_t CS[48] = {16, 16, 15, 14, 13, 12, 11, 9, 8, 6, 4, 2, 0, -2, -4, -6, -8, -9, -11, -12, -13, -14, -15, -16,
                                          -16, -16, -15, -14, -13, -12, -11, -9, -8, -6, -4, -2, 0, 2, 4, 6, 8, 9, 11, 12, 13, 14, 15, 16};
            int c = CS[i], s = CS[(i + 36) % 48];
            if (p->size == 3) gfx_rect_a(x + c * r * 6 / 160, y + s * r / 16, 2, 2, p->c, al); /* 声浪竖着：( ( ( */
            else gfx_rect_a(x + c * r / 16, y + s * r * 7 / 160, 2, 1, p->c, al); /* 压扁一点，像躺在地上 */
        }
        break;
    }
    case K_GLOW: gfx_glow(x, y, p->size, p->c, 220); break;
    case K_SLASH: { /* 一道斜着的爪痕，先长出来再淡掉 */
        int len = 26 * (k > 170 ? 256 - k : 86) / 86, dir = p->a ? -1 : 1, al = k > 128 ? 255 : k * 2;
        for (int i = 0; i < len; i++) {
            int w = i < 4 || i > 21 ? 1 : 3; /* 两头尖、中间粗 */
            int px = x + dir * (i - 13) - (w > 1 && dir < 0 ? 2 : 0);
            gfx_rect_a(px - 1, y - 13 + i, w + 2, 1, DF_RGB(200, 60, 40), al / 2);
            gfx_rect_a(px, y - 13 + i, w, 1, p->c, al);
        }
        break;
    }
    case K_ROCK: { /* 一块削了角的石头：深色描边、亮的顶、暗的底 */
        int z = p->size, l = x - z / 2, t = y - z;
        gfx_rect(l + 1, t - 1, z - 2, z + 2, DF_RGB(60, 46, 38));
        gfx_rect(l - 1, t + 1, z + 2, z - 2, DF_RGB(60, 46, 38));
        gfx_rect(l, t, z, z, p->c);
        gfx_rect(l + 1, t, z - 2, 2, DF_RGB(196, 178, 156));
        gfx_rect(l, t + z - 2, z, 2, DF_RGB(96, 78, 64));
        break;
    }
    case K_ARROW: { /* 往上（下）的小箭头 */
        int up = p->a, al = k > 128 ? 255 : k * 2;
        for (int i = 0; i < 4; i++) {
            int yy = up ? y + i : y - i;
            gfx_rect_a(x - i, yy, 1, 1, p->c, al);
            gfx_rect_a(x + i, yy, 1, 1, p->c, al);
        }
        gfx_rect_a(x, up ? y + 1 : y - 5, 1, 5, p->c, al);
        break;
    }
    case K_PLUS: gfx_rect_a(x - 2, y, 5, 1, p->c, k); gfx_rect_a(x, y - 2, 1, 5, p->c, k); break;
    case K_STAR: {
        int sx = x, sy = y;
        if (p->ay == -1) { /* 绕头转：椭圆 */
            int a = p->a % 360, q = a % 90, s = a < 90 ? q : a < 180 ? 90 - q : a < 270 ? -q : q - 90;
            int c2 = a < 90 ? 90 - q : a < 180 ? -q : a < 270 ? q - 90 : q;
            sx = x + c2 * 12 / 90;
            sy = y + s * 4 / 90;
        }
        gfx_rect(sx - 1, sy, 3, 1, p->c);
        gfx_rect(sx, sy - 1, 1, 3, p->c);
        break;
    }
    case K_ZZZ: gfx_text_small(x, y, "Z", p->c); break;
    case K_RAY: { /* 热浪（往对面）或放射的光 */
        if (p->size == 1) {
            static const int8_t DX[12] = {16, 14, 8, 0, -8, -14, -16, -14, -8, 0, 8, 14}, DY[12] = {0, 8, 14, 16, 14, 8, 0, -8, -14, -16, -14, -8};
            int i = p->a / 30 % 12, r0 = 10 + (256 - k) * 20 / 256;
            for (int j = 0; j < 8; j++) gfx_rect_a(x + DX[i] * (r0 + j) / 16, y + DY[i] * (r0 + j) / 16, 1, 1, p->c, k);
        } else {
            int tx = x < DF_W / 2 ? FOE_X : PL_X, ty = (x < DF_W / 2 ? FOE_Y - 20 : PL_Y - 26) + p->a;
            int prog = 256 - k; /* 光束从出招的往外伸 */
            for (int j = 0; j < 40; j++) {
                int u = j * prog / 40;
                int px = x + (tx - x) * u / 256, py = y + (ty - y) * u / 256 + ((j + (int)(p->life / 40)) & 2) - 1;
                gfx_rect_a(px, py, 2, 1, p->c, 140);
            }
        }
        break;
    }
    case K_PUFF: { /* 一团尘土：慢慢变大变淡 */
        int r = p->size + (256 - k) * 5 / 256;
        gfx_glow(x, y, r + 2, p->c, k * 3 / 4);
        break;
    }
    }
}

void fx_draw_back(void)
{
    for (int i = 0; i < NP; i++) if (P[i].life > 0 && P[i].delay <= 0 && P[i].back) draw_part(&P[i]);
}

void fx_draw_front(void)
{
    for (int i = 0; i < NP; i++) if (P[i].life > 0 && P[i].delay <= 0 && !P[i].back) draw_part(&P[i]);
    if (BOLT.on && BOLT.delay <= 0 && ((BOLT.t / 40) & 1) == 0) { /* 雷：一道折线从天上下来 */
        uint32_t s = BOLT.seed;
        int x = BOLT.x + 10, y = 0;
        while (y < BOLT.y) {
            s = s * 1103515245u + 12345u;
            int nx = BOLT.x + (int)((s >> 16) % 25) - 12, ny = y + 8 + (int)((s >> 20) % 6);
            if (ny > BOLT.y) ny = BOLT.y;
            for (int i = 0; i <= 8; i++) {
                int px = x + (nx - x) * i / 8, py = y + (ny - y) * i / 8;
                gfx_rect(px - 1, py, 3, 1, DF_RGB(255, 250, 200));
                gfx_rect(px, py, 1, 1, DF_RGB(255, 255, 255));
            }
            x = nx; y = ny;
        }
        gfx_glow(BOLT.x, BOLT.y, 26, DF_RGB(255, 240, 150), 200);
    }
    for (int i = 0; i < 4; i++) { /* 伤害数字：蹦一下再往上飘、淡掉 */
        num *n = &NUMS[i];
        if (!n->on) continue;
        int t = n->t, x = cx_of(n->side) + (n->side ? -8 : 10), y = cy_of(n->side) - 18;
        int bounce = t < 160 ? -t * 10 / 160 : t < 260 ? -10 + (t - 160) * 4 / 100 : -6 - (t - 260) * 10 / 640;
        y += bounce;
        if (t > 700 && (t / 50) & 1) continue; /* 快消失时一闪一闪 */
        int k = n->crit ? 2 : 1, w = text_width(n->s, -1) * k;
        uint16_t ink = DF_RGB(40, 20, 16);
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++)
                if (dx || dy) text_draw_big(x - w / 2 + dx, y + dy, n->s, ink, k);
        text_draw_big(x - w / 2, y, n->s, n->c, k);
    }
    if (flash_t > 0) gfx_rect_a(0, 0, DF_W, 106, flash_c, flash_t * 2 > 150 ? 150 : flash_t * 2);
}

/* 震屏：把场地那一块整块挪 (dx,dy)，挪出来的边用原来的边补 */
void fx_shake_apply(int arena_h)
{
    if (shake_t <= 0 || shake_amp <= 0) return;
    int amp = shake_amp * (shake_t > 120 ? 120 : shake_t) / 120;
    if (!amp) return;
    int dx = rnd(amp * 2 + 1) - amp, dy = rnd(amp + 1) - amp / 2;
    uint16_t *fb = gfx_fb();
    if (dy > 0) {
        for (int y = arena_h - 1; y >= dy; y--) memcpy(fb + y * DF_W, fb + (y - dy) * DF_W, DF_W * 2);
    } else if (dy < 0) {
        for (int y = 0; y < arena_h + dy; y++) memcpy(fb + y * DF_W, fb + (y - dy) * DF_W, DF_W * 2);
    }
    if (dx) for (int y = 0; y < arena_h; y++) {
        uint16_t *r = fb + y * DF_W;
        if (dx > 0) { memmove(r + dx, r, (size_t)(DF_W - dx) * 2); for (int x = 0; x < dx; x++) r[x] = r[dx]; }
        else { memmove(r, r - dx, (size_t)(DF_W + dx) * 2); for (int x = DF_W + dx; x < DF_W; x++) r[x] = r[DF_W + dx - 1]; }
    }
}
