/* 中文像素字：字形是 tools/font2c.py 从像素字体里挑出来的，每个字 14 行高。
 * 字符串都是 UTF-8；n 是字节数，-1 表示到结尾。 */
#pragma once
#include <stdint.h>

#define TEXT_H 14

/* 读一个 UTF-8 字，返回码位，*s 往后挪 */
uint32_t text_next(const char **s, const char *end);
/* 一个字的前进宽度 */
int text_glyph_w(uint32_t cp);
int text_width(const char *s, int n);
/* 画字，返回画完后的 x；max_chars >= 0 时最多画这么多个字（打字机效果） */
int text_draw(int x, int y, const char *s, int n, uint16_t c, int max_chars);
/* 带影子：影子往右、往下、往右下各错一个像素（照原版 drawText） */
int text_draw_shadow(int x, int y, const char *s, int n, uint16_t c, uint16_t shadow, int max_chars);
/* 放大 k 倍画（标题字），返回画完后的 x */
int text_draw_big(int x, int y, const char *s, uint16_t c, int k);
/* 居中 */
void text_draw_center(int cx, int y, const char *s, uint16_t c, uint16_t shadow);
/* 字数 */
int text_count(const char *s, int n);

/* 折行：按 max_w 宽折，句首不放逗号句号这类标点（上一行最后一个字跟着挪下来）。
 * 每行写进 starts[i]、lens[i]（字节），返回行数，最多 cap 行。 */
int text_wrap(const char *s, int max_w, int *starts, int *lens, int cap);
