/* 图鉴界面，见 df_dex.h。
 * 「伙伴」页：身边的恐龙一只一行，点一只看它的形态、能力、招式和这个样子的说明。
 * 「图鉴」页：31 种按编号排，左边名单、右边大图；没见过的只画个黑影写「？？？」，
 * 见过的写名字和时代，收服过的名字后面带个小圈，再点一下看整页说明（翻页看性格和四个形态）。
 * 照 pokeemerald 的图鉴：没见过是问号、见过能看、收服过才看得全。 */
#include "df_dex.h"
#include "df_game.h"
#include "df_battle.h"
#include "df_gfx.h"
#include "df_text.h"
#include "df_voxel.h"
#include "df_bscene.h"
#include "assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOP 18
#define BOT 18
#define ROW_H 17
#define ROWS 7                      /* 名单一页几行 */
#define LIST_W 104
#define TAB0_X 4
#define TAB1_X 52
#define TAB2_X 100
#define CLOSE_X (DF_W - 46)

static const uint16_t PAPER = DF_RGB(222, 198, 150), PAPER_HI = DF_RGB(240, 222, 184), WOOD = DF_RGB(92, 58, 34);
static const uint16_t WOOD_HI = DF_RGB(150, 102, 62), INK = DF_RGB(60, 36, 20), INK2 = DF_RGB(120, 84, 52);
static const uint16_t CREAM = DF_RGB(255, 244, 222), SHADOW = DF_RGB(40, 22, 10), SEL = DF_RGB(255, 226, 150);

static const df_img *const SHEETS[3] = {&img_dinos_dinos_early, &img_dinos_dinos_wild, &img_dinos_dinos_legends};

static struct {
    int open;
    int page;              /* 0 伙伴 1 图鉴 2 克制 */
    int sel[2];            /* 两页各选中第几行 */
    int top;               /* 图鉴名单从第几种开始 */
    int detail;            /* 正在看整页说明 */
    int dpage;             /* 说明翻到第几页 */
    uint8_t was_down;
    int16_t dx, dy, cx, cy;
    uint32_t anim;
    int32_t built;         /* 3D 预览搭的是哪只，-1 没搭 */
} D;

/* 伙伴的 3D 预览：用对战的 0 号位（图鉴开着时不会在打架），换了只或换了装饰就重搭 */
static int preview(const df_dino *d)
{
    if (!vox_ready(0) && D.built >= 0) D.built = -1;
    int32_t key = (int32_t)((d->uid * 64 + d->deco * 2 + (d->shiny ? 1 : 0)) & 0x7FFFFFFF);
    if (D.built != key) {
        if (!vox_build(0, d->sp, d->shiny, d->deco, d->uid)) return 0;
        D.built = key;
    }
    return 1;
}

/* 下一样已经解锁的装饰（转一圈回到「不戴」） */
static int next_deco(int cur)
{
    int nb = game_nbadges();
    for (int k = 1; k <= DF_NDECOS; k++) {
        int c = (cur + k) % DF_NDECOS;
        if (DF_DECOS[c].badges <= nb) return c;
    }
    return 0;
}

/* ---------- 文字 ---------- */

const char *dex_text_of(int sp, int form, int br)
{
    const df_dex *x = &DF_DEX[sp];
    const df_species *s = &DF_SPECIES[sp];
    if (form < 0) form = 0;
    if (form > 3) form = 3;
    if (s->nbr && form >= 2 && form >= s->br_at) {
        const char *b = x->br[br < s->nbr ? br : 0][form - 2];
        if (b) return b;
    }
    return x->forms[form] ? x->forms[form] : x->dex;
}

/* 折行画一段字，最多 maxl 行，返回画了几行 */
static int para(int x, int y, int w, const char *s, uint16_t c, int maxl)
{
    int st[8], ln[8];
    int n = text_wrap(s, w, st, ln, maxl < 8 ? maxl : 8);
    for (int i = 0; i < n; i++) text_draw(x, y + i * TEXT_H, s + st[i], ln[i], c, -1);
    return n;
}

/* ---------- 恐龙图 ---------- */

