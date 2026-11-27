# 宣发片合成：实拍做主线，字卡分幕，中间插几段游戏领奖画面，一首曲子铺到底。
# 分镜见 分镜.md。画幅 3:4，1080×1440，30 帧/秒。
#
# 用到的东西：
#   实拍      REAL 环境变量，或 promo/work/实拍.qt（竖拍 720×1280，带旋转标记，ffmpeg 自动转正）
#   游戏画面  promo/work/frames/<段>/f%04d.bmp（record.sh 录的，480×320）
#   配乐      promo/work/配乐.wav（music.py 合成）
#   像素字    promo/work/fusion-pixel-12px.ttf
# 运行：python3 promo/compose.py [--x264]   有 NVENC 用 NVENC，加 --x264 用 CPU 编码（本机试小样用）
# 成品：promo/work/落日镇-宣发.mp4
import os
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
WORK = os.path.join(HERE, 'work')
REAL = os.environ.get('REAL', os.path.join(WORK, '实拍.qt'))
FONT = os.path.join(WORK, 'fusion-pixel-12px.ttf')
MUSIC = os.path.join(WORK, '配乐.wav')
OUT = os.path.join(WORK, '落日镇-宣发.mp4')
W, H, FPS = 1080, 1440, 30
XF = 0.5          # 镜头之间溶解的秒数
TOTAL = 55.0      # 跟配乐一样长；片尾字卡的长度按这个补齐

CREAM = (243, 230, 200)
SUNSET = (240, 160, 64)
GREY = (170, 160, 140)

# 实拍竖着 720×1280，板子在中间：裁 720×960 的 3:4，放大到 1080×1440
REAL_CROP = 'crop=720:960:0:160'

# 分镜。('card', 字, 秒) / ('real', 起秒, 止秒, 小标题) / ('game', 段名, 起帧, 秒, 小标题) / ('end', 秒)
SHOTS = [
    ('card', '巴掌大的一块板子里，', 2.5),
    ('real', 2.0, 7.5, None),                     # 开场动画：落日镇夕阳，自带字幕
    ('card', '藏着一座恐龙小镇。', 2.5),
    ('real', 45.5, 49.5, '藏着一座恐龙小镇。'),      # 下火车，点对话
    ('real', 64.0, 68.5, '藏着一座恐龙小镇。'),      # 手指点哪，小鸭走哪
    ('card', '草丛里，总有点什么。', 2.5),
    ('real', 96.8, 100.0, '草丛里，总有点什么。'),    # 「草丛沙沙一响」野生恐龙窜出来
    ('real', 101.0, 104.0, '草丛里，总有点什么。'),   # 点招式
    ('real', 118.5, 122.5, '草丛里，总有点什么。'),   # 招式特效
    ('real', 131.3, 134.0, '草丛里，总有点什么。'),   # 效果拔群
    ('card', '打赢了，有赏。', 2.5),
    ('real', 90.0, 94.0, '打赢了，有赏。'),          # 新伙伴：3D 恐龙转着亮相
    ('game', 'win', 0, 3.2, '打赢了，有赏。'),       # 「胜利！」+ 银元
    ('real', 142.4, 145.6, '打赢了，有赏。'),         # 得到麻绳套索
    ('game', 'badge', 0, 3.8, '打赢了，有赏。'),     # 第五枚星章飞进槽 5/5
    ('card', '不联网，点哪走哪。', 2.5),
    ('real', 75.5, 79.5, '不联网，点哪走哪。'),       # 手指点着走进草丛
    ('end', None),
]


def font():
    return ImageFont.truetype(FONT, 12)


