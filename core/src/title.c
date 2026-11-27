/* 开机动画和标题页，见 df_title.h。整段用代码画：渐变的天、落日、两座平顶山、山脊上走过的剪影，
 * 不占图（板子的 flash 留给地图和恐龙）。 */
#include "df_title.h"
#include "df_gfx.h"
#include "df_text.h"
#include "df_menu.h"
#include "df_dinos.h"
#include "assets.h"
#include <string.h>

#define INTRO_MS 5200 /* 动画多长，之后按钮浮出来 */
#define HORIZON 112   /* 山脚、地平线 */

static struct {
    int open;
    uint32_t t;            /* 开了多久 */
    const char *save_line;
    int confirm;           /* 正在问「会盖掉旧进度」 */
    uint8_t was_down;
    int16_t dx, dy, cx, cy;
} T;

static const df_img *const SHEETS[3] = {&img_dinos_dinos_early, &img_dinos_dinos_wild, &img_dinos_dinos_legends};

void title_start(const char *save_line)
{
    memset(&T, 0, sizeof T);
    T.open = 1;
    T.save_line = save_line;
}

int title_active(void) { return T.open; }
void title_close(void) { T.open = 0; }

static int lerp(int a, int b, int k, int n) { return a + (b - a) * k / n; }

static uint16_t mix(uint16_t a, uint16_t b, int k) /* k 0..256 */
{
    int r = lerp(a >> 11, b >> 11, k, 256), g = lerp((a >> 5) & 63, (b >> 5) & 63, k, 256), bl = lerp(a & 31, b & 31, k, 256);
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

/* 0..256 的平滑进度：从 t0 到 t1 毫秒 */
static int ease(uint32_t t, uint32_t t0, uint32_t t1)
{
    if (t <= t0) return 0;
    if (t >= t1) return 256;
    int k = (int)((t - t0) * 256 / (t1 - t0));
    return k * k * (768 - 2 * k) / 65536;
}

/* 平顶山的剪影：顶平、两边陡、底下散开 */
static void butte(int cx, int top, int half_top, int half_bot, uint16_t c)
{
    for (int y = top; y < HORIZON; y++) {
        int k = (y - top) * 256 / (HORIZON - top);
        int h = k < 140 ? half_top + (half_bot - half_top) * k / 600 : half_top + (half_bot - half_top) * (k - 100) / 156;
        gfx_rect(cx - h, y, 2 * h, 1, c);
    }
}

/* 一只恐龙的剪影（朝左走，跟图里一样） */
static void dino_silhouette(int sp, int x, int y, uint16_t c, int bob)
{
    const df_species *s = &DF_SPECIES[sp];
    const df_img *im = SHEETS[s->sheet % 3];
    int ox = s->col * DF_DINO_CELL, oy = s->row * DF_DINO_CELL;
    for (int j = 0; j < 64; j += 2)
        for (int i = 0; i < 64; i += 2) {
            int k = im->px[(oy + j) * im->w + ox + i];
            if (im->alpha && im->alpha[k] < 128) continue;
            gfx_rect(x + i / 2, y + j / 2 + bob, 1, 1, c);
        }
}

static void duck_silhouette(int x, int y, int frame, uint16_t c)
{
    const df_img *im = &img_ducks_ducks_sheet;
    int ox = (8 + frame) * 16, oy = 0; /* 第 0 行，朝左走的四帧 */
    for (int j = 0; j < 32; j++)
        for (int i = 0; i < 16; i++) {
            int k = im->px[(oy + j) * im->w + ox + i];
            if (im->alpha && im->alpha[k] < 128) continue;
            gfx_rect(x + i, y + j - 16, 1, 1, c);
        }
}

static void scene(uint32_t t)
{
    /* 天：从黑亮成橙紫的黄昏 */
    int dawn = ease(t, 0, 1400);
    static const uint16_t SKY_T[2] = {DF_RGB(52, 36, 78), DF_RGB(70, 48, 96)};
    static const uint16_t SKY_B[2] = {DF_RGB(236, 132, 66), DF_RGB(250, 176, 92)};
    for (int y = 0; y < HORIZON; y++) {
        uint16_t c = mix(SKY_T[1], SKY_B[1], y * 256 / HORIZON);
        if (y > HORIZON - 30) c = mix(c, SKY_B[0], (y - HORIZON + 30) * 6);
        gfx_rect(0, y, DF_W, 1, mix(DF_RGB(0, 0, 0), c, dawn));
    }
    /* 太阳往下落，落到两座山中间 */
    int sun_y = lerp(52, 98, ease(t, 300, INTRO_MS - 600), 256);
    gfx_glow(120, sun_y, 46, DF_RGB(255, 200, 110), dawn * 120 / 256);
    for (int r = 0; r < 18; r++) {
        int w = 0;
        while ((w + 1) * (w + 1) + r * r <= 18 * 18) w++;
        uint16_t c = mix(DF_RGB(255, 236, 170), DF_RGB(255, 150, 70), r * 256 / 18);
        c = mix(DF_RGB(0, 0, 0), c, dawn);
        gfx_rect(120 - w, sun_y - r, 2 * w, 1, c);
        gfx_rect(120 - w, sun_y + r, 2 * w, 1, c);
    }
    /* 远山、近山 */
    uint16_t far = mix(DF_RGB(0, 0, 0), DF_RGB(150, 70, 70), dawn), near = mix(DF_RGB(0, 0, 0), DF_RGB(86, 34, 34), dawn);
    butte(40, 70, 22, 40, far);
    butte(204, 62, 18, 34, far);
    butte(64, 84, 28, 52, near);
    butte(178, 88, 20, 44, near);
    /* 地：深红褐，横着几道亮线 */
    for (int y = HORIZON; y < DF_H; y++) {
        uint16_t c = mix(DF_RGB(96, 40, 30), DF_RGB(40, 18, 16), (y - HORIZON) * 256 / (DF_H - HORIZON));
        gfx_rect(0, y, DF_W, 1, mix(DF_RGB(0, 0, 0), c, dawn));
    }
    gfx_rect(0, HORIZON, DF_W, 1, mix(DF_RGB(0, 0, 0), DF_RGB(250, 170, 90), dawn));
    /* 鸭子领着副栉龙从右往左走过地平线 */
    if (t > 900) {
        int x = DF_W + 10 - (int)((t - 900) * 34 / 1000);
        int frame = (int)(t / 140) & 3;
        uint16_t c = DF_RGB(36, 16, 18);
        duck_silhouette(x, HORIZON - 1, frame, c);
        dino_silhouette(DF_SP_PARASAUR, x + 22, HORIZON - 30, c, frame & 1);
    }
    /* 大字 */
    int a = ease(t, 2200, 3600);
    if (a) {
        const char *s = "落日镇";
        int w = text_width(s, -1) * 3, x = (DF_W - w) / 2, y = 14 - (256 - a) / 32;
        uint16_t ink = mix(DF_RGB(70, 48, 96), DF_RGB(60, 22, 18), a), face = mix(DF_RGB(70, 48, 96), DF_RGB(255, 236, 196), a);
        text_draw_big(x + 2, y + 2, s, ink, 3);
        text_draw_big(x, y, s, face, 3);
    }
}

static void button(int y, const char *s, const char *sub)
{
    int w = 132, x = (DF_W - w) / 2, h = sub ? 34 : 20;
    gfx_rect(x + 1, y, w - 2, h, DF_RGB(60, 36, 20));
    gfx_rect(x, y + 1, w, h - 2, DF_RGB(60, 36, 20));
    gfx_rect(x + 2, y + 2, w - 4, h - 4, DF_RGB(150, 102, 62));
    gfx_rect(x + 2, y + 2, w - 4, 1, DF_RGB(196, 150, 100));
    text_draw_center(DF_W / 2, y + 3, s, DF_RGB(255, 244, 222), DF_RGB(40, 22, 10));
    if (sub) text_draw_center(DF_W / 2, y + 18, sub, DF_RGB(255, 226, 180), DF_RGB(40, 22, 10));
}

/* 按钮在哪：继续（有存档才有）、新游戏 */
#define BTN_Y0 96
static int btn_y(int i) { return T.save_line ? (i == 0 ? BTN_Y0 - 18 : BTN_Y0 + 22) : BTN_Y0 + 4; }

static int hit(int x, int y)
{
    if (x < (DF_W - 132) / 2 || x >= (DF_W + 132) / 2) return -1;
    if (T.save_line && y >= btn_y(0) && y < btn_y(0) + 34) return 0;
    if (y >= btn_y(1) && y < btn_y(1) + 20) return 1;
    return -1;
}

int title_update(uint32_t dt, const df_touch *t)
{
    if (!T.open) return TITLE_NONE;
    T.t += dt;
    if (t && t->down) { T.cx = t->x; T.cy = t->y; } /* 松手那帧没有坐标，用按着时最后的 */
    if (T.confirm) {
        int dn = t && t->down;
        if (menu_active()) menu_touch(dn, !dn && T.was_down, T.cx, T.cy);
        T.was_down = (uint8_t)dn;
        int i = menu_take();
        if (i < 0) return TITLE_NONE;
        T.confirm = 0;
        if (i == 0) { T.open = 0; return TITLE_NEW; }
        return TITLE_NONE;
    }
    int down = t && t->down;
    if (down && !T.was_down) { T.dx = t->x; T.dy = t->y; }
    int tapped = !down && T.was_down;
    T.was_down = (uint8_t)down;
    if (!tapped) return TITLE_NONE;
    if (T.t < INTRO_MS) { T.t = INTRO_MS; return TITLE_NONE; } /* 点一下跳过动画 */
    int b = hit(T.dx, T.dy);
    if (b == 0) { T.open = 0; return TITLE_CONTINUE; }
    if (b == 1) {
        if (!T.save_line) { T.open = 0; return TITLE_NEW; }
        static const char *const OPT[2] = {"重新开始", "算了"};
        menu_open("重新开始会盖掉现在的进度，确定吗？", OPT, 2);
        T.confirm = 1;
    }
    return TITLE_NONE;
}

void title_draw(void)
{
    scene(T.t < INTRO_MS ? T.t : INTRO_MS);
    if (T.t < INTRO_MS) {
        if (T.t > 1200) text_draw(DF_W - 64, DF_H - 15, "点一下跳过", -1, DF_RGB(200, 140, 110), -1);
        return;
    }
    if (T.save_line) button(btn_y(0), "继续", T.save_line);
    button(btn_y(1), "新游戏", NULL);
    if (T.confirm) menu_draw();
}
