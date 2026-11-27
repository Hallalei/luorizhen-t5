export const PAL = {
  ink: '#36261a',
  shadow: '#d8ccb4',
  white: '#f7efe0',
  paper: '#f7efe0',
  paperDim: '#eadcc3',
  frame: '#4a2e1b',
  frame2: '#9a6438',
  frameIn: '#dcc7a1',
  cursor: '#d4542c',
  dim: '#8a7660',
  ink2: '#8a7660',
  gold: '#e0a030',
  hpG: '#48b868',
  green: '#48b868',
  hpY: '#e0a828',
  hpR: '#d84838',
  red: '#d84838',
  exp: '#4898d8',
  blue: '#4898d8',
};

const noop = () => {};
const stubCtx = typeof Proxy !== 'undefined'
  ? new Proxy({}, { get: (_, k) => (k === 'getImageData' ? () => ({ data: new Uint8ClampedArray(1024) }) : k === 'createImageData' ? (w, h) => ({ data: new Uint8ClampedArray(w * h * 4) }) : k === 'measureText' ? (s) => ({ width: String(s).length * 10 }) : noop) })
  : {};

export function createCanvas(w, h) {
  if (typeof document === 'undefined' || !document.createElement) {
    return { width: w, height: h, getContext: () => stubCtx };
  }
  const c = document.createElement('canvas');
  c.width = w;
  c.height = h;
  return c;
}

export function clear(ctx, w = 240, h = 160, color = PAL.paper) {
  ctx.fillStyle = color;
  ctx.fillRect(0, 0, w, h);
}

export function hexToRgb(h) {
  let s = String(h).replace('#', '');
  if (s.length === 3) s = s[0] + s[0] + s[1] + s[1] + s[2] + s[2];
  const n = parseInt(s, 16);
  return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
}

function rgbToHex(r, g, b) {
  return '#' + [r, g, b].map((v) => Math.max(0, Math.min(255, Math.round(v))).toString(16).padStart(2, '0')).join('');
}

function rgbToHsl(r, g, b) {
  r /= 255; g /= 255; b /= 255;
  const mx = Math.max(r, g, b);
  const mn = Math.min(r, g, b);
  let h = 0;
  let s = 0;
  const l = (mx + mn) / 2;
  if (mx !== mn) {
    const d = mx - mn;
    s = l > 0.5 ? d / (2 - mx - mn) : d / (mx + mn);
    if (mx === r) h = (g - b) / d + (g < b ? 6 : 0);
    else if (mx === g) h = (b - r) / d + 2;
    else h = (r - g) / d + 4;
    h *= 60;
  }
  return [h, s, l];
}

function hslToHex(h, s, l) {
  h = ((h % 360) + 360) % 360;
  s = Math.max(0, Math.min(1, s));
  l = Math.max(0, Math.min(1, l));
  const c = (1 - Math.abs(2 * l - 1)) * s;
  const x = c * (1 - Math.abs(((h / 60) % 2) - 1));
  const m = l - c / 2;
  let r = 0, g = 0, b = 0;
  if (h < 60) [r, g, b] = [c, x, 0];
  else if (h < 120) [r, g, b] = [x, c, 0];
  else if (h < 180) [r, g, b] = [0, c, x];
  else if (h < 240) [r, g, b] = [0, x, c];
  else if (h < 300) [r, g, b] = [x, 0, c];
  else [r, g, b] = [c, 0, x];
  return rgbToHex((r + m) * 255, (g + m) * 255, (b + m) * 255);
}

export function shift(hex, dl, ds, dh) {
  const [h, s, l] = rgbToHsl(...hexToRgb(hex));
  return hslToHex(h + dh, s + ds, l + dl);
}

export function tint(src, color) {
  const c = createCanvas(src.width, src.height);
  const g = c.getContext('2d');
  g.drawImage(src, 0, 0);
  g.globalCompositeOperation = 'source-in';
  g.fillStyle = color;
  g.fillRect(0, 0, c.width, c.height);
  return c;
}

export function flipX(src) {
  const c = createCanvas(src.width, src.height);
  const g = c.getContext('2d');
  g.translate(src.width, 0);
  g.scale(-1, 1);
  g.drawImage(src, 0, 0);
  return c;
}

export function half(src) {
  const c = createCanvas(Math.max(1, (src.width / 2) | 0), Math.max(1, (src.height / 2) | 0));
  const g = c.getContext('2d');
  g.imageSmoothingEnabled = false;
  g.drawImage(src, 0, 0, c.width, c.height);
  return c;
}

export function drawBox(ctx, x, y, w, h, o = {}) {
  ctx.fillStyle = o.outer || PAL.frame;
  ctx.fillRect(x + 1, y, w - 2, h);
  ctx.fillRect(x, y + 1, w, h - 2);
  ctx.fillStyle = o.accent || PAL.frame2;
  ctx.fillRect(x + 2, y + 1, w - 4, h - 2);
  ctx.fillRect(x + 1, y + 2, w - 2, h - 4);
  ctx.fillStyle = o.inner || PAL.frameIn;
  ctx.fillRect(x + 3, y + 3, w - 6, h - 6);
  ctx.fillStyle = o.bg || PAL.paper;
  ctx.fillRect(x + 4, y + 4, w - 8, h - 8);
}

export function drawNineSlice(ctx, img, x, y, w, h, b = 6) {
  if (!img || !img.width || !img.height || img.width < b * 2 || img.height < b * 2) {
    drawBox(ctx, x, y, w, h);
    return;
  }
  const sw = img.width;
  const sh = img.height;
  const cw = sw - b * 2;
  const ch = sh - b * 2;
  const mw = Math.max(0, w - b * 2);
  const mh = Math.max(0, h - b * 2);
  ctx.drawImage(img, 0, 0, b, b, x, y, b, b);
  ctx.drawImage(img, sw - b, 0, b, b, x + w - b, y, b, b);
  ctx.drawImage(img, 0, sh - b, b, b, x, y + h - b, b, b);
  ctx.drawImage(img, sw - b, sh - b, b, b, x + w - b, y + h - b, b, b);
  if (mw > 0) {
    ctx.drawImage(img, b, 0, cw, b, x + b, y, mw, b);
    ctx.drawImage(img, b, sh - b, cw, b, x + b, y + h - b, mw, b);
  }
  if (mh > 0) {
    ctx.drawImage(img, 0, b, b, ch, x, y + b, b, mh);
    ctx.drawImage(img, sw - b, b, b, ch, x + w - b, y + b, b, mh);
  }
  if (mw > 0 && mh > 0) {
    ctx.drawImage(img, b, b, cw, ch, x + b, y + b, mw, mh);
  }
}

export function drawFade(ctx, alpha, color = '#000', w = 240, h = 160) {
  if (alpha <= 0) return;
  ctx.globalAlpha = Math.min(1, alpha);
  ctx.fillStyle = color;
  ctx.fillRect(0, 0, w, h);
  ctx.globalAlpha = 1;
}