/* 画一只恐龙，缩放到 size×size：mode 0 照原样，1 黑影（没见过），2 异色（红绿蓝轮换一下）。
 * 缩小时裁掉格子四周的空边（左右各 4、上面 8），图大一些 */
static void dino(int sp, int mode, int x, int y, int size)
{
    const df_species *s = &DF_SPECIES[sp];
    const df_img *im = SHEETS[s->sheet % 3];
    int ox = s->col * DF_DINO_CELL, oy = s->row * DF_DINO_CELL, sw = 64, sh = 64;
    if (size < 64) { ox += 4; oy += 8; sw = 56; sh = 56; }
    if (mode == 0) {
        if (size == 64) gfx_blit(im, ox, oy, 64, 64, x, y, 0);
        else gfx_blit_scaled(im, ox, oy, sw, sh, x, y, size, size);
        return;
    }
    for (int j = 0; j < size; j++)
        for (int i = 0; i < size; i++) {
            int k = im->px[(oy + j * sh / size) * im->w + ox + i * sw / size];
            if (im->alpha && im->alpha[k] < 128) continue;
            uint16_t c = im->pal[k];
            if (mode == 1) c = DF_RGB(70, 52, 40);
            else { /* 异色：红→绿→蓝→红 */
                int r = c >> 11, g = (c >> 5) & 63, b = c & 31;
                c = (uint16_t)((b << 11) | ((r * 2) << 5) | (g >> 1));
            }
            gfx_rect(x + i, y + j, 1, 1, c);
        }
}

/* ---------- 小零件 ---------- */

static void tab(int x, const char *s, int on)
{
    int w = text_width(s, -1) + 12;
    gfx_rect(x, 2, w, TOP - 2, on ? CREAM : WOOD_HI);
    gfx_rect(x, 2, w, 1, INK);
    gfx_rect(x, 2, 1, TOP - 2, INK);
    gfx_rect(x + w - 1, 2, 1, TOP - 2, INK);
    text_draw(x + 6, 3, s, -1, on ? DF_RGB(110, 60, 30) : DF_RGB(255, 236, 200), -1);
}

static void wood_btn(int x, int y, int w, const char *s)
{
    gfx_rect(x, y, w, BOT - 4, WOOD_HI);
    gfx_rect(x, y, w, 1, CREAM);
    text_draw_shadow(x + (w - text_width(s, -1)) / 2, y, s, -1, CREAM, SHADOW, -1);
}

static int nseen(void)
{
    int n = 0;
    for (int i = 0; i < DF_NSPECIES; i++) n += game_seen(i);
    return n;
}

static int ncaught(void)
{
    int n = 0;
    for (int i = 0; i < DF_NSPECIES; i++) n += game_caught(i);
    return n;
}

/* ---------- 图鉴页 ---------- */

/* ---------- 克制 ----------
 * 照 games 对战的讲法：每个攻击系最伤两族、被一族扛住；每一族怕两系、扛一系。说成「落雷：克甲龙、巨颈龙；厚颅龙不怕」。 */

/* 族名去掉末尾的「族」：甲龙族 → 甲龙 */
static void short_line(int ln, char *out, int n)
{
    snprintf(out, (size_t)n, "%s", DF_LINES[ln].name);
    size_t l = strlen(out), z = strlen("族");
    if (l > z && !strcmp(out + l - z, "族")) out[l - z] = 0;
}

static void draw_chart(void)
{
    for (int t = DF_TYPE_THUNDER, i = 0; t < DF_NTYPES; t++, i++) {
        int y = TOP + 3 + i * 15;
        char buf[128], nm[24];
        int n = snprintf(buf, sizeof buf, "%s：克", DF_TYPES[t].name), first = 1;
        for (int ln = 0; ln < DF_NLINES; ln++)
            if (DF_TYPE_CHART[t][ln] >= 2) { short_line(ln, nm, sizeof nm); n += snprintf(buf + n, sizeof buf - (size_t)n, "%s%s", first ? "" : "、", nm); first = 0; }
        for (int ln = 0; ln < DF_NLINES; ln++)
            if (DF_TYPE_CHART[t][ln] < 1) { short_line(ln, nm, sizeof nm); n += snprintf(buf + n, sizeof buf - (size_t)n, "；%s不怕", nm); }
        bs_type_tag(5, y, t);
        text_draw(23, y, buf, -1, INK, -1);
    }
}

