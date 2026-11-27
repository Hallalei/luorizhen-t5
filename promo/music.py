# -*- coding: utf-8 -*-
# 宣发片配乐：一首原创的西部小调，55 秒，跟着分镜慢慢加厚，片尾收住。不卡点。
#   A 小调，96 BPM，一小节 2.5 秒，22 小节 = 55 秒。和弦走西部片常见的 Am-G-F-E（下行到属和弦）。
#   编制：拨弦吉他分解 + 口哨（长笛音色）旋律 + 低音 + 马蹄似的轻打点和沙锤 + 弦乐垫 + 片尾钟琴。
#   合成函数（拨弦、长笛、低音、钟琴、弦乐垫、鼓、混响、响度）抄自 games/promo/music-v7.py，那是这边自己写的。
# 运行：python3 promo/music.py → promo/work/配乐.wav（44.1kHz / 16bit / 立体声）
import os
import wave
import numpy as np
from scipy.signal import lfilter, butter, fftconvolve, resample_poly

SR = 44100
BEAT = 60 / 96
BAR = 4 * BEAT
NBARS = 22
TOTAL = NBARS * BAR
N = int(round(TOTAL * SR))
PADN = int(4 * SR)
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'work', '配乐.wav')
rng = np.random.default_rng(1127)
DRY = np.zeros((2, N + PADN))
WET = np.zeros((2, N + PADN))


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def T(bar, beat=0.0):
    return bar * BAR + beat * BEAT


def add(sig, t, g=1.0, pan=0.0, rev=0.2):
    i = int(round(t * SR))
    if sig.ndim == 1:
        l = np.cos((pan + 1) * np.pi / 4) * np.sqrt(2)
        r = np.sin((pan + 1) * np.pi / 4) * np.sqrt(2)
        s = np.stack([sig * l, sig * r])
    else:
        s = sig
    n = min(s.shape[1], DRY.shape[1] - i)
    if n <= 0 or i < 0:
        return
    DRY[:, i:i + n] += s[:, :n] * g
    if rev > 0:
        WET[:, i:i + n] += s[:, :n] * g * rev


def env(n, a=0.01, r=0.08):
    e = np.ones(n)
    na = max(1, min(n, int(a * SR)))
    nr = max(1, min(n, int(r * SR)))
    e[:na] = np.linspace(0, 1, na)
    e[-nr:] *= np.linspace(1, 0, nr)
    return e


# ---------- 音色（抄自 music-v7.py） ----------
def pluck(m, dur, bright=0.5):
    f = hz(m)
    n = int(dur * SR)
    P = int(round(SR / f))
    x = np.zeros(n)
    burst = rng.uniform(-1, 1, P)
    b, a = butter(1, min(0.99, (1500 + 6000 * bright) / (SR / 2)))
    x[:P] = lfilter(b, a, burst)
    g = 0.996 if m > 60 else 0.998
    den = np.zeros(P + 2)
    den[0] = 1
    den[P] = -g * 0.5
    den[P + 1] = -g * 0.5
    y = lfilter([1], den, x)
    ratio = f / (SR / (P + 0.5))
    y = np.interp(np.arange(n) * ratio, np.arange(n), y, right=0.0)
    return y * env(n, 0.001, 0.05)


def whistle(m, dur):
    """口哨：长笛音色去掉大半气声，颤音更慢更宽，音头带一点往上滑"""
    f = hz(m)
    n = int((dur + 0.12) * SR)
    t = np.arange(n) / SR
    vib = 1 + 0.006 * np.sin(2 * np.pi * 5.2 * t) * np.clip((t - 0.2) / 0.3, 0, 1)
    glide = 1 - 0.03 * np.exp(-t * 30)
    ph = 2 * np.pi * np.cumsum(f * vib * glide) / SR
    y = np.sin(ph) + 0.08 * np.sin(2 * ph)
    b, a = butter(2, [f * 0.9 / (SR / 2), min(0.99, f * 1.6 / (SR / 2))], 'band')
    br = lfilter(b, a, rng.normal(0, 1, n)) * 0.25
    e = np.ones(n)
    na = int(0.04 * SR)
    e[:na] = np.linspace(0, 1, na) ** 1.5
    nr = int(0.14 * SR)
    e[-nr:] *= np.linspace(1, 0, nr)
    return (y + br) * e * 0.42


