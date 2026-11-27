/* 对话框。照 port-src/engine/ui.js 的 DialogScene 窄屏版式：
 * 纸面板 228×74 贴底，三行字、行距 17；镇民说话时右上角木牌 70×76，里面 48×48 头像和名字；
 * 一页打完右下角一个上下晃的小箭头。 */
#include "df_dialog.h"
#include "df_core.h"
#include "df_gfx.h"
#include "df_text.h"
#include "df_talk.h"
#include "assets.h"
#include <string.h>

#define QMAX 16
#define LMAX 24
#define BOX_W 228
#define BOX_H 74
#define TEXT_W 206
#define ROWS 3
#define MS_PER_CHAR 16  /* 原版每帧一个字 */

static const uint16_t INK = DF_RGB(0x36, 0x26, 0x1a), INK_SH = DF_RGB(0xd8, 0xcc, 0xb4);
static const uint16_t NAME = DF_RGB(0xff, 0xf8, 0xea), NAME_SH = DF_RGB(0x3a, 0x22, 0x14);
static const uint16_t ARROW = DF_RGB(0xd4, 0x54, 0x2c), PORTRAIT_BG = DF_RGB(0xea, 0xdc, 0xc3);

static struct {
    struct { const char *who, *text; } q[QMAX];
    int nq, cur;            /* 排了几句，正在说第几句 */
    int st[LMAX], ln[LMAX]; /* 这句话折好的行 */
    int nl, page;
    uint32_t ms;            /* 这页打了多久 */
    uint32_t anim;
} D;

static const df_folk *folk(const char *id)
{
    if (!id) return NULL;
    for (int i = 0; i < DF_NFOLK; i++)
        if (!strcmp(DF_FOLK[i].id, id)) return &DF_FOLK[i];
    return NULL;
}

static void load_line(void)
{
    D.nl = text_wrap(D.q[D.cur].text, TEXT_W, D.st, D.ln, LMAX);
    D.page = 0;
    D.ms = 0;
}

void dlg_add(const char *who, const char *text)
{
    if (D.nq >= QMAX) return;
    D.q[D.nq].who = who;
    D.q[D.nq].text = text;
    if (D.nq++ == 0) { D.cur = 0; load_line(); }
}

int dlg_active(void) { return D.nq > 0; }

/* 这页一共几个字 */
static int page_chars(void)
{
    int k = 0;
    for (int r = 0; r < ROWS && D.page * ROWS + r < D.nl; r++) {
        int i = D.page * ROWS + r;
        k += text_count(D.q[D.cur].text + D.st[i], D.ln[i]);
    }
    return k;
}

static int typing(void) { return (int)(D.ms / MS_PER_CHAR) < page_chars(); }

void dlg_tap(void)
{
    if (!D.nq) return;
    if (typing()) { D.ms = (uint32_t)page_chars() * MS_PER_CHAR; return; }
    if ((D.page + 1) * ROWS < D.nl) { D.page++; D.ms = 0; return; }
    if (++D.cur < D.nq) { load_line(); return; }
    D.nq = 0;
}

void dlg_update(uint32_t dt)
{
    D.anim += dt;
    if (D.nq) D.ms += dt;
}

void dlg_draw(void)
{
    if (!D.nq) return;
    int bx = (DF_W - BOX_W) / 2, by = DF_H - BOX_H - 4;
    const df_folk *f = folk(D.q[D.cur].who);
    if (f) {
        int cx = bx + BOX_W - 72, cy = by - 76 + 2;
        gfx_nine(&img_ui_nine_wood, cx, cy, 70, 76, 7);
        gfx_rect(cx + 10, cy + 4, 50, 50, PORTRAIT_BG);
        gfx_blit(&img_ducks_portraits, 0, f->prow * 48, 48, 48, cx + 11, cy + 5, 0);
        text_draw_center(cx + 35, cy + 58, f->name, NAME, NAME_SH);
    }
    gfx_nine(&img_ui_nine_paper, bx, by, BOX_W, BOX_H, 7);
    int left = (int)(D.ms / MS_PER_CHAR);
    for (int r = 0; r < ROWS && D.page * ROWS + r < D.nl && left > 0; r++) {
        int i = D.page * ROWS + r;
        const char *s = D.q[D.cur].text + D.st[i];
        text_draw_shadow(bx + 10, by + 10 + r * 17, s, D.ln[i], INK, INK_SH, left);
        left -= text_count(s, D.ln[i]);
    }
    if (!typing()) {
        /* 小箭头：每 16 帧上下晃一下 */
        int ax = bx + BOX_W - 14, ay = by + BOX_H - 11 + ((D.anim / 256) % 2);
        gfx_rect(ax, ay, 7, 1, ARROW);
        gfx_rect(ax + 1, ay + 1, 5, 1, ARROW);
        gfx_rect(ax + 2, ay + 2, 3, 1, ARROW);
        gfx_rect(ax + 3, ay + 3, 1, 1, ARROW);
    }
}
