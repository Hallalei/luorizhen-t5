/* 选项框，见 df_menu.h */
#include "df_menu.h"
#include "df_core.h"
#include "df_gfx.h"
#include "df_text.h"
#include "assets.h"

#define BTN_W 224
#define TXT_W 208
#define LINE 14
#define PAD 4
#define GAP 3
#define TITLE_W 212 /* 标题折行宽 */
#define MAXL 4

static const uint16_t INK = DF_RGB(0x36, 0x26, 0x1a), INK_SH = DF_RGB(0xd8, 0xcc, 0xb4);
static const uint16_t NAME = DF_RGB(0xff, 0xf8, 0xea), NAME_SH = DF_RGB(0x3a, 0x22, 0x14);
static const char *MORE = "下一页……";

static struct {
    int open, picked;
    const char *title;
    const char *opt[MENU_MAX];
    int n, first;              /* 这一页从第几个选项开始 */
    int shown, more;           /* 这一页放了几个，有没有「再看看」 */
    int y[MENU_MAX + 1], h[MENU_MAX + 1];
    int press;                 /* 手指按在第几块上，-1 没有 */
} U;

static int lines_of(const char *s)
{
    int st[MAXL * 2], ln[MAXL * 2];
    int n = text_wrap(s, TXT_W, st, ln, MAXL * 2);
    return n > MAXL ? MAXL : n < 1 ? 1 : n;
}

static int btn_h(const char *s) { return lines_of(s) * LINE + PAD * 2; }

/* 标题（问句）最多三行 */
static int title_lines(int *st, int *ln)
{
    if (!U.title) return 0;
    int n = text_wrap(U.title, TITLE_W, st, ln, MAXL * 2);
    return n > 3 ? 3 : n < 1 ? 1 : n;
}
static int title_h(void)
{
    int st[MAXL * 2], ln[MAXL * 2];
    int n = title_lines(st, ln);
    return n ? n * LINE + 4 : 0;
}

/* 从 first 开始排一页 */
static void layout(void)
{
    int top = U.title ? title_h() + GAP : 0, avail = DF_H - 8;
    int used = top, k = 0;
    for (int i = U.first; i < U.n; i++) {
        int h = btn_h(U.opt[i]);
        int rest_need = i + 1 < U.n ? GAP + btn_h(MORE) : 0; /* 后面还有就得给「再看看」留地方 */
        if (used + h + (k ? GAP : 0) + rest_need > avail && k) break;
        used += h + (k ? GAP : 0);
        U.h[k++] = h;
    }
    U.shown = k;
    U.more = U.first + k < U.n || U.first > 0;
    if (U.more) { U.h[k] = btn_h(MORE); used += GAP + U.h[k]; }
    int y = (DF_H - used) / 2 + top;
    for (int i = 0; i < k + U.more; i++) { U.y[i] = y; y += U.h[i] + GAP; }
}

void menu_open(const char *title, const char *const *opts, int n)
{
    if (n > MENU_MAX) n = MENU_MAX;
    U.open = 1;
    U.picked = -1;
    U.title = title;
    U.n = n;
    for (int i = 0; i < n; i++) U.opt[i] = opts[i];
    U.first = 0;
    U.press = -1;
    layout();
}

int menu_active(void) { return U.open; }

int menu_take(void)
{
    if (U.picked < 0) return -1;
    int p = U.picked;
    U.picked = -1;
    return p;
}

static int hit(int x, int y)
{
    int x0 = (DF_W - BTN_W) / 2;
    if (x < x0 || x >= x0 + BTN_W) return -1;
    for (int i = 0; i < U.shown + U.more; i++)
        if (y >= U.y[i] && y < U.y[i] + U.h[i]) return i;
    return -1;
}

int menu_over(int x, int y) { return U.open && hit(x, y) >= 0; }
void menu_close(void) { U.open = 0; U.picked = -1; U.press = -1; }

void menu_touch(int down, int tapped, int x, int y)
{
    if (!U.open) return;
    U.press = down ? hit(x, y) : -1;
    if (!tapped) return;
    int i = hit(x, y);
    if (i < 0) return;
    if (i == U.shown) { /* 再看看：翻到下一页，翻完了回第一页 */
        U.first += U.shown;
        if (U.first >= U.n) U.first = 0;
        layout();
        return;
    }
    U.picked = U.first + i;
    U.open = 0;
}

static void draw_btn(int i, const char *s)
{
    int x = (DF_W - BTN_W) / 2, y = U.y[i];
    gfx_nine(&img_ui_nine_paper, x, y, BTN_W, U.h[i], 7);
    if (U.press == i) gfx_rect_a(x + 3, y + 3, BTN_W - 6, U.h[i] - 6, DF_RGB(0xf0, 0xc0, 0x60), 90);
    int st[MAXL * 2], ln[MAXL * 2];
    int n = text_wrap(s, TXT_W, st, ln, MAXL * 2);
    if (n > MAXL) n = MAXL;
    for (int r = 0; r < n; r++) text_draw_shadow(x + 8, y + PAD + r * LINE, s + st[r], ln[r], INK, INK_SH, -1);
}

void menu_draw(void)
{
    if (!U.open) return;
    gfx_shade(0, 0, DF_W, DF_H, 120);
    if (U.title) {
        int st[MAXL * 2], ln[MAXL * 2], n = title_lines(st, ln), w = 0;
        for (int r = 0; r < n; r++) { int lw = text_width(U.title + st[r], ln[r]); if (lw > w) w = lw; }
        w += 20;
        int h = title_h(), x = (DF_W - w) / 2, y = U.y[0] - h - GAP;
        gfx_nine(&img_ui_nine_wood, x, y, w, h, 7);
        for (int r = 0; r < n; r++)
            text_draw_shadow(x + 10, y + 2 + r * LINE, U.title + st[r], ln[r], NAME, NAME_SH, -1);
    }
    for (int i = 0; i < U.shown; i++) draw_btn(i, U.opt[U.first + i]);
    if (U.more) draw_btn(U.shown, MORE);
}

int menu_debug_xy(int i, int *x, int *y)
{
    if (!U.open || i >= U.shown + U.more) return 0;
    *x = DF_W / 2;
    *y = U.y[i] + U.h[i] / 2;
    return 1;
}

int menu_debug_count(void) { return U.open ? U.n : 0; }

void menu_debug_pick(int i)
{
    if (!U.open || i < 0 || i >= U.n) return;
    U.picked = i;
    U.open = 0;
}