def bass(m, dur):
    f = hz(m)
    n = int((dur + 0.06) * SR)
    t = np.arange(n) / SR
    y = np.sin(2 * np.pi * f * t) + 0.3 * np.sin(4 * np.pi * f * t) * np.exp(-t * 5) + 0.08 * np.sin(6 * np.pi * f * t) * np.exp(-t * 8)
    return y * env(n, 0.01, 0.08) * (0.75 + 0.25 * np.exp(-t * 2.5)) * 0.7


def glock(m, dur=1.6):
    f = hz(m)
    n = int(dur * SR)
    t = np.arange(n) / SR
    y = np.sin(2 * np.pi * f * t) + 0.35 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-t * 9) + 0.12 * np.sin(2 * np.pi * f * 5.4 * t) * np.exp(-t * 20)
    return y * np.exp(-t * 3.5) * env(n, 0.001, 0.06)


def strings(ms, dur, att=0.9, rel=1.4, cut=2000, width=0.6):
    n = int((dur + rel) * SR)
    t = np.arange(n) / SR
    out = np.zeros((2, n))
    b, a = butter(2, cut / (SR / 2))
    for ch in range(2):
        y = np.zeros(n)
        for m in ms:
            for dc in (-7, 0, 7):
                f = hz(m) * 2 ** ((dc + rng.uniform(-2, 2)) / 1200)
                vib = 1 + 0.002 * np.sin(2 * np.pi * (4.6 + rng.uniform(0, 0.8)) * t + rng.uniform(0, 6))
                ph = np.cumsum(f * vib) / SR + rng.uniform(0, 1)
                y += 2 * (ph % 1) - 1
        out[ch] = lfilter(b, a, y) / (3 * len(ms)) ** 0.5
    e = np.ones(n)
    na = int(att * SR)
    e[:na] = (1 - np.cos(np.linspace(0, np.pi, na))) / 2
    ns = int(dur * SR)
    e[ns:] *= np.exp(-np.arange(n - ns) / SR * (4.0 / rel))
    mid = (out[0] + out[1]) / 2
    side = (out[0] - out[1]) / 2 * width
    return np.stack([mid + side, mid - side]) * e * 0.5


def kick(v=1.0):
    n = int(0.28 * SR)
    t = np.arange(n) / SR
    f = 52 + 55 * np.exp(-t * 28)
    return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 11) * v * 0.8


def clop(v=1.0, pitch=900):
    """马蹄：木块似的短促一下"""
    n = int(0.07 * SR)
    t = np.arange(n) / SR
    b, a = butter(2, [pitch * 0.7 / (SR / 2), pitch * 2.2 / (SR / 2)], 'band')
    nz = lfilter(b, a, rng.normal(0, 1, n)) * np.exp(-t * 70)
    return (nz * 0.6 + 0.5 * np.sin(2 * np.pi * pitch * t) * np.exp(-t * 60)) * v


def shaker(v=1.0):
    n = int(0.09 * SR)
    t = np.arange(n) / SR
    b, a = butter(2, 5000 / (SR / 2), 'high')
    e = np.minimum(t / 0.012, 1) * np.exp(-t * 38)
    return lfilter(b, a, rng.normal(0, 1, n)) * e * v


# ---------- 和弦与旋律 ----------
# 和弦：低音、吉他分解用的音（从低到高）
CH = {
    'Am': (45, [57, 60, 64, 69]),
    'G':  (43, [55, 59, 62, 67]),
    'F':  (41, [53, 57, 60, 65]),
    'E':  (40, [56, 59, 64, 68]),
    'Dm': (38, [57, 62, 65, 69]),
}
PROG = ['Am', 'Am',                          # 0–1 引子：只有吉他
        'Am', 'G', 'F', 'E',                 # 2–5 A：口哨进来
        'Am', 'G', 'F', 'E',                 # 6–9 A'：马蹄和沙锤
        'Dm', 'Am', 'Dm', 'E', 'F', 'E',     # 10–15 B：往上走，弦乐垫、底鼓
        'Am', 'G', 'F', 'E',                 # 16–19 A 回来
        'Am', 'Am']                          # 20–21 收尾