def text_img(s, scale, color):
    """一行像素字：按 12px 原尺寸画，再最近邻放大，边缘不糊。"""
    f = font()
    x0, y0, x1, y1 = f.getbbox(s)
    im = Image.new('RGBA', (x1 - x0 + 2, y1 - y0 + 2), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.fontmode = '1'
    d.text((1 - x0, 1 - y0), s, font=f, fill=color + (255,))
    return im.resize((im.width * scale, im.height * scale), Image.NEAREST)


def paste_center(base, im, cy):
    base.alpha_composite(im, ((W - im.width) // 2, cy - im.height // 2))


def card_png(name, s):
    im = Image.new('RGBA', (W, H), (0, 0, 0, 255))
    paste_center(im, text_img(s, 6, CREAM), H // 2)
    p = os.path.join(WORK, 'cards', name + '.png')
    im.convert('RGB').save(p)
    return p


def end_png():
    im = Image.new('RGBA', (W, H), (0, 0, 0, 255))
    paste_center(im, text_img('落日镇', 12, SUNSET), H // 2 - 120)
    paste_center(im, text_img('涂鸦 T5AI 开发板 · 3.5 寸触屏 · 离线能玩', 3, CREAM), H // 2 + 90)
    p = os.path.join(WORK, 'cards', 'end.png')
    im.convert('RGB').save(p)
    return p


def caption_png(name, s, on_game):
    """小标题：实拍上面压一条渐黑的顶栏再写字；游戏画面是黑底，字直接写在画面上方。"""
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    if on_game:
        paste_center(im, text_img(s, 4, CREAM), 300)
    else:
        band = Image.new('RGBA', (W, 260), (0, 0, 0, 0))
        d = ImageDraw.Draw(band)
        for y in range(260):
            a = 200 if y < 150 else int(200 * (260 - y) / 110)
            d.line([(0, y), (W, y)], fill=(0, 0, 0, a))
        im.alpha_composite(band, (0, 0))
        paste_center(im, text_img(s, 4, CREAM), 100)
    p = os.path.join(WORK, 'cards', name + '.png')
    im.save(p)
    return p


def durations():
    d = []
    for s in SHOTS:
        if s[0] == 'card':
            d.append(s[2])
        elif s[0] == 'real':
            d.append(round(s[2] - s[1], 3))
        elif s[0] == 'game':
            d.append(s[3])
        else:
            d.append(None)
    fixed = sum(x for x in d if x is not None) - XF * (len(d) - 1)
    d[d.index(None)] = round(TOTAL - fixed, 3)
    assert d[-1] >= 3.0, f'片尾只剩 {d[-1]} 秒，分镜太长了'
    return d


def main():
    os.makedirs(os.path.join(WORK, 'cards'), exist_ok=True)
    durs = durations()
    args, chains = [], []
    n_in = 0

    def add_input(*a):
        nonlocal n_in
        args.extend(a)
        n_in += 1
        return n_in - 1

    norm = f'fps={FPS},setsar=1,format=yuv420p,settb=AVTB'
    for k, (shot, dur) in enumerate(zip(SHOTS, durs)):
        kind = shot[0]
        if kind in ('card', 'end'):
            png = card_png(f'c{k:02d}', shot[1]) if kind == 'card' else end_png()
            i = add_input('-loop', '1', '-framerate', str(FPS), '-t', f'{dur}', '-i', png)
            chains.append(f'[{i}:v]{norm}[s{k}]')
            continue
        if kind == 'real':
            _, t0, t1, cap = shot
            i = add_input('-ss', f'{t0}', '-t', f'{dur}', '-i', REAL)
            base = f'[{i}:v]{REAL_CROP},scale={W}:{H}:flags=lanczos,fps={FPS},setsar=1'
            on_game = False
        else:
            _, seg, f0, _, cap = shot
            pat = os.path.join(WORK, 'frames', seg, 'f%04d.bmp')
            i = add_input('-framerate', str(FPS), '-start_number', str(f0), '-t', f'{dur}', '-i', pat)
            base = (f'[{i}:v]scale=960:640:flags=neighbor,'
                    f'pad={W}:{H}:60:{(H - 640) // 2 + 60}:black,fps={FPS},setsar=1')
            on_game = True
        if cap:
            c = add_input('-loop', '1', '-framerate', str(FPS), '-t', f'{dur}', '-i',
                          caption_png(f'cap{k:02d}', cap, on_game))
            chains.append(f'{base}[b{k}];[b{k}][{c}:v]overlay=0:0:shortest=1,{norm}[s{k}]')
        else:
            chains.append(f'{base},{norm}[s{k}]')

    # 一段接一段溶解；进出字卡走黑场，实拍之间直接叠化
    cur, length = 's0', durs[0]
    for k in range(1, len(SHOTS)):
        black = SHOTS[k][0] in ('card', 'end') or SHOTS[k - 1][0] in ('card', 'end')
        tr = 'fadeblack' if black else 'fade'
        off = length - XF
        chains.append(f'[{cur}][s{k}]xfade=transition={tr}:duration={XF}:offset={off:.3f}[x{k}]')
        cur, length = f'x{k}', length + durs[k] - XF
    # 片头从黑里淡入
    chains.append(f'[{cur}]fade=in:st=0:d=0.4[vout]')

    a = add_input('-i', MUSIC)
    chains.append(f'[{a}:a]atrim=0:{TOTAL},afade=out:st={TOTAL - 2.5}:d=2.5[aout]')

    x264 = '--x264' in sys.argv
    venc = (['-c:v', 'libx264', '-preset', 'medium', '-crf', '18'] if x264 else
            ['-c:v', 'h264_nvenc', '-preset', 'p6', '-tune', 'hq', '-rc', 'vbr', '-cq', '19', '-b:v', '0'])
    cmd = (['ffmpeg', '-nostdin', '-y', '-hide_banner', '-loglevel', 'warning', '-stats'] + args +
           ['-filter_complex', ';'.join(chains), '-map', '[vout]', '-map', '[aout]'] + venc +
           ['-pix_fmt', 'yuv420p', '-r', str(FPS), '-c:a', 'aac', '-b:a', '192k',
            '-t', f'{TOTAL}', '-movflags', '+faststart', OUT])
    print('镜头', len(SHOTS), '段，片尾', durs[-1], '秒，总长', round(length, 2), '秒')
    subprocess.run(cmd, check=True)
    print('成品：', OUT)


if __name__ == '__main__':
    main()
