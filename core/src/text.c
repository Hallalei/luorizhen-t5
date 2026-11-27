/* 中文像素字。折行照原版 engine/font.js 的 wrapText；查字照 lv_font_conv 的做法按码位二分。 */
#include "df_text.h"
#include "df_gfx.h"
#include "df_core.h"
#include "font.h"
#include <string.h>

uint32_t text_next(const char **s, const char *end)
{
    const unsigned char *p = (const unsigned char *)*s;
    uint32_t c = *p++;
    int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
    if (more) c &= 0x3f >> more;
    while (more-- && (const char *)p < end && (*p & 0xc0) == 0x80) c = (c << 6) | (*p++ & 0x3f);
    *s = (const char *)p;
    return c;
}

static int find(uint32_t cp)
{
    int lo = 0, hi = DF_NGLYPHS - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (DF_GLYPHS[m].cp == cp) return m;
        if (DF_GLYPHS[m].cp < cp) lo = m + 1;
        else hi = m - 1;
    }
    return -1;
}

int text_glyph_w(uint32_t cp)
{
    int g = find(cp);
    return g < 0 ? 12 : DF_GLYPHS[g].w;
}

static const char *end_of(const char *s, int n) { return n < 0 ? s + strlen(s) : s + n; }

int text_width(const char *s, int n)
{
    const char *e = end_of(s, n);
    int w = 0;
    while (s < e) w += text_glyph_w(text_next(&s, e));
    return w;
}

int text_count(const char *s, int n)
{
    const char *e = end_of(s, n);
    int k = 0;
    while (s < e) { text_next(&s, e); k++; }
    return k;
}

static void glyph(int x, int y, uint32_t cp, uint16_t c)
{
    uint16_t *fb = gfx_fb();
    int g = find(cp);
    if (g < 0) { /* 字库里没有：画个框，一眼能看出来 */
        for (int i = 1; i < 11; i++) {
            if (x + i >= 0 && x + i < DF_W && y + 2 >= 0 && y + 12 < DF_H) {
                fb[(y + 2) * DF_W + x + i] = c;
                fb[(y + 12) * DF_W + x + i] = c;
            }
        }
        for (int j = 2; j <= 12; j++) {
            if (y + j >= 0 && y + j < DF_H && x + 1 >= 0 && x + 10 < DF_W) {
                fb[(y + j) * DF_W + x + 1] = c;
                fb[(y + j) * DF_W + x + 10] = c;
            }
        }
        return;
    }
    const uint16_t *rows = DF_GLYPH_ROWS + DF_GLYPHS[g].idx * DF_FONT_H;
    for (int r = 0; r < DF_FONT_H; r++) {
        int yy = y + r;
        uint16_t v = rows[r];
        if (!v || yy < 0 || yy >= DF_H) continue;
        for (int b = 0; v; b++, v = (uint16_t)(v << 1)) {
            if (!(v & 0x8000)) continue;
            int xx = x + b;
            if (xx >= 0 && xx < DF_W) fb[yy * DF_W + xx] = c;
        }
    }
}

int text_draw(int x, int y, const char *s, int n, uint16_t c, int max_chars)
{
    const char *e = end_of(s, n);
    while (s < e && max_chars != 0) {
        uint32_t cp = text_next(&s, e);
        glyph(x, y, cp, c);
        x += text_glyph_w(cp);
        if (max_chars > 0) max_chars--;
    }
    return x;
}

int text_draw_shadow(int x, int y, const char *s, int n, uint16_t c, uint16_t shadow, int max_chars)
{
    text_draw(x + 1, y, s, n, shadow, max_chars);
    text_draw(x, y + 1, s, n, shadow, max_chars);
    text_draw(x + 1, y + 1, s, n, shadow, max_chars);
    return text_draw(x, y, s, n, c, max_chars);
}

void text_draw_center(int cx, int y, const char *s, uint16_t c, uint16_t shadow)
{
    text_draw_shadow(cx - text_width(s, -1) / 2, y, s, -1, c, shadow, -1);
}

/* 放大 k 倍画（标题字）：每个点画成 k×k 的方块 */
int text_draw_big(int x, int y, const char *s, uint16_t c, int k)
{
    const char *e = end_of(s, -1);
    while (s < e) {
        uint32_t cp = text_next(&s, e);
        int g = find(cp);
        if (g >= 0) {
            const uint16_t *rows = DF_GLYPH_ROWS + DF_GLYPHS[g].idx * DF_FONT_H;
            for (int r = 0; r < DF_FONT_H; r++)
                for (int b = 0; b < 16; b++)
                    if (rows[r] & (0x8000 >> b)) gfx_rect(x + b * k, y + r * k, k, k, c);
        }
        x += text_glyph_w(cp) * k;
    }
    return x;
}

/* 不能放在行首的标点 */
static int no_head(uint32_t cp)
{
    static const uint32_t L[] = {0x3002, 0xff0c, 0x3001, 0xff01, 0xff1f, 0xff1b, 0xff1a, 0xff09, 0x300d,
                                 0x300f, 0x300b, 0x2026, 0x2014, ',', '.', '!', '?', ';', ':', ')'};
    for (unsigned i = 0; i < sizeof L / sizeof L[0]; i++)
        if (L[i] == cp) return 1;
    return 0;
}

/* 连着的英文数字算一个词，不从中间断开 */
static int word_char(uint32_t cp)
{
    return (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') || (cp >= '0' && cp <= '9') ||
           cp == '.' || cp == '-' || cp == '+' || cp == '%' || cp == '#' || cp == '@' || cp == '*' || cp == '/' || cp == ':';
}

int text_wrap(const char *s, int max_w, int *starts, int *lens, int cap)
{
    const char *base = s, *e = s + strlen(s);
    int n = 0, w = 0;
    const char *line = s, *last = NULL; /* last：这一行最后一个字的开头 */
    while (s < e && n < cap) {
        if (*s == '\n') {
            starts[n] = (int)(line - base); lens[n] = (int)(s - line); n++;
            s++; line = s; w = 0; last = NULL;
            continue;
        }
        /* 取一个词：一串英文数字，或者一个字 */
        const char *t0 = s;
        uint32_t cp = text_next(&s, e);
        int tw = text_glyph_w(cp);
        if (word_char(cp)) {
            const char *q = s;
            while (q < e) {
                const char *q0 = q;
                uint32_t c2 = text_next(&q, e);
                if (!word_char(c2)) { q = q0; break; }
                tw += text_glyph_w(c2);
            }
            if (tw <= max_w) s = q;
            else { s = t0; text_next(&s, e); tw = text_glyph_w(cp); }
        }
        if (w + tw > max_w && t0 > line) {
            if (no_head(cp) && last && last > line) {
                /* 标点不放行首：把上一行最后一个字带下来 */
                starts[n] = (int)(line - base); lens[n] = (int)(last - line); n++;
                line = last;
                w = text_width(last, (int)(s - last));
                continue;
            }
            starts[n] = (int)(line - base); lens[n] = (int)(t0 - line); n++;
            line = t0;
            w = 0;
            if (cp == ' ') { line = s; last = NULL; continue; }
        }
        last = t0;
        w += tw;
    }
    if (n < cap && (line < e || n == 0)) { starts[n] = (int)(line - base); lens[n] = (int)(e - line); n++; }
    return n;
}
