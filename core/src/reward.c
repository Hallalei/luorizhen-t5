/* 领奖展示，见 df_reward.h */
#include "df_reward.h"
#include "df_game.h"
#include "df_dinos.h"
#include "df_gfx.h"
#include "df_text.h"
#include "df_voxel.h"
#include "assets.h"
#include <stdio.h>
#include <string.h>

enum { K_ITEM, K_BADGE, K_DINO, K_WIN };

typedef struct {
    uint8_t kind, caught, boxed;
    int16_t id, n;
    uint32_t money;
    const char *foe;
    df_dino d;
} reward;

#define QN 6
static reward Q[QN];
static int qn;          /* 排着的个数，Q[0] 是正在演的 */
static uint32_t t;      /* 这一样演了多久 */
static uint32_t seq;    /* 这一整段（暗幕起）演了多久 */
static int was_down, press_ok;
static int fired;       /* 落地、亮名这些一次性的事做过没有（按位） */
static int built = -1;  /* 3D 模型搭的是哪只 */

/* 道具在 hud_icons 里第几格（照原版 items.js 的 iconIdx） */
static const uint8_t ITEM_ICON[DF_NITEMS] = {6, 6, 11, 2, 7, 2};
#define ICON_COIN 18

#define CX 120
#define CY 60     /* 东西亮相的中心 */
#define SLOT_N 5  /* 离线版只有前五枚星章 */
#define SLOT_Y 6

static const uint16_t GOLD = DF_RGB(255, 214, 92), GOLD_D = DF_RGB(120, 70, 20), CREAM = DF_RGB(255, 244, 222);
static const uint16_t INK = DF_RGB(40, 24, 14);

/* ---------- 小工具 ---------- */

static uint32_t rng = 777;
static int rnd(int n) { rng = rng * 1103515245u + 12345u; return n > 0 ? (int)((rng >> 16) % (uint32_t)n) : 0; }

