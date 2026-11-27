#!/usr/bin/env python3
"""各地图的风格素材：照美国西部真实景点，用代码一笔笔画成像素图，写到 assets/img/tiles/style_*.png，
再由 tools/png2c.py 转进固件。画法在 core/src/terrain.c 的「地图风格」那段。

- 红砂牧道 wild1 → 纪念碑谷：橙红沙地、砂岩边、平顶孤山（左右两块「连指手套」）、细高的石柱
- 后山 backhill → 黄石大棱镜温泉：泉心深蓝，往外一圈圈青、黄、橙、锈红，泉边灰白的钙华台地
- 白盐湾 hk_street → 博纳维尔盐滩：雪白的盐壳，凸起的六角裂纹；北边远山，南边锈断的铁轨
- 千层峡口 sz_street → 大峡谷：一层层颜色不同的岩层
- 白垩陨石坑 sz_lab → 亚利桑那陨石坑：一圈坑沿，坑壁一层层往下，平平的坑底

只用 numpy、Pillow。输出 8 位索引色 PNG（png2c.py 只认这种），色号 0 是透明。
用法：python3 tools/style-art.py
"""
import os
import re

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'assets', 'img', 'tiles')
TS = 16


def hexc(s):
    s = s.lstrip('#')
    return np.array([int(s[i:i + 2], 16) for i in (0, 2, 4)], np.uint8)


def map_rows(mid):
    """读 core/data/map_<mid>.c 里的 ROWS"""
    src = open(os.path.join(ROOT, 'core', 'data', f'map_{mid}.c'), encoding='utf-8').read()
    body = src[src.index('ROWS['):]
    body = body[body.index('{') + 1:body.index('};')]
    rows = []
    for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', body):
        rows.append(m.group(1).replace('\\"', '"').replace('\\\\', '\\'))
    return rows


class Canvas:
    """RGBA 画布；a=0 的像素存成透明"""

    def __init__(self, w, h):
        self.w, self.h = w, h
        self.rgb = np.zeros((h, w, 3), np.uint8)
        self.a = np.zeros((h, w), np.uint8)

    def put(self, x, y, c, wrap=False):
        if wrap:
            x %= self.w
            y %= self.h
        elif not (0 <= x < self.w and 0 <= y < self.h):
            return
        self.rgb[y, x] = c
        self.a[y, x] = 255

    def get(self, x, y, wrap=False):
        if wrap:
            return self.rgb[y % self.h, x % self.w]
        return self.rgb[y, x]

    def rect(self, x, y, w, h, c):
        for j in range(h):
            for i in range(w):
                self.put(x + i, y + j, c)

    def save(self, name):
        cols = {}
        idx = np.zeros((self.h, self.w), np.uint8)
        pal = [(0, 0, 0)]
        for y in range(self.h):
            for x in range(self.w):
                if self.a[y, x] == 0:
                    continue
                c = tuple(int(v) for v in self.rgb[y, x])
                if c not in cols:
                    cols[c] = len(pal)
                    pal.append(c)
                idx[y, x] = cols[c]
        assert len(pal) <= 256, f'{name}: {len(pal)} 色，超过 256'
        im = Image.fromarray(idx).convert('P') if False else Image.frombytes('P', (self.w, self.h), idx.tobytes())
        flat = [v for c in pal for v in c] + [0] * (768 - 3 * len(pal))
        im.putpalette(flat)
        path = os.path.join(OUT, name)
        im.save(path, transparency=0, bits=8, optimize=False)
        # png2c.py 只认 8 位：核一下 IHDR
        d = open(path, 'rb').read()
        assert d[24] == 8 and d[25] == 3, f'{name}: 不是 8 位索引色'
        print(f'{name}: {self.w}x{self.h}，{len(pal)} 色')


def tile_noise(w, h, cell, rng):
    """能首尾相接的平滑噪声，0..1"""
    gw, gh = w // cell, h // cell
    g = rng.random((gh, gw))
    out = np.zeros((h, w))
    for y in range(h):
        for x in range(w):
            fx, fy = x / cell, y / cell
            x0, y0 = int(fx) % gw, int(fy) % gh
            x1, y1 = (x0 + 1) % gw, (y0 + 1) % gh
            tx, ty = fx - int(fx), fy - int(fy)
            tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
            a = g[y0, x0] * (1 - tx) + g[y0, x1] * tx
            b = g[y1, x0] * (1 - tx) + g[y1, x1] * tx
            out[y, x] = a * (1 - ty) + b * ty
    return out


BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0


def shade(cols, v, x, y):
    """v 在 0..1，按四阶抖动挑一个颜色（cols 从暗到亮）"""
    n = len(cols)
    f = v * (n - 1)
    i = int(f)
    if i >= n - 1:
        return cols[-1]
    return cols[i + 1] if f - i > BAYER[y & 3, x & 3] else cols[i]