/* 一族怕哪两系、扛哪一系，画成「怕 [雷][泥] 扛 [撞]」，返回画了多宽 */
static int draw_weak(int x, int y, int ln)
{
    int x0 = x;
    text_draw(x, y, "怕", -1, INK2, -1);
    x += 14;
    for (int t = 0; t < DF_NTYPES; t++) if (DF_TYPE_CHART[t][ln] >= 2) { bs_type_tag(x, y, t); x += 16; }
    x += 4;
    text_draw(x, y, "扛", -1, INK2, -1);
    x += 14;
    for (int t = 0; t < DF_NTYPES; t++) if (DF_TYPE_CHART[t][ln] < 1) { bs_type_tag(x, y, t); x += 16; }
    return x - x0;
}

/* 说明一共几页：图鉴说明、性格，收服过的再加四个形态 */
static int dex_pages(int sp) { return game_caught(sp) ? 6 : 2; }

static void draw_dex_list(void)
{
    int sel = D.sel[1];
    gfx_rect(0, TOP + 1, LIST_W, DF_H - TOP - BOT - 1, PAPER_HI);
    for (int r = 0; r < ROWS && D.top + r < DF_NSPECIES; r++) {
        int sp = D.top + r, y = TOP + 2 + r * ROW_H;
        if (sp == sel) gfx_rect(1, y, LIST_W - 2, ROW_H - 1, SEL);
        char no[8];
        snprintf(no, sizeof no, "%02d", sp + 1);
        gfx_text_small(4, y + 5, no, INK2);
        const char *nm = game_seen(sp) ? DF_SPECIES[sp].name : "？？？";
        text_draw(18, y + 1, nm, -1, game_seen(sp) ? INK : INK2, -1);
        if (game_caught(sp)) { /* 收服过：名字后面一个小圈 */
            int cx = LIST_W - 9, cy = y + 8;
            gfx_rect(cx - 2, cy - 3, 5, 7, INK);
            gfx_rect(cx - 3, cy - 2, 7, 5, INK);
            gfx_rect(cx - 2, cy - 2, 5, 5, DF_RGB(216, 96, 56));
            gfx_rect(cx - 2, cy, 5, 1, CREAM);
        }
    }
    gfx_rect(LIST_W, TOP + 1, 1, DF_H - TOP - BOT - 1, INK);
    /* 右边：大图和名字 */
    int px = LIST_W + 1, pw = DF_W - px;
    int seen = game_seen(sel);
    gfx_glow(px + pw / 2, TOP + 46, 34, PAPER_HI, 160);
    dino(sel, seen ? 0 : 1, px + (pw - 64) / 2, TOP + 6, 64);
    const char *nm = seen ? DF_SPECIES[sel].name : "？？？";
    text_draw_center(px + pw / 2, TOP + 70, nm, INK, PAPER_HI);
    if (seen) {
        char line[64];
        snprintf(line, sizeof line, "%s · %s", DF_DEX[sel].era, DF_DEX[sel].diet);
        text_draw_center(px + pw / 2, TOP + 84, line, INK2, PAPER);
        text_draw_center(px + pw / 2, TOP + 97, DF_LINES[DF_SPECIES[sel].line].name, INK2, PAPER);
        int ln = DF_SPECIES[sel].line, w = 14 + 4 + 14 + 16 * 3; /* 怕两系、扛一系 */
        draw_weak(px + (pw - w) / 2, TOP + 109, ln);
    } else
        text_draw_center(px + pw / 2, TOP + 92, "还没见过", INK2, PAPER);
}

