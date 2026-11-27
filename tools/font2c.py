#!/usr/bin/env python3
"""把像素字体里游戏用得到的字转成 C 数组，写到 core/gen/font.c、font.h。

分两步，构建那一步零依赖（板子构建用的是 TuyaOpen 自带的 Python，没装字体库）：
1. python3 tools/font2c.py --bake：把字体里 GB2312 的常用字（加上游戏文字用到的）画成位图，存进 assets/font/fusion-pixel-12px.bin（进仓库）。
   要 Pillow、fontTools、brotli。换字体或改画法时才跑。
2. python3 tools/font2c.py：从 .bin 里挑出 core/ 下所有 .c 文件字符串常量用到的字，
   加上 ASCII 和常用全角标点，写成 C。构建时自动跑。

字形照原版 engine/font.js 的画法：12 像素字号、每格 14 行高、「国」字顶在第 1 行；
关掉抗锯齿，一个像素一位。每个字存码位、前进宽度和 14 行位图（每行一个 uint16，最高位在左）。
查表照 lv_font_conv 的做法：按码位排好序，运行时二分查找。
.bin 格式：每个字 4 字节码位 + 1 字节宽 + 14×2 字节行，小端。
"""
import os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = os.path.join(ROOT, 'assets', 'font', 'fusion-pixel-12px-zh_hans.woff2')
BIN = os.path.join(ROOT, 'assets', 'font', 'fusion-pixel-12px.bin')
OUT = os.path.join(ROOT, 'core', 'gen')
REC = struct.Struct('<IB14H')
CELL_H = 14
EXTRA = '，。、！？；：「」『』（）《》…—·～“”‘’【】'



def used_chars():
    chars = set(chr(c) for c in range(0x20, 0x7f)) | set(EXTRA)
    lit = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
    for sub in ('src', 'data'):
        d = os.path.join(ROOT, 'core', sub)
        for fn in sorted(os.listdir(d)):
            if not fn.endswith('.c'):
                continue
            s = open(os.path.join(d, fn), encoding='utf-8').read()
            s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
            s = re.sub(r'//[^\n]*', '', s)
            for m in lit.finditer(s):
                chars.update(ch for ch in m.group(1) if ord(ch) >= 0x20)
    return sorted(chars, key=ord)


def bake():
    import io
    try:
        from fontTools.ttLib import TTFont
        from PIL import Image, ImageDraw, ImageFont
    except ImportError as e:
        sys.exit(f'--bake 要 Pillow、fontTools、brotli：{e}')
    tt = TTFont(FONT)
    tt.flavor = None
    buf = io.BytesIO()
    tt.save(buf)
    # 只收 GB2312 里的常用字，加上眼下游戏文字已经用到的（整套三万多字太大）
    need = set(ord(c) for c in used_chars())

    def keep(cp):
        if cp < 0x20 or 0xd800 <= cp < 0xe000:
            return False
        if cp < 0x7f or cp in need:
            return True
        try:
            chr(cp).encode('gb2312')
            return True
        except UnicodeEncodeError:
            return False
    cps = sorted(cp for cp in tt.getBestCmap() if keep(cp))
    buf.seek(0)
    font = ImageFont.truetype(buf, 12)

    def raster(ch, yoff):
        im = Image.new('1', (16, CELL_H), 0)
        dr = ImageDraw.Draw(im)
        dr.fontmode = '1'
        dr.text((0, yoff), ch, font=font, fill=1)
        return im

    # 「国」的最上一行对齐到第 1 行（照 font.js 的 yOff = 1 - top）
    im = raster('国', 0)
    top = next(y for y in range(CELL_H) if any(im.getpixel((x, y)) for x in range(16)))
    yoff = 1 - top
    out = bytearray()
    for cp in cps:
        ch = chr(cp)
        w = 4 if ch == ' ' else max(1, min(16, round(font.getlength(ch))))
        im = raster(ch, yoff)
        rows = []
        for y in range(CELL_H):
            v = 0
            for x in range(w):
                if im.getpixel((x, y)):
                    v |= 0x8000 >> x
            rows.append(v)
        out += REC.pack(cp, w, *rows)
    open(BIN, 'wb').write(out)
    print(f'font2c --bake: {len(cps)} 个字 → {BIN}（{len(out) // 1024} KB）')


def main():
    if '--bake' in sys.argv:
        return bake()
    data = open(BIN, 'rb').read()
    table = {}
    for off in range(0, len(data), REC.size):
        r = REC.unpack_from(data, off)
        table[r[0]] = (r[1], r[2:])
    chars = used_chars()
    missing = [ch for ch in chars if ord(ch) not in table]
    if missing:
        sys.exit('字库 .bin 里没有这些字（在装了字体库的电脑上跑 --bake 补进去）：' + ''.join(missing))

    rows, glyphs = [], []
    for ch in chars:
        w, rr = table[ord(ch)]
        glyphs.append((ord(ch), w, len(rows) // CELL_H))
        rows.extend(rr)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'font.h'), 'w') as f:
        f.write('/* tools/font2c.py 生成，别手改 */\n#pragma once\n#include <stdint.h>\n\n')
        f.write(f'#define DF_FONT_H {CELL_H}\n')
        f.write('typedef struct { uint32_t cp; uint8_t w; uint16_t idx; } df_glyph;\n')
        f.write('extern const df_glyph DF_GLYPHS[];\nextern const int DF_NGLYPHS;\n')
        f.write('extern const uint16_t DF_GLYPH_ROWS[]; /* 第 idx 个字从 idx*DF_FONT_H 开始 */\n')
    with open(os.path.join(OUT, 'font.c'), 'w') as f:
        f.write('/* tools/font2c.py 生成，别手改 */\n#include "font.h"\n\n')
        f.write(f'const int DF_NGLYPHS = {len(glyphs)};\n')
        f.write('const df_glyph DF_GLYPHS[] = {\n')
        for cp, w, i in glyphs:
            f.write(f'    {{0x{cp:x}, {w}, {i}}},\n')
        f.write('};\n\nconst uint16_t DF_GLYPH_ROWS[] = {\n')
        for i in range(0, len(rows), CELL_H):
            f.write('    ' + ','.join(f'0x{v:x}' for v in rows[i:i + CELL_H]) + ',\n')
        f.write('};\n')
    kb = (len(glyphs) * 8 + len(rows) * 2) / 1024
    print(f'font2c: {len(glyphs)} 个字，约 {kb:.0f} KB')


main()
