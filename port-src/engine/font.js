import { createCanvas, tint, PAL } from './gfx.js';

const FAMILY = 'LZPixel';
let fontCss = `12px ${FAMILY}, "PingFang SC", "Microsoft YaHei", sans-serif`;
let yOff = 0;
let probe = null;
const masks = new Map();
const tinted = new Map();

async function makeFace(url) {
  if (typeof FontFace === 'undefined') throw new Error('FontFace unavailable');
  const ff = new FontFace(FAMILY, `url(${url})`);
  await ff.load();
  return ff;
}

export async function loadPixelFont(url) {
  if (typeof document === 'undefined') return;
  try {
    const ff = await Promise.race([
      makeFace(url),
      new Promise((_, rej) => setTimeout(() => rej(new Error('像素字体加载超时')), 8000)),
    ]);
    document.fonts.add(ff);
  } catch (e) {
    if (typeof console !== 'undefined') console.warn('像素字体加载失败，改用系统字体', e);
    fontCss = '12px "PingFang SC", "Microsoft YaHei", sans-serif';
  }
  probe = createCanvas(16, 16);
  const g = probe.getContext('2d', { willReadFrequently: true });
  g.font = fontCss;
  g.textBaseline = 'top';
  g.fillStyle = '#fff';
  g.clearRect(0, 0, 16, 16);
  g.fillText('国', 0, 0);
  const d = g.getImageData(0, 0, 16, 16).data;
  let top = 0;
  outer: for (let y = 0; y < 16; y++) {
    for (let x = 0; x < 16; x++) {
      if (d[(y * 16 + x) * 4 + 3] > 127) {
        top = y;
        break outer;
      }
    }
  }
  yOff = 1 - top;
  masks.clear();
  tinted.clear();
}

function mask(ch) {
  let m = masks.get(ch);
  if (m) return m;
  if (!probe) {
    const w = ch === ' ' ? 4 : /[\u0020-\u007e]/.test(ch) ? 6 : 12;
    m = { w, c: createCanvas(w, 14) };
    masks.set(ch, m);
    return m;
  }
  const g = probe.getContext('2d', { willReadFrequently: true });
  g.clearRect(0, 0, 16, 16);
  g.font = fontCss;
  g.textBaseline = 'top';
  g.fillStyle = '#fff';
  g.fillText(ch, 0, yOff);
  const w = Math.max(1, Math.round(g.measureText(ch).width));
  const src = g.getImageData(0, 0, 16, 14);
  const c = createCanvas(Math.max(w, 1), 14);
  const cg = c.getContext('2d');
  const out = cg.createImageData(c.width, 14);
  for (let y = 0; y < 14; y++) {
    for (let x = 0; x < c.width && x < 16; x++) {
      const a = src.data[(y * 16 + x) * 4 + 3];
      if (a > 110) {
        const k = (y * c.width + x) * 4;
        out.data[k] = out.data[k + 1] = out.data[k + 2] = 255;
        out.data[k + 3] = 255;
      }
    }
  }
  cg.putImageData(out, 0, 0);
  m = { w: ch === ' ' ? 4 : w, c };
  masks.set(ch, m);
  return m;
}

function glyph(ch, color) {
  const k = ch + color;
  let t = tinted.get(k);
  if (t) return t;
  const m = mask(ch);
  t = { w: m.w, c: tint(m.c, color) };
  tinted.set(k, t);
  return t;
}

export function measureText(s) {
  let w = 0;
  for (const ch of String(s)) w += mask(ch).w;
  return w;
}

export function drawText(ctx, s, x, y, color = PAL.ink, shadow = null) {
  if (!ctx) return x;
  s = String(s);
  let cx = Math.round(x);
  const cy = Math.round(y);
  for (const ch of s) {
    if (shadow) {
      const sg = glyph(ch, shadow);
      ctx.drawImage(sg.c, cx + 1, cy);
      ctx.drawImage(sg.c, cx, cy + 1);
      ctx.drawImage(sg.c, cx + 1, cy + 1);
    }
    const g = glyph(ch, color);
    ctx.drawImage(g.c, cx, cy);
    cx += g.w;
  }
  return cx;
}

export function drawTextRight(ctx, s, x, y, color, shadow) {
  return drawText(ctx, s, x - measureText(s), y, color, shadow);
}

export function drawTextCenter(ctx, s, x, y, color, shadow) {
  return drawText(ctx, s, x - measureText(s) / 2, y, color, shadow);
}

export function wrapText(s, maxW) {
  const lines = [];
  for (const para of String(s).split('\n')) {
    let line = '';
    let w = 0;
    const tokens = para.match(/[A-Za-z0-9.\-+%#@*/:]+|./gu) || [''];
    for (const t of tokens) {
      const tw = measureText(t);
      if (w + tw > maxW && line) {
        if (/^[。，、！？；：）」』》…—,.!?;:)]$/u.test(t) && line.length > 1) {
          const chars = Array.from(line);
          const last = chars.pop();
          lines.push(chars.join(''));
          line = last + t;
          w = measureText(line);
          continue;
        }
        if (tw > maxW) {
          for (const ch of t) {
            const cw = measureText(ch);
            if (w + cw > maxW) {
              lines.push(line);
              line = '';
              w = 0;
            }
            line += ch;
            w += cw;
          }
          continue;
        }
        lines.push(line.replace(/\s+$/, ''));
        line = '';
        w = 0;
        if (t === ' ') continue;
      }
      line += t;
      w += tw;
    }
    lines.push(line);
  }
  return lines;
}