static void draw_dex_detail(void)
{
    int sp = D.sel[1];
    const df_dex *x = &DF_DEX[sp];
    gfx_glow(38, TOP + 36, 30, PAPER_HI, 170);
    dino(sp, 0, 6, TOP + 4, 64);
    int tx = 76;
    char line[80];
    snprintf(line, sizeof line, "%02d  %s", sp + 1, DF_SPECIES[sp].name);
    text_draw_shadow(tx, TOP + 4, line, -1, INK, PAPER_HI, -1);
    snprintf(line, sizeof line, "%s · %s", x->era, x->diet);
    text_draw(tx, TOP + 21, line, -1, INK2, -1);
    text_draw(tx, TOP + 36, DF_LINES[DF_SPECIES[sp].line].name, -1, INK2, -1);
    draw_weak(tx + text_width(DF_LINES[DF_SPECIES[sp].line].name, -1) + 6, TOP + 36, DF_SPECIES[sp].line);
    text_draw(tx, TOP + 51, x->habit, -1, INK2, -1);
    gfx_rect(6, TOP + 70, DF_W - 12, 1, WOOD_HI);
    static const char *const HEAD[6] = {"图鉴", "性格", "破壳", "亚成体", "成体", "古王"};
    const char *body = D.dpage == 0 ? x->dex : D.dpage == 1 ? x->persona : dex_text_of(sp, D.dpage - 2, 0);
    if (D.dpage >= 4 && DF_SPECIES[sp].nbr) { /* 分化以后：两种各一句 */
        int y = TOP + 74;
        for (int k = 0; k < DF_SPECIES[sp].nbr && k < 2; k++) {
            const char *b = x->br[k][D.dpage - 4];
            snprintf(line, sizeof line, "%s：", DF_SPECIES[sp].br[k].name);
            text_draw(6, y, line, -1, INK, -1);
            y += TEXT_H + para(6, y + TEXT_H, DF_W - 12, b ? b : body, INK2, 2) * TEXT_H;
        }
        return;
    }
    text_draw(6, TOP + 74, HEAD[D.dpage], -1, INK, -1);
    para(6, TOP + 74 + TEXT_H, DF_W - 12, body, INK2, 3);
}

/* ---------- 伙伴页 ---------- */

static void draw_party_list(void)
{
    if (!G.nparty) {
        text_draw_center(DF_W / 2, DF_H / 2 - 7, "身边还没有恐龙伙伴", INK2, PAPER);
        return;
    }
    int rh = (DF_H - TOP - BOT - 2) / 6;
    for (int i = 0; i < G.nparty; i++) {
        const df_dino *d = &G.party[i];
        int y = TOP + 2 + i * rh;
        if (i == D.sel[0]) gfx_rect(1, y, DF_W - 2, rh - 1, SEL);
        dino(d->sp, d->shiny ? 2 : 0, 8, y, rh - 1);
        char nm[48], line[64];
        df_dino_name(d, nm, sizeof nm);
        text_draw(34, y + (rh - TEXT_H) / 2, nm, -1, INK, -1);
        snprintf(line, sizeof line, "LV%d", d->level); /* 小字没有小写字母 */
        int hpmax = df_stats_of(d).hp;
        gfx_text_small(DF_W - 70, y + 4, line, INK2);
        gfx_rect(DF_W - 70, y + 12, 64, 4, INK);
        int w = hpmax ? 62 * d->hp / hpmax : 0;
        gfx_rect(DF_W - 69, y + 13, w, 2, d->hp * 4 > hpmax ? DF_RGB(72, 184, 104) : DF_RGB(216, 72, 56));
        if (d->shiny) gfx_text_small(DF_W - 32, y + 4, "*", DF_RGB(216, 96, 56));
    }
}

