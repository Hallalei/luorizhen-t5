#!/usr/bin/env python3
"""把 assets/img 下的索引色 PNG 转成 C 数组，写到 core/gen/。

零依赖：自己解 PNG（只认 8 位索引色，duck-frontier 的美术管线只出这种）。
每张图存成：RGB565 调色板 + 每个色号的不透明度（0..255）+ 每像素一个字节的色号。
用法：python3 tools/png2c.py
"""
import os, re, struct, sys, zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'assets', 'img')
OUT = os.path.join(ROOT, 'core', 'gen')


def read_png(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n', path
    pos, idat, plte, trns = 8, b'', b'', b''
    w = h = 0
    while pos < len(d):
        n, = struct.unpack('>I', d[pos:pos + 4])
        typ = d[pos + 4:pos + 8]
        body = d[pos + 8:pos + 8 + n]
        pos += 12 + n
        if typ == b'IHDR':
            w, h, bd, ct, _, _, il = struct.unpack('>IIBBBBB', body)
            if bd != 8 or ct != 3 or il != 0:
                sys.exit(f'{path}: 只支持 8 位索引色、不交错的 PNG（bd={bd} ct={ct} il={il}）')
        elif typ == b'PLTE':
            plte = body
        elif typ == b'tRNS':
            trns = body
        elif typ == b'IDAT':
            idat += body
    raw = zlib.decompress(idat)
    px = bytearray(w * h)
    prev = bytearray(w)
    i = 0
    for y in range(h):
        f = raw[i]; i += 1
        line = bytearray(raw[i:i + w]); i += w
        for x in range(w):
            a = line[x - 1] if x else 0
            b = prev[x]
            c = prev[x - 1] if x else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pr) & 255
        px[y * w:(y + 1) * w] = line
        prev = line
    n = len(plte) // 3
    pal = [tuple(plte[k * 3:k * 3 + 3]) for k in range(n)]
    alpha = [trns[k] if k < len(trns) else 255 for k in range(n)]
    return w, h, pal, alpha, px


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def cname(rel):
    return 'img_' + re.sub(r'[^a-z0-9]+', '_', os.path.splitext(rel)[0].lower())


def main():
    os.makedirs(OUT, exist_ok=True)
    files = []
    for dp, _, fs in os.walk(SRC):
        for f in fs:
            if f.endswith('.png'):
                files.append(os.path.relpath(os.path.join(dp, f), SRC))
    files.sort()
    h_lines = ['/* 由 tools/png2c.py 生成，不手改 */', '#pragma once', '#include "df_gfx.h"', '']
    c_lines = ['/* 由 tools/png2c.py 生成，不手改 */', '#include "assets.h"', '']
    total = 0
    for rel in files:
        w, h, pal, alpha, px = read_png(os.path.join(SRC, rel))
        name = cname(rel)
        c_lines.append(f'static const uint16_t {name}_pal[{len(pal)}] = {{' +
                       ','.join(str(rgb565(*p)) for p in pal) + '};')
        c_lines.append(f'static const uint8_t {name}_alpha[{len(pal)}] = {{' +
                       ','.join(map(str, alpha)) + '};')
        c_lines.append(f'static const uint8_t {name}_px[{w * h}] = {{')
        for y in range(h):
            c_lines.append(','.join(map(str, px[y * w:(y + 1) * w])) + ',')
        c_lines.append('};')
        c_lines.append(f'const df_img {name} = {{{w}, {h}, {len(pal)}, {name}_pal, {name}_alpha, {name}_px}};')
        c_lines.append('')
        h_lines.append(f'extern const df_img {name}; /* {rel} {w}x{h} */')
        total += w * h + len(pal) * 3
    open(os.path.join(OUT, 'assets.h'), 'w').write('\n'.join(h_lines) + '\n')
    open(os.path.join(OUT, 'assets.c'), 'w').write('\n'.join(c_lines) + '\n')
    print(f'{len(files)} 张图，约 {total // 1024} KB 进固件')


if __name__ == '__main__':
    main()