# 旋律：(拍, MIDI, 拍长)，每句从句首小节算
A1 = [(0, 69, 1), (1, 76, 2), (3, 74, .5), (3.5, 72, .5),
      (4, 71, 1.5), (5.5, 67, .5), (6, 74, 2),
      (8, 72, 1), (9, 69, 1), (10, 65, 1), (11, 69, 1),
      (12, 68, 1), (13, 71, 1), (14, 76, 2)]
A2 = [(0, 69, 1), (1, 76, 2), (3, 74, .5), (3.5, 72, .5),
      (4, 71, 1.5), (5.5, 74, .5), (6, 79, 2),
      (8, 77, 1), (9, 76, 1), (10, 74, 1), (11, 72, 1),
      (12, 71, 2), (14, 68, 1), (15, 64, 1)]
B1 = [(0, 77, 1.5), (1.5, 76, .5), (2, 74, 2),
      (4, 76, 1), (5, 72, 1), (6, 69, 2),
      (8, 74, 1), (9, 77, 1), (10, 81, 2),
      (12, 80, 1.5), (13.5, 77, .5), (14, 76, 2),
      (16, 81, 1), (17, 79, 1), (18, 77, 1), (19, 76, 1),
      (20, 74, 1), (21, 71, 1), (22, 68, 2)]
A3 = A1[:-1] + [(14, 76, 1), (15, 71, 1)]
END = [(0, 69, 4)]


def mel(bar0, phrase, g=1.0):
    for b, m, d in phrase:
        add(whistle(m, d * BEAT), T(bar0, b), 0.55 * g, pan=0.05, rev=0.45)


def guitar(bars, g, dense=False):
    """吉他分解：每拍一下，低-中-高-中；dense 时加八分音符"""
    pat = (0, 1, 2, 3, 1, 2) if dense else (0, 2, 3, 2)
    step = 4 / len(pat)
    for k in bars:
        _, ms = CH[PROG[k]]
        for i, j in enumerate(pat):
            add(pluck(ms[j] - 12 if j == 0 else ms[j], 1.6, 0.35 + 0.1 * (i == 0)), T(k, i * step), g * (1.0 if i == 0 else 0.7), pan=-0.3, rev=0.25)


def bassline(bars, g):
    for k in bars:
        r = CH[PROG[k]][0]
        add(bass(r, 1.8 * BEAT), T(k, 0), g, rev=0.05)
        add(bass(r + 7, 0.9 * BEAT), T(k, 2), g * 0.8, rev=0.05)
        add(bass(r, 0.9 * BEAT), T(k, 3), g * 0.7, rev=0.05)


def trot(bars, g):
    """马蹄：每拍「哒-嗒」两下，左右轻轻分开"""
    for k in bars:
        for b in range(4):
            add(clop(1.0, 1100), T(k, b), g, pan=-0.25, rev=0.15)
            add(clop(0.6, 800), T(k, b + 0.5), g, pan=0.25, rev=0.15)
            add(shaker(0.7), T(k, b + 0.25), g * 0.6, pan=0.4, rev=0.1)
            add(shaker(0.5), T(k, b + 0.75), g * 0.5, pan=0.4, rev=0.1)


def pad(bars, g):
    for k in bars:
        _, ms = CH[PROG[k]]
        add(strings(ms[1:], BAR), T(k), g, rev=0.4)


guitar(range(0, 2), 0.55)
guitar(range(2, 10), 0.6)
guitar(range(10, 16), 0.62, dense=True)
guitar(range(16, 20), 0.6)
add(pluck(45, 4.0, 0.3), T(20), 0.7, pan=-0.3, rev=0.4)    # 收尾一下扫弦
for i, m in enumerate((57, 60, 64, 69)):
    add(pluck(m, 4.0, 0.4), T(20, 0.08 * i), 0.5, pan=-0.3, rev=0.4)

bassline(range(2, 20), 0.75)
add(bass(45, 2 * BAR), T(20), 0.7, rev=0.05)

trot(range(6, 16), 0.32)
trot(range(16, 20), 0.22)
for k in range(10, 20):
    add(kick(0.7), T(k, 0), 0.6, rev=0.02)
    add(kick(0.5), T(k, 2), 0.5, rev=0.02)

pad(range(10, 20), 0.35)
add(strings([57, 64, 69, 72], 2 * BAR, att=0.4, rel=2.0), T(20), 0.4, rev=0.5)