static void draw_party_detail(void)
{
    const df_dino *d = &G.party[D.sel[0]];
    gfx_glow(38, TOP + 36, 30, PAPER_HI, 170);
    if (preview(d)) { /* 3D 的慢慢转着给你看 */
        vox_pose q;
        memset(&q, 0, sizeof q);
        q.yaw = (int16_t)(D.anim / 24 % 360);
        q.stretch = 256;
        q.alpha = 255;
        q.zoom = 230;
        gfx_rect(0, TOP + 1, 74, 68, PAPER);
        gfx_glow(38, TOP + 40, 30, PAPER_HI, 170);
        vox_draw(0, 38, TOP + 62, &q);
    } else
        dino(d->sp, d->shiny ? 2 : 0, 6, TOP + 4, 64);
    int tx = 76;
    char nm[48], line[96];
    df_dino_name(d, nm, sizeof nm);
    text_draw_shadow(tx, TOP + 4, nm, -1, INK, PAPER_HI, -1);
    df_stats st = df_stats_of(d);
    snprintf(line, sizeof line, "Lv%d · %s%s", d->level, DF_FORMS[d->form & 3].name, d->shiny ? " · 异色" : "");
    text_draw(tx, TOP + 21, line, -1, INK2, -1);
    snprintf(line, sizeof line, "体力 %d/%d", d->hp, st.hp);
    text_draw(tx, TOP + 36, line, -1, INK2, -1);
    snprintf(line, sizeof line, "养法：%s", d->arch < DF_NARCH ? DF_ARCHS[d->arch].name : "还没定");
    text_draw(tx, TOP + 51, line, -1, INK2, -1);
    gfx_rect(6, TOP + 70, DF_W - 12, 1, WOOD_HI);
    if (D.dpage == 0) {
        for (int i = 0; i < d->nmoves; i++) {
            const df_move *m = &DF_MOVES[d->moves[i]];
            int x = 6 + (i & 1) * 116, y = TOP + 74 + (i >> 1) * 24;
            bs_type_tag(x, y + 4, m->type);
            text_draw(x + 17, y, m->name, -1, INK, -1);
            snprintf(line, sizeof line, "%s · 耗气 %d", DF_TYPES[m->type].name, m->cost); /* 小字只有英文数字，这里用正常字 */
            text_draw(x + 17, y + 11, line, -1, INK2, -1);
        }
    } else
        para(6, TOP + 74, DF_W - 12, dex_text_of(d->sp, d->form, d->br < 2 ? d->br : 0), INK2, 4);
}

/* ---------- 打开、点、画 ---------- */

void dex_open(void)
{
    D.open = 1;
    D.built = -1;
    D.detail = 0;
    D.dpage = 0;
    D.page = G.nparty ? 0 : 1;
    if (D.sel[0] >= G.nparty) D.sel[0] = 0;
    D.was_down = 0;
}

int dex_active(void) { return D.open; }

static int npages(void) { return D.page == 0 ? 2 : dex_pages(D.sel[1]); }

static void tap(int x, int y)
{
    if (y < TOP) {
        if (x >= CLOSE_X) { D.open = 0; return; }
        if (x >= TAB0_X && x < TAB1_X - 2) { D.page = 0; D.detail = 0; }
        else if (x >= TAB1_X && x < TAB2_X - 2) { D.page = 1; D.detail = 0; }
        else if (x >= TAB2_X && x < TAB2_X + 48) { D.page = 2; D.detail = 0; }
        return;
    }
    if (y >= DF_H - BOT) { /* 底下一条：翻页、返回 */
        if (D.detail) {
            if (x >= DF_W - 50) { D.detail = 0; return; }
            if (D.page == 0 && G.nparty && x >= 100 && x < 188) { /* 换下一样装饰 */
                df_dino *d = &G.party[D.sel[0]];
                d->deco = (uint8_t)next_deco(d->deco);
                return;
            }
            if (x < 40) D.dpage = (D.dpage + npages() - 1) % npages();
            else if (x < 100) D.dpage = (D.dpage + 1) % npages();
        } else if (D.page == 1) {
            if (x < 40) D.top = D.top >= ROWS ? D.top - ROWS : 0;
            else if (x < 100 && D.top + ROWS < DF_NSPECIES) D.top += ROWS;
        }
        return;
    }
    if (D.detail) { D.dpage = (D.dpage + 1) % npages(); return; } /* 点正文也翻页 */
    if (D.page == 2) return;
    if (D.page == 0) {
        int rh = (DF_H - TOP - BOT - 2) / 6, i = (y - TOP - 2) / rh;
        if (i < 0 || i >= G.nparty) return;
        if (i == D.sel[0]) { D.detail = 1; D.dpage = 0; }
        D.sel[0] = i;
        return;
    }
    if (x < LIST_W) {
        int sp = D.top + (y - TOP - 2) / ROW_H;
        if (sp < 0 || sp >= DF_NSPECIES) return;
        if (sp == D.sel[1] && game_seen(sp)) { D.detail = 1; D.dpage = 0; }
        D.sel[1] = sp;
    } else if (game_seen(D.sel[1])) { D.detail = 1; D.dpage = 0; } /* 点右边大图 */
}