# ---------------------------------------------------------------- 纪念碑谷

SAND = [hexc(c) for c in ('#9a4524', '#b4552c', '#c66535', '#d47640', '#df8a52')]
SAGE = [hexc('#56603e'), hexc('#76825a'), hexc('#97a27a')]
ROCK = [hexc(c) for c in ('#4c1f14', '#6e2d1a', '#8c3b21', '#a84b2a', '#bf5d34', '#d27546', '#e2905d')]
VARNISH = hexc('#3f1d14')


def redsand_ground():
    rng = np.random.default_rng(11)
    c = Canvas(64, 64)
    n = tile_noise(64, 64, 16, rng) * 0.6 + tile_noise(64, 64, 8, rng) * 0.4
    for y in range(64):
        for x in range(64):
            c.put(x, y, shade(SAND[1:4], n[y, x], x, y))
    # 风吹出来的沙纹：斜斜的细亮线，底下一道暗边
    for k in range(7):
        y0 = k * 9 + rng.integers(0, 3)
        ph = rng.random() * 6.28
        for x in range(64):
            if (x + k * 5) % 23 > 17:
                continue
            y = int(y0 + 1.6 * np.sin(x / 64 * 2 * np.pi * 2 + ph))
            c.put(x, y, SAND[4], wrap=True)
            c.put(x, y + 1, SAND[0] if (x + y) % 3 == 0 else SAND[1], wrap=True)
    # 碎石子
    for _ in range(14):
        x, y = rng.integers(0, 64, 2)
        c.put(x, y, ROCK[1], wrap=True)
        c.put(x, y - 1, SAND[4], wrap=True)
    # 鼠尾草丛
    for _ in range(3):
        x0, y0 = rng.integers(0, 64, 2)
        for j in range(4):
            for i in range(-3 + (j == 0), 4 - (j == 0)):
                if abs(i) + (3 - j) > 4 or rng.random() < 0.2:
                    continue
                c.put(x0 + i, y0 + j, SAGE[2] if j == 0 else SAGE[1] if j < 3 else SAGE[0], wrap=True)
        for i in range(-2, 3):
            c.put(x0 + i, y0 + 4, SAND[0], wrap=True)
    c.save('style_redsand_64.png')