/* sin×256，Bhaskara 近似，够画 */
static int isin(int deg)
{
    deg %= 360;
    if (deg < 0) deg += 360;
    int d = deg % 180, p = d * (180 - d);
    int s = 4 * p * 256 / (40500 - p);
    return deg < 180 ? s : -s;
}
static int icos(int deg) { return isin(deg + 90); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
/* 从 a 到 b 走了 0..256 */
static int prog(int a, int b) { return t <= (uint32_t)a ? 0 : t >= (uint32_t)b ? 256 : (int)(t - a) * 256 / (b - a); }

/* ---------- 粒子：火花、星星、金币 ---------- */

typedef struct { int32_t x, y, vx, vy; int16_t life, max, g; uint16_t c; uint8_t kind; } part;
#define NP 72
static part P[NP];
static int32_t shake_t, flash_t;
static struct { int on; int x, y; int32_t t; uint16_t c; } RING[3];

static void spawn(int kind, int x, int y, int ang, int speed, int life, int g, uint16_t c)
{
    for (int i = 0; i < NP; i++) {
        if (P[i].life > 0) continue;
        part *p = &P[i];
        p->kind = (uint8_t)kind;
        p->x = x * 256, p->y = y * 256;
        p->vx = icos(ang) * speed, p->vy = -isin(ang) * speed; /* 每秒多少像素 ×256 */
        p->life = p->max = (int16_t)life;
        p->g = (int16_t)g;
        p->c = c;
        return;
    }
}
static void burst(int x, int y, int n, int speed)
{
    static const uint16_t CS[4] = {0xFFFF, DF_RGB(255, 236, 140), DF_RGB(255, 196, 70), DF_RGB(255, 150, 60)};
    for (int i = 0; i < n; i++)
        spawn(i % 3 == 0 ? 1 : 0, x, y, i * 360 / n + rnd(14), speed / 2 + rnd(speed), 380 + rnd(320), 120, CS[rnd(4)]);
}
static void ring(int x, int y, uint16_t c)
{
    for (int i = 0; i < 3; i++)
        if (!RING[i].on) { RING[i].on = 1, RING[i].x = x, RING[i].y = y, RING[i].t = 0, RING[i].c = c; return; }
}
static void land(int x, int y, int big)
{
    burst(x, y, big ? 30 : 20, big ? 120 : 90);
    ring(x, y, CREAM);
    flash_t = big ? 160 : 110;
    shake_t = big ? 260 : 160;
}

static void fx_update(uint32_t dt)
{
    for (int i = 0; i < NP; i++) {
        part *p = &P[i];
        if (p->life <= 0) continue;
        p->life = (int16_t)(p->life - (int)dt);
        p->vy += p->g * 256 * (int32_t)dt / 1000;
        p->x += p->vx * (int32_t)dt / 1000;
        p->y += p->vy * (int32_t)dt / 1000;
        if (p->kind != 2) p->vx = p->vx * 15 / 16, p->vy = p->vy * 15 / 16; /* 火花有阻力，金币没有 */
    }
    for (int i = 0; i < 3; i++)
        if (RING[i].on && (RING[i].t += (int32_t)dt) > 380) RING[i].on = 0;
    shake_t = shake_t > (int32_t)dt ? shake_t - (int32_t)dt : 0;
    flash_t = flash_t > (int32_t)dt ? flash_t - (int32_t)dt : 0;
}

static void fx_draw(int ox, int oy)
{
    for (int i = 0; i < 3; i++) {
        if (!RING[i].on) continue;
        int r = 6 + RING[i].t * 40 / 380, a = 230 - RING[i].t * 230 / 380;
        for (int k = 0; k < 360; k += 12)
            gfx_rect_a(RING[i].x + ox + icos(k) * r / 256 - 1, RING[i].y + oy + isin(k) * r / 256 - 1, 2, 2, RING[i].c, a);
    }
    for (int i = 0; i < NP; i++) {
        const part *p = &P[i];
        if (p->life <= 0) continue;
        int x = p->x / 256 + ox, y = p->y / 256 + oy, a = clampi(p->life * 400 / p->max, 0, 255);
        if (p->kind == 2) { /* 金币：小圆片，边上一圈深色 */
            gfx_rect_a(x - 2, y - 1, 5, 3, GOLD_D, a);
            gfx_rect_a(x - 1, y - 2, 3, 5, GOLD_D, a);
            gfx_rect_a(x - 1, y - 1, 3, 3, GOLD, a);
        } else if (p->kind == 1 && p->life * 2 > p->max) { /* 星星：十字，年轻的大 */
            gfx_rect_a(x - 2, y, 5, 1, p->c, a);
            gfx_rect_a(x, y - 2, 1, 5, p->c, a);
        } else
            gfx_rect_a(x - 1, y - 1, 2, 2, p->c, a);
    }
}

/* ---------- 背景：暗幕、转着的光、暖光 ---------- */

static void draw_back(int cx, int cy)
{
    int dim = seq < 220 ? (int)seq * 200 / 220 : 200;
    gfx_shade(0, 0, DF_W, DF_H, dim);
    if (seq < 120) return;
    int a0 = seq < 400 ? ((int)seq - 120) * 80 / 280 : 80;
    int rot = (int)(seq / 40 % 360);
    for (int k = 0; k < 12; k++) { /* 十二道光，越往外越宽越淡 */
        int ang = rot + k * 30;
        int c = icos(ang), s = isin(ang);
        for (int r = 20; r < 120; r += 4) {
            int w = 1 + r / 22, a = a0 * (120 - r) / 100;
            gfx_rect_a(cx + c * r / 256 - w / 2, cy + s * r / 256 - w / 2, w, w, DF_RGB(255, 220, 140), a);
        }
    }
    gfx_glow(cx, cy, 40, DF_RGB(255, 200, 110), a0 * 2);
}

/* ---------- 图 ---------- */

/* 一道斜着的高光扫过图上不透明的地方：pos 0..256 从左上扫到右下 */
static void shine(const df_img *im, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, int pos)
{
    int band = (dw + dh / 2 + 8) * pos / 256 - 4;
    for (int j = 0; j < dh; j++) {
        int y = dy + j;
        if (y < 0 || y >= DF_H) continue;
        for (int b = 0; b < 5; b++) {
            int i = band - j / 2 + b - 2;
            if (i < 0 || i >= dw || dx + i < 0 || dx + i >= DF_W) continue;
            uint8_t k = im->px[(sy + j * sh / dh) * im->w + sx + i * sw / dw];
            if (im->alpha[k] > 128) gfx_rect_a(dx + i, y, 1, 1, 0xFFFF, b == 2 ? 230 : 140);
        }
    }
}

static void name_line(int y, const char *s, int pop)
{
    int k = 2, w = text_width(s, -1) * k;
    if (w > DF_W - 8) k = 1, w = text_width(s, -1); /* 太长就不放大 */
    int x = CX - w / 2;
    uint16_t c = pop < 90 ? 0xFFFF : GOLD;
    int dy = pop < 90 ? -3 + pop * 3 / 90 : 0; /* 弹上来一点再落回 */
    text_draw_big(x + 1, y + dy + 1, s, INK, k);
    text_draw_big(x + k, y + dy + k, s, INK, k);
    text_draw_big(x, y + dy, s, c, k);
}

/* 说明：按宽折两行，每行居中，a 是淡入（0..256） */
static void desc_lines(int y, const char *s, int a)
{
    if (!s || a <= 0) return;
    int st[3], ln[3], n = text_wrap(s, 208, st, ln, 3);
    if (n > 2) n = 2;
    for (int i = 0; i < n; i++) {
        int w = text_width(s + st[i], ln[i]);
        int x = CX - w / 2, yy = y + i * 14 + (256 - a) * 6 / 256; /* 从下面滑上来 */
        text_draw_shadow(x, yy, s + st[i], ln[i], CREAM, INK, -1);
    }
}

static void caption(const char *s)
{
    int w = text_width(s, -1);
    gfx_rect_a(CX - w / 2 - 8, 4, w + 16, 16, INK, 170);
    text_draw(CX - w / 2, 5, s, -1, GOLD, -1);
}

static void hint(void)
{
    if ((seq / 400) & 1) return;
    int x = DF_W - 12, y = DF_H - 10; /* 右下角一个往下的小三角：点一下继续 */
    for (int r = 0; r < 4; r++) gfx_rect(x - 3 + r, y + r, 7 - r * 2, 1, CREAM);
}

/* ---------- 每一样怎么演 ---------- */

/* 道具：落下 → 落地 → 高光 → 名字 → 说明 */
#define IT_LAND 520
#define IT_READY 1150
static void draw_item(const reward *r, int ox, int oy)
{
    caption("获得道具");
    int sz = 48, p = prog(120, IT_LAND);
    int y = -sz + (CY + sz / 2) * p * p / 65536; /* 先慢后快地掉 */
    int w = sz, h = sz;
    if (t >= IT_LAND && t < IT_LAND + 200) { /* 落地压扁一下再弹回 */
        int k = isin((int)(t - IT_LAND) * 180 / 200) * 10 / 256;
        w += k, h -= k;
    }
    int x = CX - w / 2 + ox, top = (t >= IT_LAND ? CY - sz / 2 + (sz - h) : y - sz / 2) + oy;
    int ic = ITEM_ICON[r->id];
    gfx_blit_scaled(&img_ui_hud_icons, ic * 16, 0, 16, 16, x, top, w, h);
    if (t >= IT_LAND + 140 && t < IT_LAND + 440)
        shine(&img_ui_hud_icons, ic * 16, 0, 16, 16, x, top, w, h, prog(IT_LAND + 140, IT_LAND + 440));
    if (t >= IT_LAND + 180) {
        char s[48];
        snprintf(s, sizeof s, "%s ×%d", DF_ITEMS[r->id].name, r->n);
        name_line(90, s, (int)t - IT_LAND - 180);
    }
    desc_lines(122, DF_ITEMS[r->id].desc, prog(IT_LAND + 380, IT_LAND + 620));
}

/* 星章：边转边落 → 落地 → 高光 → 名字 → 说明 → 缩小飞进上面的槽 */
#define BG_LAND 950
#define BG_FLY 2150
#define BG_ARRIVE 2600
#define BG_READY 2900
static void slot_xy(int i, int *x, int *y) { *x = CX - (SLOT_N * 26 - 4) / 2 + i * 26; *y = SLOT_Y; }
static void draw_badge(const reward *r, int ox, int oy)
{
    /* 上面一排槽：拿到的亮着，这一枚飞到了才亮 */
    int sa = prog(BG_FLY - 300, BG_FLY);
    if (sa > 0) {
        for (int i = 0; i < SLOT_N; i++) {
            int x, y;
            slot_xy(i, &x, &y);
            gfx_rect_a(x - 1, y - 1, 24, 24, INK, sa * 200 / 256);
            gfx_rect_a(x + 1, y + 1, 20, 20, DF_RGB(120, 90, 60), sa * 120 / 256);
            int have = (G.badges >> i) & 1;
            if (i == r->id && t < BG_ARRIVE) have = 0;
            if (have && sa > 200) {
                int s = 22;
                if (i == r->id && t < BG_ARRIVE + 160) s = 22 + isin((int)(t - BG_ARRIVE) * 180 / 160) * 6 / 256;
                gfx_blit_scaled(&img_ui_badges, i * 24, 0, 24, 24, x - (s - 22) / 2, y - (s - 22) / 2, s, s);
            }
        }
        if (t >= BG_ARRIVE) {
            char s[16];
            int n = 0;
            for (int i = 0; i < SLOT_N; i++) n += (G.badges >> i) & 1;
            snprintf(s, sizeof s, "%d / %d", n, SLOT_N);
            int x, y;
            slot_xy(SLOT_N - 1, &x, &y);
            text_draw_shadow(x + 28, y + 4, s, -1, GOLD, INK, -1);
        }
    } else
        caption("获得星章");

    int sz = 48, cx = CX, cy = CY + 6;
    if (t < BG_LAND) { /* 边转边落：宽度跟着 cos 变，落地时正好转正 */
        int p = prog(200, BG_LAND);
        cy = -sz + (cy + sz) * p * p / 65536; /* 越掉越快 */
        int ang = 720 * p / 256;
        int w = sz * clampi(icos(ang) < 0 ? -icos(ang) : icos(ang), 24, 256) / 256;
        if (t >= 200) gfx_blit_scaled(&img_ui_badges, r->id * 24, 0, 24, 24, cx - w / 2 + ox, cy - sz / 2 + oy, w, sz);
    } else if (t < BG_ARRIVE) {
        int s = sz;
        if (t >= BG_FLY) { /* 缩小着飞进槽：先往下一沉再弹上去 */
            int p = prog(BG_FLY, BG_ARRIVE), x, y;
            slot_xy(r->id, &x, &y);
            int ease = p * (512 - p) / 256;
            cx = CX + (x + 11 - CX) * ease / 256;
            cy = cy + (y + 11 - cy) * ease / 256 + isin(p * 180 / 256) * 8 / 256;
            s = sz + (22 - sz) * ease / 256;
        }
        gfx_blit_scaled(&img_ui_badges, r->id * 24, 0, 24, 24, cx - s / 2 + ox, cy - s / 2 + oy, s, s);
        if (t >= BG_LAND + 200 && t < BG_LAND + 560)
            shine(&img_ui_badges, r->id * 24, 0, 24, 24, cx - s / 2 + ox, cy - s / 2 + oy, s, s, prog(BG_LAND + 200, BG_LAND + 560));
    }
    if (t >= BG_LAND + 260) name_line(96, DF_BADGES[r->id].name, (int)t - BG_LAND - 260);
    if (t >= BG_LAND + 520) desc_lines(126, DF_BADGES[r->id].desc, prog(BG_LAND + 520, BG_LAND + 820));
}

/* 恐龙：从下面升上来 → 落地 → 慢慢转着给你看 */
#define DN_LAND 620
#define DN_READY 1300
static const df_img *const SHEETS[3] = {&img_dinos_dinos_early, &img_dinos_dinos_wild, &img_dinos_dinos_legends};
static void draw_dino(const reward *r, int ox, int oy)
{
    const df_dino *d = &r->d;
    caption(r->caught ? "收服新伙伴" : "新伙伴");
    int base = CY + 30, p = prog(100, DN_LAND);
    int lift = (256 - p) * (256 - p) * 40 / 65536; /* 从高处落下来 */
    int32_t key = (int32_t)(d->uid & 0x7FFFFFFF);
    if (built != key && vox_build(1, d->sp, d->shiny, d->deco, d->uid ? d->uid : (uint32_t)(d->sp * 131 + d->level))) built = key;
    if (vox_ready(1) && built == key) {
        vox_pose q;
        memset(&q, 0, sizeof q);
        q.yaw = (int16_t)(200 + seq / 18 % 360);
        q.stretch = 256;
        q.lift = (int16_t)lift;
        q.alpha = (uint8_t)clampi(p * 2, 0, 255);
        q.zoom = 520;
        if (t >= DN_LAND && t < DN_LAND + 220) { /* 落地白一下、蹲一下 */
            q.flash = (uint8_t)(220 - (t - DN_LAND));
            q.tint = 0xFFFF;
            q.stretch = (int16_t)(256 - isin((int)(t - DN_LAND) * 180 / 220) * 40 / 256);
        }
        gfx_glow(CX + ox, base + oy - 2, 40, INK, 140); /* 脚底的影子 */
        vox_draw(1, CX + ox, base + oy, &q);
    } else {
        const df_species *s = &DF_SPECIES[d->sp];
        gfx_blit_a(SHEETS[s->sheet % 3], s->col * 64, s->row * 64, 64, 64, CX - 32 + ox, base - 64 - lift + oy, 0, clampi(p * 2, 0, 255));
    }
    if (t >= DN_LAND + 150) name_line(92, DF_SPECIES[d->sp].name, (int)t - DN_LAND - 150);
    if (t >= DN_LAND + 360) {
        char s[48];
        snprintf(s, sizeof s, "%s · %d 级", DF_LINES[DF_SPECIES[d->sp].line].name, d->level);
        desc_lines(122, s, prog(DN_LAND + 360, DN_LAND + 620));
        desc_lines(136, r->boxed ? "队伍满了，先送回棉婶牧场休养。" : "加入了队伍！", prog(DN_LAND + 520, DN_LAND + 780));
    }
}

/* 打赢了：「胜利！」砸下来 → 赏金一路数上去，金币往外蹦 */
#define WN_SLAM 260
#define WN_COUNT 420
#define WN_DONE 1000
#define WN_READY 1050
/* 赏金那一行：金币图标的左上角 */
static void win_coin_xy(const reward *r, int *x, int *y)
{
    char buf[24];
    snprintf(buf, sizeof buf, "+%lu 银元", (unsigned long)r->money);
    *x = CX - (24 + 6 + text_width(buf, -1) * 2) / 2;
    *y = 76;
}
static void draw_win(const reward *r, int ox, int oy)
{
    const char *s = "胜利！";
    int k = t < WN_SLAM ? 5 - (int)t * 2 / WN_SLAM : 3; /* 从大往小砸到 3 倍 */
    if (t >= 80) {
        int w = text_width(s, -1) * k, x = CX - w / 2 + ox, y = 34 - 7 * k + oy;
        text_draw_big(x + 2, y + 2, s, INK, k);
        text_draw_big(x, y, s, t < WN_SLAM + 80 ? 0xFFFF : GOLD, k);
    }
    if (t >= WN_COUNT - 100 && r->money) {
        long m = (long)r->money * prog(WN_COUNT, WN_DONE) / 256;
        char buf[24];
        snprintf(buf, sizeof buf, "+%ld 银元", m);
        int x, y;
        win_coin_xy(r, &x, &y); /* 按数满了的宽度摆，数的时候不左右晃 */
        x += ox, y += oy;
        gfx_blit_scaled(&img_ui_hud_icons, ICON_COIN * 16, 0, 16, 16, x, y + 2, 24, 24);
        text_draw_big(x + 31, y + 1, buf, INK, 2);
        text_draw_big(x + 30, y, buf, t < WN_DONE ? CREAM : GOLD, 2);
    }
    if (t >= WN_COUNT) {
        char line[64];
        snprintf(line, sizeof line, "打赢了%s", r->foe ? r->foe : "对手");
        desc_lines(116, line, prog(WN_COUNT, WN_COUNT + 260));
        if (r->money) desc_lines(130, "赏金收进钱袋了。", prog(WN_DONE, WN_DONE + 200));
    }
}

/* ---------- 排队、推进 ---------- */

static uint32_t ready_at(const reward *r)
{
    switch (r->kind) {
    case K_ITEM: return IT_READY;
    case K_BADGE: return BG_READY;
    case K_DINO: return DN_READY;
    default: return WN_READY;
    }
}

static reward *push(int kind)
{
    if (qn >= QN) return NULL;
    if (!qn) { /* 新的一段：从头压暗 */
        seq = 0, t = 0, fired = 0, was_down = 0, press_ok = 0;
        memset(P, 0, sizeof P);
        memset(RING, 0, sizeof RING);
        shake_t = flash_t = 0;
        built = -1; /* 中间打过仗，3D 那格让对战换过了 */
    }
    reward *r = &Q[qn++];
    memset(r, 0, sizeof *r);
    r->kind = (uint8_t)kind;
    return r;
}

void reward_item(int item, int n)
{
    if (item < 0 || item >= DF_NITEMS) return;
    reward *r = push(K_ITEM);
    if (r) r->id = (int16_t)item, r->n = (int16_t)n;
}
void reward_badge(int badge)
{
    reward *r = push(K_BADGE);
    if (r) r->id = (int16_t)badge;
}
void reward_dino(const df_dino *d, int caught, int boxed)
{
    reward *r = push(K_DINO);
    if (r) r->d = *d, r->caught = (uint8_t)caught, r->boxed = (uint8_t)boxed;
}
void reward_win(const char *foe, uint32_t money)
{
    reward *r = push(K_WIN);
    if (r) r->foe = foe, r->money = money;
}

int reward_active(void) { return qn > 0; }

/* 落地这类一次性的事：到点做一回 */
static void once(int bit, uint32_t at, void (*fn)(void))
{
    if (t >= at && !(fired & bit)) { fired |= bit; fn(); }
}
static void it_land(void) { land(CX, CY + 10, 0); }
static void bg_land(void) { land(CX, CY + 6, 1); }
static void bg_arrive(void)
{
    int x, y;
    slot_xy(Q[0].id, &x, &y);
    burst(x + 11, y + 11, 16, 70);
    ring(x + 11, y + 11, GOLD);
    flash_t = 90;
}
static void dn_land(void) { land(CX, CY + 26, 0); }
static void wn_slam(void) { land(CX, 34, 1); }

void reward_update(uint32_t dt, int down)
{
    if (!qn) return;
    t += dt, seq += dt;
    const reward *r = &Q[0];
    switch (r->kind) {
    case K_ITEM: once(1, IT_LAND, it_land); break;
    case K_BADGE: once(1, BG_LAND, bg_land); once(2, BG_ARRIVE, bg_arrive); break;
    case K_DINO: once(1, DN_LAND, dn_land); break;
    default: once(1, WN_SLAM, wn_slam); break;
    }
    /* 隔一会儿冒一下的：星章边上的小星星、数赏金时往上蹦的金币 */
    uint32_t t0 = t - dt;
    if (r->kind == K_BADGE && t >= BG_LAND + 300 && t < BG_FLY && t / 170 != t0 / 170) {
        int a = (int)(t / 170 % 6) * 60 + 20;
        spawn(1, CX + icos(a) * 28 / 256, CY + 6 - isin(a) * 28 / 256, a, 14, 300, 0, 0xFFFF);
    }
    if (r->kind == K_WIN && r->money && t >= WN_COUNT && t < WN_DONE && t / 45 != t0 / 45) {
        int x, y;
        win_coin_xy(r, &x, &y);
        spawn(2, x + 12, y + 10, 55 + rnd(70), 80 + rnd(60), 900, 300, GOLD);
    }
    fx_update(dt);
    /* 点一下：没演完跳到演完，演完了看下一样。头 300 毫秒按下去的不算（那是点掉上一句话的手） */
    if (down && !was_down) press_ok = seq >= 300;
    int tapped = !down && was_down && press_ok;
    was_down = down;
    if (!tapped) return;
    press_ok = 0;
    if (t < ready_at(r)) {
        t = ready_at(r);
        fired = 0xFF;
        return;
    }
    memmove(Q, Q + 1, sizeof Q[0] * (size_t)(qn - 1));
    qn--;
    t = 0, fired = 0;
}

void reward_draw(void)
{
    if (!qn) return;
    const reward *r = &Q[0];
    int ox = 0, oy = 0;
    if (shake_t) ox = rnd(5) - 2, oy = rnd(5) - 2;
    draw_back(CX + ox, (r->kind == K_WIN ? 40 : CY) + oy);
    switch (r->kind) {
    case K_ITEM: draw_item(r, ox, oy); break;
    case K_BADGE: draw_badge(r, ox, oy); break;
    case K_DINO: draw_dino(r, ox, oy); break;
    default: draw_win(r, ox, oy); break;
    }
    fx_draw(ox, oy);
    if (flash_t) gfx_rect_a(0, 0, DF_W, DF_H, 0xFFFF, flash_t * 110 / 160);
    if (t >= ready_at(r)) hint();
}