void dex_update(uint32_t dt, const df_touch *t)
{
    (void)dt;
    int down = t && t->down;
    if (down && !D.was_down) { D.dx = D.cx = t->x; D.dy = D.cy = t->y; }
    else if (down) { D.cx = t->x; D.cy = t->y; }
    else if (D.was_down) {
        int mx = D.cx - D.dx, my = D.cy - D.dy;
        if (abs(mx) + abs(my) < 12) tap(D.dx, D.dy);
        else if (D.page == 1 && !D.detail && abs(my) > abs(mx)) { /* 名单上下划 */
            D.top -= my / ROW_H;
            if (D.top > DF_NSPECIES - ROWS) D.top = DF_NSPECIES - ROWS;
            if (D.top < 0) D.top = 0;
        }
    }
    D.was_down = (uint8_t)down;
}

void dex_draw(uint32_t anim_ms)
{
    D.anim = anim_ms;
    gfx_rect(0, 0, DF_W, DF_H, PAPER);
    gfx_rect(0, TOP, DF_W, 1, INK);
    tab(TAB0_X, "伙伴", D.page == 0);
    tab(TAB1_X, "图鉴", D.page == 1);
    tab(TAB2_X, "克制", D.page == 2);
    gfx_rect(CLOSE_X, 2, 42, TOP - 3, WOOD);
    text_draw(CLOSE_X + 7, 2, "关闭", -1, CREAM, -1);
    if (D.page == 0) D.detail && G.nparty ? draw_party_detail() : draw_party_list();
    else if (D.page == 2) draw_chart();
    else D.detail ? draw_dex_detail() : draw_dex_list();
    /* 底下一条 */
    gfx_rect(0, DF_H - BOT, DF_W, BOT, WOOD);
    char line[64];
    if (D.detail) {
        wood_btn(4, DF_H - BOT + 2, 32, "←");
        wood_btn(42, DF_H - BOT + 2, 32, "→");
        snprintf(line, sizeof line, "%d/%d", D.dpage + 1, npages());
        text_draw_shadow(78, DF_H - BOT + 2, line, -1, CREAM, SHADOW, -1);
        if (D.page == 0 && G.nparty) { /* 换装饰 */
            snprintf(line, sizeof line, "装饰：%s", DF_DECOS[G.party[D.sel[0]].deco % DF_NDECOS].name);
            wood_btn(100, DF_H - BOT + 2, 88, line);
        }
        wood_btn(DF_W - 48, DF_H - BOT + 2, 44, "返回");
        return;
    }
    if (D.page == 1) {
        wood_btn(4, DF_H - BOT + 2, 32, "↑");
        wood_btn(42, DF_H - BOT + 2, 32, "↓");
        snprintf(line, sizeof line, "见过 %d · 收服 %d / %d", nseen(), ncaught(), DF_NSPECIES);
        text_draw_shadow(DF_W - 4 - text_width(line, -1), DF_H - BOT + 2, line, -1, CREAM, SHADOW, -1);
    } else if (D.page == 2) {
        text_draw_shadow(4, DF_H - BOT + 2, "搏击、调息两系不讲克制", -1, CREAM, SHADOW, -1);
    } else {
        text_draw_shadow(4, DF_H - BOT + 2, G.nparty ? "点一只看看，再点一下看详细" : "", -1, CREAM, SHADOW, -1);
    }
}

void dex_button_draw(int x, int y)
{
    gfx_rect(x + 1, y, 30, 17, WOOD);
    gfx_rect(x, y + 1, 32, 15, WOOD);
    gfx_rect(x + 2, y + 2, 28, 13, WOOD_HI);
    text_draw_shadow(x + 4, y + 1, "图鉴", -1, CREAM, SHADOW, -1);
}