def rock_face(c, x0, y0, w, h, rng, lit_top=3):
    """砂岩面：上沿一道亮边，往下一层层横纹，夹着竖着的黑色岩漆"""
    for y in range(h):
        for x in range(w):
            band = ((y0 + y) // 4) % 3
            v = 0.66 - band * 0.16 - (x / w) * 0.1
            if y < lit_top:
                v = 0.95 if y else 0.3
            c.put(x0 + x, y0 + y, shade(ROCK[1:], v, x0 + x, y0 + y))
    for _ in range(w // 6):
        x = x0 + rng.integers(0, w)
        for y in range(y0 + lit_top, y0 + lit_top + rng.integers(3, h)):
            if y < y0 + h:
                c.put(x, y, ROCK[1])


def butte(c, ox, oy, w, h, rng, thumb):
    """平顶孤山（纪念碑谷的「连指手套」）：底下一圈碎石坡，上面直上直下的崖壁，半腰一道台阶，顶上一块平台；
    左边迎着太阳亮，右边背光暗。thumb=1 右边隔一道缝立一根细石柱（手套的大拇指）"""
    cx = ox + w // 2 - (6 if thumb else 0)
    top, ledge, foot = oy + 12, oy + 40, oy + h - 26

    def wall(y0, y1, half_top, half_bot):
        for y in range(y0, y1):
            t = (y - y0) / max(1, y1 - y0)
            half = int(half_top + (half_bot - half_top) * t)
            jl = int(1.2 * np.sin(y * 0.9)) - (rng.random() < 0.15)
            jr = int(1.2 * np.sin(y * 0.6 + 2))
            l, r = cx - half + jl, cx + half + jr
            for x in range(l, r):
                u = (x - l) / (r - l)
                band = ((y - oy) // 7) % 2
                v = 0.98 - u * 0.95 - band * 0.07
                if u > 0.62:
                    v = min(v, 0.22)
                c.put(x, y, shade(ROCK[1:], max(min(v, 1), 0), x, y))
            c.put(l - 1, y, ROCK[0])
            c.put(r, y, ROCK[0])
        return l, r

    # 碎石坡：梯形，越往下越宽
    for y in range(foot - 4, oy + h):
        t = (y - (foot - 4)) / (oy + h - (foot - 4))
        half = int(w * 0.22 + t * (w * 0.5 - 2 - w * 0.22))
        l, r = cx - half, cx + half + (6 if thumb else 0)
        for x in range(l, r):
            u = (x - l) / (r - l)
            v = 0.85 - u * 0.55 - t * 0.15
            c.put(x, y, shade(SAND[:5], max(min(v, 1), 0), x, y))
            if rng.random() < 0.05:
                c.put(x, y, ROCK[1 if u > 0.5 else 3])
        c.put(l, y, ROCK[1])
        c.put(r - 1, y, ROCK[0])
    wall(ledge, foot, w * 0.27, w * 0.30)          # 下半截，宽一点
    for x in range(cx - int(w * 0.27), cx + int(w * 0.27)):  # 台阶上沿
        c.put(x, ledge, ROCK[5] if x < cx else ROCK[3])
    wall(top, ledge, w * 0.22, w * 0.24)           # 上半截
    # 岩漆：几道细细的暗竖纹
    for _ in range(6):
        x = cx + rng.integers(-int(w * 0.2), int(w * 0.2))
        y0 = top + rng.integers(1, 6)
        for y in range(y0, y0 + rng.integers(8, 26)):
            if c.a[y, x]:
                c.put(x, y, ROCK[1] if x < cx else ROCK[0])
    # 顶上平台
    half = int(w * 0.22)
    for y in range(top - 5, top + 1):
        for x in range(cx - half - 1, cx + half + 1):
            c.put(x, y, ROCK[6] if y < top - 1 else ROCK[4])
    for x in range(cx - half - 1, cx + half + 1):
        c.put(x, top - 6, ROCK[1])
    for y in range(top - 6, top + 1):
        c.put(cx - half - 2, y, ROCK[1])
        c.put(cx + half + 1, y, ROCK[0])
    if thumb:
        tl = cx + int(w * 0.30) + 3
        tr = tl + 5
        for y in range(top + 14, foot):
            for x in range(tl, tr):
                v = 0.8 - (x - tl) * 0.18
                c.put(x, y, shade(ROCK[1:], max(v, 0), x, y))
            c.put(tl - 1, y, ROCK[0])
            c.put(tr, y, ROCK[0])
        for x in range(tl - 1, tr + 1):
            c.put(x, top + 13, ROCK[0])
        for x in range(tl, tr):
            c.put(x, top + 14, ROCK[5])


def spire(c, ox, oy, w, h, rng):
    """细高的石柱（图腾柱）：上细下粗一点，左亮右暗，底下一小撮碎石坡"""
    cx = ox + w // 2
    for y in range(oy + h - 7, oy + h):
        t = (y - (oy + h - 7)) / 7
        half = int(3 + t * (w // 2 - 3))
        for x in range(cx - half, cx + half):
            v = 0.8 - (x - (cx - half)) / (2 * half) * 0.6
            c.put(x, y, shade(SAND[:5], v, x, y))
        c.put(cx - half - 1, y, ROCK[1])
        c.put(cx + half, y, ROCK[0])
    for y in range(oy + 2, oy + h - 6):
        half = 2 + (y - oy) * 2 // h
        wob = int(0.8 * np.sin(y * 0.5))
        l, r = cx - half + wob, cx + half + wob
        for x in range(l, r):
            u = (x - l) / (r - l)
            v = 0.95 - u * 0.9 - (((y - oy) // 6) % 2) * 0.07
            c.put(x, y, shade(ROCK[1:], max(v, 0), x, y))
        c.put(l - 1, y, ROCK[0])
        c.put(r, y, ROCK[0])
    for x in range(cx - 2, cx + 2):
        c.put(x, oy + 1, ROCK[6])
        c.put(x, oy, ROCK[1])


def redrock_sheet():
    """纪念碑谷的一张图集：
    (0,0) 起 4 格 16×16 砂岩边；(64,0) 两根 24×48 石柱；(112,0) 两座 80×96 孤山（第二座带大拇指）"""
    rng = np.random.default_rng(5)
    c = Canvas(272, 96)
    for i in range(4):
        rock_face(c, i * 16, 0, 16, 16, rng)
    spire(c, 64, 0, 24, 48, rng)
    spire(c, 88, 4, 24, 44, rng)
    butte(c, 112, 0, 80, 96, rng, 0)
    butte(c, 192, 0, 80, 96, rng, 1)
    c.save('style_redrock.png')


# ---------------------------------------------------------------- 大棱镜温泉

PRISM = [hexc(c) for c in ('#1b4c93', '#2565b0', '#3a8fd0', '#5fbfc8', '#a9cf7a', '#e6c64a', '#e9a03a', '#d4742c', '#a64e26')]
SINTER = [hexc(c) for c in ('#a9a08a', '#c4bca6', '#d9d3c2', '#ebe7da')]
RUNOFF = [hexc('#b9622c'), hexc('#d98a3d'), hexc('#e8b45a')]


def smooth_mask(tiles, r):
    """格子遮罩放大到像素，再用方框模糊 + 取一半，拐角变圆"""
    m = np.kron(tiles.astype(float), np.ones((TS, TS)))
    k = 2 * r + 1
    pad = np.pad(m, r, mode='edge')
    cs = pad.cumsum(0).cumsum(1)
    cs = np.pad(cs, ((1, 0), (1, 0)))
    s = cs[k:, k:] - cs[:-k, k:] - cs[k:, :-k] + cs[:-k, :-k]
    return s / (k * k) > 0.5


def dist_inside(mask):
    """每个像素离遮罩边多远（像素，八方向近似）"""
    h, w = mask.shape
    INF = 10 ** 6
    d = np.where(mask, INF, 0).astype(np.int64)
    for y in range(h):
        for x in range(w):
            if d[y, x]:
                v = d[y, x]
                if y: v = min(v, d[y - 1, x] + 2, d[y - 1, x - 1] + 3 if x else INF, d[y - 1, x + 1] + 3 if x < w - 1 else INF)
                if x: v = min(v, d[y, x - 1] + 2)
                d[y, x] = v
    for y in range(h - 1, -1, -1):
        for x in range(w - 1, -1, -1):
            if d[y, x]:
                v = d[y, x]
                if y < h - 1: v = min(v, d[y + 1, x] + 2, d[y + 1, x + 1] + 3 if x < w - 1 else INF, d[y + 1, x - 1] + 3 if x else INF)
                if x < w - 1: v = min(v, d[y, x + 1] + 2)
                d[y, x] = v
    return d / 2.0


def prism_decal():
    rows = map_rows('backhill')
    cells = [(x, y) for y, r in enumerate(rows) for x, ch in enumerate(r) if ch in '~.' and 3 <= y <= 13]
    x0 = min(x for x, _ in cells); x1 = max(x for x, _ in cells) + 1
    y0 = min(y for _, y in cells); y1 = max(y for _, y in cells) + 1
    tw, th = x1 - x0, y1 - y0
    water = np.zeros((th, tw), bool); land = np.zeros((th, tw), bool); path = np.zeros((th, tw), bool)
    for y in range(th):
        for x in range(tw):
            ch = rows[y0 + y][x0 + x]
            water[y, x] = ch == '~'
            land[y, x] = ch == '.'
            path[y, x] = ch == ':'
    wm = smooth_mask(water, 6)
    um = smooth_mask(water | land, 5) & ~np.kron(path, np.ones((TS, TS), bool))
    d = dist_inside(wm)
    dl = dist_inside(~wm)  # 岸上离水多远
    h, w = wm.shape
    cyc, cxc = np.argwhere(wm).mean(0)
    c = Canvas(w, h)
    rng = np.random.default_rng(3)
    bands = [(0, 8), (2.5, 7), (5, 6), (8, 5), (11, 4), (14, 3), (18, 2), (24, 1), (34, 0)]
    for y in range(h):
        for x in range(w):
            if wm[y, x]:
                v = d[y, x] + np.sin(np.arctan2(y - cyc, x - cxc) * 5) * 0.8
                k = 8
                for lim, idx in bands:
                    if v >= lim:
                        k = idx
                # 带子交界抖一抖，不要一刀切
                if k > 0 and (BAYER[y & 3, x & 3] > 0.75) and any(abs(v - lim) < 0.8 for lim, _ in bands):
                    k = max(k - 1, 0)
                c.put(x, y, PRISM[k])
            elif um[y, x]:
                e = dl[y, x]
                v = 0.55 + 0.35 * np.sin(e * 0.9) * 0.3 + rng.random() * 0.25
                col = shade(SINTER, min(v, 1), x, y)
                if int(e) % 6 == 0 and e > 1:
                    col = SINTER[1]  # 一级级的钙华台阶
                # 从泉往外流的橙色细流
                ang = np.arctan2(y - cyc, x - cxc)
                if np.sin(ang * 9 + e * 0.15) > 0.82 and e < 26:
                    col = RUNOFF[0 if e < 6 else 1 if e < 16 else 2]
                elif e < 2.5:
                    col = RUNOFF[0]
                c.put(x, y, col)
    # 水面反光
    for _ in range(18):
        y, x = np.argwhere(wm)[rng.integers(0, int(wm.sum()))]
        if d[y, x] > 10:
            for i in range(3):
                c.put(x + i, y, hexc('#cfe9ff'))
    c.save('style_prism.png')
    print(f'  大棱镜贴在格子 ({x0},{y0})，{tw}x{th} 格')


# ---------------------------------------------------------------- 博纳维尔盐滩

SALT = [hexc(c) for c in ('#d9dde0', '#e9ebea', '#f3f3ee', '#fbfbf7')]
SALT_RIDGE, SALT_SHADOW = hexc('#ffffff'), hexc('#b9c3ca')


def salt_ground():
    """盐壳：一块块不规则的六角形，交界处凸起一道白棱，棱下一道蓝灰的影子；能首尾相接"""
    rng = np.random.default_rng(21)
    pts = []
    for j in range(4):
        for i in range(4):
            pts.append(((i + 0.5 * (j & 1)) * 16 + rng.uniform(-3, 3), j * 16 + rng.uniform(-3, 3)))
    c = Canvas(64, 64)
    n = tile_noise(64, 64, 16, rng)
    for y in range(64):
        for x in range(64):
            ds = []
            for px, py in pts:
                dx = (x - px + 32) % 64 - 32
                dy = (y - py + 32) % 64 - 32
                ds.append(dx * dx + dy * dy)
            ds.sort()
            gap = np.sqrt(ds[1]) - np.sqrt(ds[0])
            if gap < 1.0:
                c.put(x, y, SALT_RIDGE)
            elif gap < 2.2:
                c.put(x, y, SALT_SHADOW if (x + y) & 1 else SALT[0])
            else:
                c.put(x, y, shade(SALT[1:], 0.35 + n[y, x] * 0.6, x, y))
    for _ in range(10):  # 亮晶晶的盐粒
        x, y = rng.integers(0, 64, 2)
        c.put(x, y, SALT_RIDGE, wrap=True)
    c.save('style_salt_64.png')


MOUNT = [hexc(c) for c in ('#5d6478', '#737b90', '#8c94a8', '#a9b0c0')]
SKYLINE = hexc('#dbe6ee')


def salt_edges():
    """北边两排：远处的银岛山（蓝灰的山影）贴着盐滩；南边两排：锈断的铁路路基"""
    rows = map_rows('hk_street')
    w = len(rows[0]) * TS
    rng = np.random.default_rng(8)
    top = Canvas(w, 32)
    ridge = tile_noise(w, 32, 32, rng)[0] * 0.6 + tile_noise(w, 32, 8, rng)[0] * 0.4
    for x in range(w):
        peak = int(4 + ridge[x] * 14)
        for y in range(32):
            if y < peak:
                top.put(x, y, SKYLINE)
            elif y < 22:
                v = 1 - (y - peak) / max(1, 22 - peak)
                v = v * 0.5 + (0.3 if (x // 3 + y) % 9 < 4 else 0)  # 山坡的明暗条
                top.put(x, y, shade(MOUNT, min(v, 1), x, y))
            elif y < 26:
                top.put(x, y, MOUNT[3] if y == 22 else SALT[1])  # 山脚下一道亮线，是盐滩上的海市蜃楼
            else:
                top.put(x, y, shade(SALT[:3], 0.5 + (y - 26) * 0.08, x, y))
        top.put(x, peak, MOUNT[0])
    top.save('style_salt_top.png')

    bot = Canvas(w, 32)
    BAL = [hexc(c) for c in ('#7f776b', '#9b9385', '#b8b0a2', '#d2cbbd')]
    TIE, RUST, RUST2 = hexc('#5e412c'), hexc('#7c3f22'), hexc('#b0683a')
    for y in range(32):
        for x in range(w):
            v = 0.85 - y / 40 + rng.random() * 0.25
            bot.put(x, y, shade(BAL, max(min(v, 1), 0), x, y))
    for x in range(0, w, 6):  # 枕木
        if rng.random() < 0.15:
            continue
        for j in range(8, 17):
            for i in range(3):
                bot.put(x + i, j, TIE)
    broken = [(rng.integers(40, w - 60), rng.integers(18, 40)) for _ in range(4)]
    for ry in (10, 15):  # 两根铁轨，几段断了、翘起来
        for x in range(w):
            if any(b0 <= x < b0 + bl for b0, bl in broken):
                continue
            bot.put(x, ry, RUST2)
            bot.put(x, ry + 1, RUST)
    for b0, bl in broken:
        for i in range(10):
            bot.put(b0 + bl + i, 10 - i // 3, RUST2)
            bot.put(b0 + bl + i, 11 - i // 3, RUST)
    for y in range(24, 32):  # 路基底下落了一层盐
        for x in range(w):
            if rng.random() < (y - 22) / 10:
                bot.put(x, y, SALT[2])
    bot.save('style_salt_bot.png')


# ---------------------------------------------------------------- 大峡谷

DUST = [hexc(c) for c in ('#a87448', '#b88457', '#c79565', '#d4a574', '#dfb688')]
# 大峡谷从上往下的岩层：凯巴布灰白石灰岩、托罗威普黄褐、科科尼诺奶白砂岩、赫米特红页岩、
# 苏派红砂岩、红墙石灰岩（被上面染红）、塔皮茨褐砂岩；每层给一组从暗到亮的颜色
STRATA = [
    (3, ('#9c8c70', '#c2b28f', '#ddd0ae', '#ece2c6')),   # 凯巴布
    (2, ('#8e6a48', '#ae8660', '#c8a079')),              # 托罗威普
    (3, ('#a89470', '#d0bd95', '#e9dbb6')),              # 科科尼诺
    (3, ('#6e2f22', '#8f4330', '#a9573c')),              # 赫米特
    (5, ('#7c3524', '#9e4a2e', '#bb6340', '#cf7c52')),   # 苏派
    (5, ('#5e2c22', '#81402e', '#9c543c', '#b46a4c')),   # 红墙
    (3, ('#6f6a58', '#8a8670', '#a29e86')),              # 穆阿夫（灰绿）
    (3, ('#5f6650', '#78806a', '#939a82')),              # 光明天使页岩（灰绿）
    (3, ('#4a3226', '#634434', '#7c5a44')),              # 塔皮茨
    (2, ('#2e2430', '#43354a', '#5a4a60')),              # 毗湿奴片岩（紫黑）
]


def canyon_ground():
    """峡底的地：被风磨平的岩层露在脚下，一道道奶白、橙、锈红的横纹微微起伏，零星碎石"""
    rng = np.random.default_rng(21)
    c = Canvas(64, 64)
    small = tile_noise(64, 64, 8, rng)
    wob = tile_noise(64, 64, 16, rng)
    LAYERS = [  # 8 道纹，每道 8 像素，从亮到暗再回来，挨着的两道颜色接近
        ('#c99a6a', '#d8ad7c', '#e5c194'),
        ('#c38c5c', '#d29e6c', '#dfb282'),
        ('#b97a4c', '#c98b5a', '#d79d6a'),
        ('#a9643e', '#bb7449', '#ca8656'),
        ('#a05a3a', '#b26a44', '#c27b50'),
        ('#ad6c44', '#bf7e52', '#cd9060'),
        ('#b98454', '#c99664', '#d6a874'),
        ('#c49462', '#d3a674', '#e0b986'),
    ]
    LAYERS = [[hexc(k) for k in t] for t in LAYERS]
    for y in range(64):
        for x in range(64):
            yy = y + 2.5 * np.sin(2 * np.pi * x / 64) + (wob[y, x] - 0.5) * 4
            f = (yy % 64) / 8
            i = int(f) % 8
            t = f - int(f)
            v = 0.35 + small[y, x] * 0.4
            if t < 0.15:      # 每道纹顶上一线亮
                v += 0.35
            elif t > 0.85:    # 底下一线暗
                v -= 0.3
            c.put(x, y, shade(LAYERS[i], max(min(v, 1), 0), x, y))
    for _ in range(18):  # 碎石：亮顶暗底
        x, y = int(rng.integers(0, 64)), int(rng.integers(0, 64))
        c.put(x, y, DUST[4], wrap=True)
        c.put(x + 1, y, DUST[3], wrap=True)
        c.put(x, y + 1, DUST[0], wrap=True)
        c.put(x + 1, y + 1, DUST[0], wrap=True)
    c.save('style_canyon_64.png')


def strata_at(y):
    """崖面第 y 行（0..31）落在哪一层、在层里多深"""
    t = 0
    for i, (h, cols) in enumerate(STRATA):
        if y < t + h:
            return i, (y - t) / h
        t += h
    return len(STRATA) - 1, 1.0


def canyon_edges():
    """北边两排：一层层的岩壁，中间留一道窄峡往北去；南边一排：站在峡口边往下看，远处的岩层隔着一层蓝紫的雾"""
    rows = map_rows('sz_street')
    w = len(rows[0]) * TS
    gap = [i for i, ch in enumerate(rows[0]) if ch == '#']
    g0, g1 = gap[0] * TS, (gap[-1] + 1) * TS
    rng = np.random.default_rng(34)
    top = Canvas(w, 32)
    wig = tile_noise(w, 32, 16, rng)[0]       # 层界上下错一点
    groove = tile_noise(w, 32, 4, rng)[0]     # 竖着的冲沟
    groove2 = tile_noise(w, 32, 16, rng)[0]
    for x in range(w):
        dx = min(abs(x - g0), abs(x - g1))
        in_gap = g0 <= x < g1
        for y in range(32):
            if in_gap:
                # 窄峡：两边岩壁背阴，中间一道缝，越往北越窄、越暗
                mid = (g0 + g1) / 2
                half = 7 if y < 22 else 7 + (y - 22) * 1.4   # 缝口到底下才张开，接上沙路
                i, d = strata_at(y)
                cols = [hexc(k) for k in STRATA[i][1]]
                if abs(x + 0.5 - mid) < half:
                    floor = [hexc('#1e1418'), hexc('#3a2620')] + DUST[:3]
                    top.put(x, y, shade(floor, min(1, max(0, (y - 6) / 26)), x, y))
                else:
                    edge = abs(x + 0.5 - mid) - half
                    v = min(edge, 24) * 0.01 + (0.12 if d < 0.25 else 0)
                    top.put(x, y, shade(cols, v, x, y))
                continue
            yy = y + int((wig[x] - 0.5) * 3)
            i, d = strata_at(max(0, min(31, yy)))
            cols = [hexc(k) for k in STRATA[i][1]]
            v = 0.75 - d * 0.35                      # 每层顶上亮、底下暗
            v -= max(0, groove[x] - 0.6) * 1.4       # 冲沟
            v += (groove2[x] - 0.5) * 0.3
            if dx < 10:                              # 靠窄峡口的岩壁背阴
                v -= (10 - dx) * 0.04
            if d < 0.2 and i > 0:                    # 每层顶的台阶亮边
                v += 0.25
            top.put(x, y, shade(cols, max(min(v, 1), 0), x, y))
        # 崖脚碎石坡：底下几行掺进沙色
        for y in range(27, 32):
            if not in_gap and rng.random() < (y - 26) / 7:
                top.put(x, y, shade(DUST, rng.random() * 0.6, x, y))
    top.save('style_canyon_top.png')

    bot = Canvas(w, 16)
    HAZE = hexc('#5a4670')
    far = tile_noise(w, 32, 32, rng)[0]
    gro = tile_noise(w, 32, 4, rng)[0]
    RIVER = [hexc('#2f5a58'), hexc('#4f8478')]
    for x in range(w):
        for y in range(16):
            if y == 0:  # 脚下的崖沿：灰白石灰岩唇边，底下一道黑影
                bot.put(x, y, hexc(STRATA[0][1][3]))
            elif y == 1:
                bot.put(x, y, hexc(STRATA[0][1][1]))
            elif y == 2:
                bot.put(x, y, hexc('#2a1e24'))
            elif y >= 13:  # 谷底：暗处，有的地方露出一线河
                if y == 14 and far[x] < 0.5:
                    bot.put(x, y, RIVER[1 if (x // 3) % 2 else 0])
                else:
                    bot.put(x, y, hexc('#2e2430'))
            else:
                # 对面的崖壁：同样一层层，隔着雾偏蓝紫
                i, d = strata_at(int((y - 3) * 3.2))
                cols = [hexc(k) for k in STRATA[i][1]]
                v = 0.7 - d * 0.3 - max(0, gro[x] - 0.55) * 1.6
                c = shade(cols, max(min(v, 1), 0), x, y).astype(np.int32)
                k = 0.25 + 0.06 * (y - 3)  # 越往下越暗、越蓝紫
                bot.put(x, y, (c * (1 - k) + HAZE.astype(np.int32) * k * 0.8).astype(np.uint8))
    bot.save('style_canyon_bot.png')


# ---------------------------------------------------------------- 陨石坑

CHALK = [hexc(c) for c in ('#b3aa96', '#c8c0ab', '#d9d2c0', '#e6dfcc', '#f0eadb')]
RIMROCK = [hexc(c) for c in ('#5a3a2a', '#7a4e36', '#9a6a4a', '#b88a64', '#d2ad84', '#e6cfa8')]
BASALT = [hexc(c) for c in ('#1f1c20', '#2e2a2e', '#433e44', '#5b5560', '#7a7380', '#9a94a0')]
GLASS = [hexc('#3f6f60'), hexc('#6fa58c'), hexc('#b8e0c8')]


def crater_decal():
    """整张图一块：一圈坑沿（北壁看得到一层层岩层，东西两壁是坡，南边是坑沿的脊，留出出口），
    坑底是白垩，裂纹和亮晶晶的玻璃化碎屑；'8' '9' 那几排是黑色的火山岩岗"""
    rows = map_rows('sz_lab')
    th, tw = len(rows), len(rows[0])
    h, w = th * TS, tw * TS
    rng = np.random.default_rng(55)
    wall_t = np.array([[ch == '[' for ch in r] for r in rows])
    ridge_t = np.array([[ch in '89' for ch in r] for r in rows])
    wall = smooth_mask(wall_t, 10)
    c = Canvas(w, h)
    big = tile_noise(w, h, 32, rng)
    small = tile_noise(w, h, 8, rng)
    crack = tile_noise(w, h, 16, rng)
    # 离坑壁多远：坑底靠边暗一点，像个碗
    dist = dist_inside(~wall)
    for y in range(h):
        for x in range(w):
            if wall[y, x]:
                continue
            v = 0.45 + big[y, x] * 0.3 + small[y, x] * 0.2
            v -= max(0, 24 - dist[y, x] / 2) * 0.02
            if abs(crack[y, x] - 0.5) < 0.012:  # 干裂的细纹
                v = 0.05
            c.put(x, y, shade(CHALK, max(min(v, 1), 0), x, y))
    for _ in range(60):  # 玻璃化碎屑，一闪一闪
        x, y = int(rng.integers(16, w - 16)), int(rng.integers(16, h - 16))
        if wall[y, x]:
            continue
        c.put(x, y, GLASS[1])
        c.put(x + 1, y, GLASS[0])
        if rng.random() < 0.4:
            c.put(x, y - 1, GLASS[2])
    # 坑壁
    for y in range(h):
        for x in range(w):
            if not wall[y, x]:
                continue
            if y < 20 and 8 <= x < w - 8:
                # 北壁正对着看：一道道岩层，顶上灰白，往下红褐
                band = (y + int(small[y, x] * 3)) // 3
                v = 0.85 - band * 0.11 + (small[y, x] - 0.5) * 0.3
                v -= 0.25 if (y + int(small[y, x] * 3)) % 3 == 2 else 0
            elif y >= h - 16:
                # 南边坑沿：脊顶亮，靠坑里那面背光
                v = 0.25 + (y - (h - 16)) / 16 * 0.5 + (small[y, x] - 0.5) * 0.4
            elif x < w // 2:
                v = 0.55 + (small[y, x] - 0.5) * 0.5 + (x % 16) / 40   # 西壁朝东，亮
            else:
                v = 0.3 + (small[y, x] - 0.5) * 0.5 - ((x - (w - 16)) % 16) / 60  # 东壁背光
            c.put(x, y, shade(RIMROCK, max(min(v, 1), 0), x, y))
    # 坑壁和坑底交界：一溜碎石
    for y in range(h):
        for x in range(w):
            if not wall[y, x] and dist[y, x] <= 6 and rng.random() < 0.35:
                c.put(x, y, shade(RIMROCK, 0.3 + rng.random() * 0.4, x, y))
    # 出口：南边坑沿上一道坡路
    ex = [i for i, ch in enumerate(rows[-1]) if ch == '=']
    for y in range(h - 16, h):
        for x in range(ex[0] * TS + 2, (ex[-1] + 1) * TS - 2):
            c.put(x, y, shade(CHALK, 0.5 + (y % 4 == 0) * 0.3, x, y))
    # 火山岩岗：沿着那几排堆一串圆圆的黑石头，往上凸 6 像素显出高度，底下一道影子
    runs = []  # 每排里连着的几段，中间留的口子不画
    for ty in range(th):
        tx = 0
        while tx < tw:
            if ridge_t[ty, tx]:
                t0 = tx
                while tx < tw and ridge_t[ty, tx]:
                    tx += 1
                runs.append((ty, t0, tx))
            tx += 1
    for ty, t0, t1 in runs:
        x0, x1 = t0 * TS, t1 * TS
        x0 = max(x0, 8)
        x1 = min(x1, w - 8)
        y0 = ty * TS
        for x in range(x0, x1):  # 影子
            for y in (y0 + 14, y0 + 15):
                c.put(x, y + 1, CHALK[0])
        bx = x0 + 3
        while bx < x1 - 3:
            r = int(rng.integers(4, 8))
            cy = y0 + 13 - r
            cx = min(bx + r - 2, x1 - r)
            for y in range(cy - r, cy + r + 1):
                for x in range(cx - r, cx + r + 1):
                    dx, dy = (x - cx) / r, (y - cy) / r
                    if dx * dx + dy * dy > 1:
                        continue
                    lit = -dx * 0.4 - dy * 0.7  # 光从左上来
                    v = 0.35 + lit * 0.5 + (rng.random() - 0.5) * 0.15
                    c.put(x, y, shade(BASALT, max(min(v, 1), 0), x, y))
            if rng.random() < 0.5:  # 石缝里嵌着玻璃
                c.put(cx - 1, cy, GLASS[1])
            bx += r + int(rng.integers(1, 4))
    c.save('style_crater.png')


def main():
    redsand_ground()
    redrock_sheet()
    prism_decal()
    salt_ground()
    salt_edges()
    canyon_ground()
    canyon_edges()
    crater_decal()


if __name__ == '__main__':
    main()