mel(2, A1)
mel(6, A2)
mel(10, B1, 1.05)
mel(16, A3)
mel(20, END, 0.9)
for i, m in enumerate((81, 84, 88, 93)):
    add(glock(m), T(20, 1 + 0.5 * i), 0.22, pan=0.3, rev=0.5)


# ---------- 混响、母带（抄自 music-v7.py） ----------
def make_ir(rt=2.0, seed=0):
    r = np.random.default_rng(seed)
    n = int(rt * 1.3 * SR)
    t = np.arange(n) / SR
    ir = r.normal(0, 1, n) * np.exp(-t * 6.9 / rt)
    b, a = butter(1, 2500 / (SR / 2))
    ir = ir * np.exp(-t * 1.0) + lfilter(b, a, ir) * (1 - np.exp(-t * 1.0)) * 2.0
    ir[:int(0.022 * SR)] = 0
    return ir / np.sqrt((ir ** 2).sum())


b, a = butter(2, [250 / (SR / 2), 7000 / (SR / 2)], 'band')
wl = fftconvolve(lfilter(b, a, WET[0]), make_ir(2.0, 1))[:WET.shape[1]]
wr = fftconvolve(lfilter(b, a, WET[1]), make_ir(2.0, 2))[:WET.shape[1]]
MIX = DRY + 0.5 * np.stack([wl, wr])
b, a = butter(2, 28 / (SR / 2), 'high')
MIX = lfilter(b, a, MIX, axis=1)[:, :N]
t = np.arange(N) / SR
MIX *= np.clip((TOTAL - t) / 2.5, 0, 1) ** 1.5      # 最后 2.5 秒淡出


def kfilter(x):
    fc, G, Q = 1681.974450955533, 3.999843853973347, 0.7071752369554196
    A = 10 ** (G / 40)
    w0 = 2 * np.pi * fc / SR
    al = np.sin(w0) / (2 * Q)
    cw = np.cos(w0)
    b1 = [A * ((A + 1) + (A - 1) * cw + 2 * np.sqrt(A) * al), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - 2 * np.sqrt(A) * al)]
    a1 = [(A + 1) - (A - 1) * cw + 2 * np.sqrt(A) * al, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - 2 * np.sqrt(A) * al]
    fc, Q = 38.13547087602444, 0.5003270373238773
    w0 = 2 * np.pi * fc / SR
    al = np.sin(w0) / (2 * Q)
    cw = np.cos(w0)
    b2 = [(1 + cw) / 2, -(1 + cw), (1 + cw) / 2]
    a2 = [1 + al, -2 * cw, 1 - al]
    return lfilter(b2, a2, lfilter(b1, a1, x, axis=-1), axis=-1)


def integrated_lufs(x):
    y = kfilter(x)
    blk, hop = int(0.4 * SR), int(0.1 * SR)
    ms = np.array([np.mean(y[:, i:i + blk] ** 2, axis=1).sum() for i in range(0, y.shape[1] - blk, hop)])
    lk = -0.691 + 10 * np.log10(ms + 1e-12)
    g = ms[lk > -70]
    rel = -0.691 + 10 * np.log10(g.mean()) - 10
    g = ms[(lk > -70) & (lk > rel)]
    return -0.691 + 10 * np.log10(g.mean())


def true_peak(x):
    return np.abs(resample_poly(x, 4, 1, axis=1)).max()


for _ in range(3):
    MIX *= 10 ** ((-14.0 - integrated_lufs(MIX)) / 20)
    pk = true_peak(MIX)
    if pk > 10 ** (-1.3 / 20):
        MIX = np.tanh(MIX / pk * 1.2) / np.tanh(1.2) * 10 ** (-1.3 / 20)   # 软削峰
MIX = np.clip(MIX, -1, 1)
os.makedirs(os.path.dirname(OUT), exist_ok=True)
pcm = (MIX.T * 32767).round().astype('<i2')
with wave.open(OUT, 'wb') as w:
    w.setnchannels(2)
    w.setsampwidth(2)
    w.setframerate(SR)
    w.writeframes(pcm.tobytes())
print('integrated %.2f LUFS, true peak %.2f dBTP, 长度 %.3f 秒' % (integrated_lufs(MIX), 20 * np.log10(true_peak(MIX)), MIX.shape[1] / SR))
print('写好了', OUT)
