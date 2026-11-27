import { PAL, drawBox, drawNineSlice, shift } from './gfx.js';
import * as core from './core.js';
const { input, pointer, scenes, getFrame } = core;
import { drawText, drawTextCenter, measureText, wrapText } from './font.js';
import { getImage, getPortraitSprite, getHudIcon } from './sprites.js';
import { audio } from './audio.js';

export const COL = PAL;

let speakerResolver = null;
export function registerSpeakerResolver(fn) {
  speakerResolver = fn;
}

export function drawPanel(ctx, x, y, w, h, opts) {
  drawBox(ctx, x, y, w, h, opts);
}
export { drawBox };

export function drawWoodPanel(ctx, x, y, w, h) {
  const img = getImage('nine_wood');
  if (img && img.width >= 21) {
    drawNineSlice(ctx, img, x, y, w, h, 7);
    return;
  }
  drawBox(ctx, x, y, w, h, { outer: '#3a2214', accent: '#9a5f32', inner: '#6c3e20', bg: '#7c4c28' });
}

export function drawPaperPanel(ctx, x, y, w, h) {
  const img = getImage('nine_paper');
  if (img && img.width >= 21) {
    drawNineSlice(ctx, img, x, y, w, h, 7);
    return;
  }
  drawBox(ctx, x, y, w, h, { outer: '#4a2e1b', accent: '#b8824c', inner: '#e2cca4', bg: '#f7ead0' });
}

export function drawHearts(ctx, x, y, filled = 0, total = 10) {
  const fullImg = getImage('hud_icons');
  const hasIcons = !!(fullImg && fullImg.width >= 18 * 16);
  for (let i = 0; i < total; i++) {
    const hx = x + i * 6;
    const on = i < filled;
    if (hasIcons) {
      ctx.drawImage(getHudIcon(on ? 16 : 17), 0, 0, 16, 16, hx, y, 6, 6);
    } else {
      ctx.fillStyle = on ? '#d83a34' : '#b8a084';
      ctx.fillRect(hx + 1, y, 2, 1);
      ctx.fillRect(hx + 4, y, 2, 1);
      ctx.fillRect(hx, y + 1, 6, 2);
      ctx.fillRect(hx + 1, y + 3, 4, 1);
      ctx.fillRect(hx + 2, y + 4, 2, 1);
    }
  }
}

export function cursor(ctx, x, y) {
  ctx.fillStyle = PAL.cursor;
  for (let i = 0; i < 4; i++) ctx.fillRect(x + i, y + i, 1, 8 - i * 2);
}

export function downArrow(ctx, x, y) {
  if ((getFrame() >> 4) % 2) y += 1;
  ctx.fillStyle = PAL.cursor;
  for (let i = 0; i < 4; i++) ctx.fillRect(x + i, y + i, 7 - i * 2, 1);
}

function paginateWidth(text, maxW, maxLines = 3) {
  const fits = (s) => wrapText(s.replace(/^\n+|\n+$/g, ''), maxW).length <= maxLines;
  const out = [];
  const pack = (parts, deeper) => {
    let acc = '';
    const flush = () => {
      if (acc.replace(/\n/g, '') !== '') out.push(wrapText(acc.replace(/^\n+|\n+$/g, ''), maxW));
      acc = '';
    };
    for (const p of parts) {
      if (fits(acc + p)) {
        acc += p;
        continue;
      }
      flush();
      if (fits(p)) acc = p;
      else if (deeper) deeper(p);
      else {
        const ls = wrapText(p.replace(/\n/g, ''), maxW);
        for (let i = 0; i < ls.length; i += maxLines) out.push(ls.slice(i, i + maxLines));
      }
    }
    flush();
  };
  const sent = String(text).match(/[^。！？!?…\n]*[。！？!?…]+[」』）)]*\n?|[^。！？!?…\n]+\n?|\n/g) || [String(text)];
  pack(sent, (p) => pack(p.match(/[^，；、,;]*[，；、,;]+|[^，；、,;]+/g) || [p], null));
  return out;
}

function resolveDialogSpeaker(rawText, opts) {
  let body = String(rawText || '');
  let spInfo = null;
  if (opts.portrait != null || opts.name) {
    const info = speakerResolver && opts.name ? speakerResolver(opts.name) : null;
    const spName = opts.name || (info && info.name) || '';
    if (spName && body.startsWith(spName + '：')) body = body.slice(spName.length + 1);
    spInfo = Object.assign({}, info || {}, {
      name: spName,
      portraitRow: opts.portrait != null ? opts.portrait : (info ? info.portraitRow : null),
      hearts: opts.hearts != null ? opts.hearts : (info ? info.hearts : null),
      expr: opts.expr != null ? opts.expr : (info ? info.expr : 0),
    });
  } else {
    const m = /^([^：\n]{1,6})：([\s\S]*)$/.exec(body);
    if (m && speakerResolver) {
      const info = speakerResolver(m[1]);
      if (info) {
        spInfo = Object.assign({}, info, opts.expr != null ? { expr: opts.expr } : {});
        body = m[2];
      }
    }
  }
  return { body, spInfo };
}

class DialogScene {
  constructor(text, opts = {}) {
    this.aboveFade = true;
    this.opts = opts;
    const { body, spInfo } = resolveDialogSpeaker(text, opts);
    this.spInfo = spInfo;
    const hasPortrait = !!(spInfo && spInfo.portraitRow != null);
    const W = core.W;
    const isNarrow = W < 260;
    const boxW = isNarrow ? Math.max(180, W - 12) : Math.min(W - 8, hasPortrait ? 340 : 300);
    const textW = (hasPortrait && !isNarrow) ? boxW - 88 : boxW - 22;
    const maxLines = (hasPortrait || isNarrow) ? 3 : 2;
    const lines = wrapText(body, textW);
    this.pages = lines.length <= maxLines ? [lines] : paginateWidth(body, textW, maxLines);
    this.page = 0;
    this.chars = 0;
    this.done = null;
  }

  update() {
    const page = this.pages[this.page] || [''];
    const total = page.join('').length;
    const hitA = input.pressed('a') || input.pressed('b') || pointer.clicked;
    if (pointer.clicked) pointer.consume();
    if (this.chars < total) {
      this.chars += input.held('a') || input.held('b') || hitA ? 4 : 1;
      if (getFrame() % 3 === 0) audio.playSfx('blip');
      return;
    }
    if (this.opts.keep && this.page === this.pages.length - 1) {
      if (this.done) {
        const d = this.done;
        this.done = null;
        d();
      }
      return;
    }
    if (hitA) {
      audio.playSfx('tick');
      if (this.page < this.pages.length - 1) {
        this.page++;
        this.chars = 0;
      } else {
        scenes.pop(this);
        if (this.done) this.done();
      }
    }
  }

  draw(ctx) {
    const W = core.W;
    const H = core.H;
    const safeArea = core.safeArea;
    const sp = this.spInfo;
    const hasPortrait = !!(sp && sp.portraitRow != null);
    const isNarrow = W < 260;
    const boxW = isNarrow ? Math.max(180, W - 12) : Math.min(W - 8, hasPortrait ? 340 : 300);
    const boxH = isNarrow ? 74 : (hasPortrait ? 82 : 52);
    const bx = Math.floor((W - boxW) / 2);
    const by = H - boxH - Math.max(4, (safeArea ? safeArea.bottom : 0) + 4);

    if (hasPortrait && isNarrow) {
      drawPaperPanel(ctx, bx, by, boxW, boxH);
      const page = this.pages[this.page] || [''];
      let left = Math.floor(this.chars);
      page.forEach((ln, i) => {
        const s = ln.slice(0, Math.max(0, left));
        left -= ln.length;
        drawText(ctx, s, bx + 10, by + 10 + i * 17, PAL.ink, PAL.shadow);
      });
      if (this.chars >= page.join('').length && !this.opts.keep) {
        downArrow(ctx, bx + boxW - 14, by + boxH - 11);
      }

      const cardW = 70;
      const cardH = 76;
      const cx = bx + boxW - cardW - 2;
      const cy = by - cardH + 2;
      drawWoodPanel(ctx, cx, cy, cardW, cardH);
      const px = cx + 11;
      const py = cy + 5;
      ctx.fillStyle = '#eadcc3';
      ctx.fillRect(px - 1, py - 1, 50, 50);
      ctx.drawImage(getPortraitSprite(sp.portraitRow, sp.expr || 0), 0, 0, 48, 48, px, py, 48, 48);
      if (sp.hearts != null) {
        const hearts = Math.max(0, Math.min(10, sp.hearts | 0));
        const hx = cx + Math.floor((cardW - 60) / 2);
        drawHearts(ctx, hx, cy + 55, hearts, 10);
      }
      if (sp.name) {
        drawTextCenter(ctx, sp.name, cx + cardW / 2, cy + 62, '#fff8ea', '#3a2214');
      }
    } else if (hasPortrait) {
      const pW = 72;
      const tW = boxW - pW - 4;
      drawPaperPanel(ctx, bx, by, tW, boxH);
      drawWoodPanel(ctx, bx + tW + 4, by, pW, boxH);

      const page = this.pages[this.page] || [''];
      let left = Math.floor(this.chars);
      page.forEach((ln, i) => {
        const s = ln.slice(0, Math.max(0, left));
        left -= ln.length;
        drawText(ctx, s, bx + 10, by + 10 + i * 16, PAL.ink, PAL.shadow);
      });
      if (this.chars >= page.join('').length && !this.opts.keep) {
        downArrow(ctx, bx + tW - 14, by + boxH - 11);
      }

      const px = bx + tW + 16;
      const py = by + 5;
      ctx.fillStyle = '#eadcc3';
      ctx.fillRect(px - 1, py - 1, 50, 50);
      ctx.drawImage(getPortraitSprite(sp.portraitRow, sp.expr || 0), 0, 0, 48, 48, px, py, 48, 48);

      if (sp.hearts != null) {
        const hearts = Math.max(0, Math.min(10, sp.hearts | 0));
        const hx = bx + tW + 4 + Math.floor((pW - 60) / 2);
        drawHearts(ctx, hx, by + 56, hearts, 10);
      }
      if (sp.name) {
        drawTextCenter(ctx, sp.name, bx + tW + 4 + pW / 2, by + 64, '#fff8ea', '#3a2214');
      }
    } else {
      drawPaperPanel(ctx, bx, by, boxW, boxH);
      const page = this.pages[this.page] || [''];
      let left = Math.floor(this.chars);
      page.forEach((ln, i) => {
        const s = ln.slice(0, Math.max(0, left));
        left -= ln.length;
        drawText(ctx, s, bx + 10, by + 10 + i * 16, PAL.ink, PAL.shadow);
      });
      if (sp && sp.name) {
        const w = measureText(sp.name) + 14;
        drawWoodPanel(ctx, bx + 4, by - 18, w, 20);
        drawText(ctx, sp.name, bx + 11, by - 14, '#fff8ea', '#3a2214');
      }
      if (this.chars >= page.join('').length && !this.opts.keep) {
        downArrow(ctx, bx + boxW - 14, by + boxH - 11);
      }
    }
    if (this.opts.over) this.opts.over(ctx);
  }
}

export function sayDialog(text, opts) {
  return new Promise((res) => {
    const d = new DialogScene(text, opts);
    d.done = res;
    scenes.push(d);
  });
}

const ICON_W = 13;
const itemW = (s) => (typeof s === 'string' ? measureText(s) : measureText(s.label) + (s.icon ? ICON_W : 0));

class ChoiceScene {
  constructor(items, o = {}) {
    this.aboveFade = true;
    this.items = items;
    this.o = o;
    this.i = o.index || 0;
    this.maxRows = o.maxRows || 6;
    this.done = null;
  }

  _layout() {
    const W = core.W;
    const H = core.H;
    const safeArea = core.safeArea;
    const isNarrow = W < 260;
    const titleW = this.o.title ? measureText(this.o.title) + 22 : 0;
    const rawW = Math.max(titleW, ...this.items.map(itemW)) + 28;
    const w = isNarrow ? Math.min(W - 14, Math.max(rawW, Math.round(W * 0.90))) : Math.min(W - 12, this.o.w || rawW);
    const x = this.o.x != null ? this.o.x : Math.floor((W - w) / 2);

    const rows = this.items.map((s) => {
      const label = typeof s === 'string' ? s : s.label;
      const icon = typeof s === 'object' && s.icon;
      const avail = Math.max(72, w - 26 - (icon ? ICON_W : 0));
      const lines = wrapText(label, avail).slice(0, 3);
      if (!lines.length) lines.push('');
      const minH = isNarrow ? 20 : 16;
      const h = Math.max(minH, lines.length * 14 + (lines.length > 1 ? 6 : 4));
      return { s, lines, h, icon, dis: typeof s === 'object' && s.disabled };
    });

    const vis = Math.min(this.items.length, this.maxRows);
    const start = Math.max(0, Math.min(this.items.length - vis, this.i - Math.floor(vis / 2)));
    let h = 12;
    for (let k = 0; k < vis; k++) h += rows[start + k].h;

    const sb = safeArea ? safeArea.bottom : 0;
    const st = safeArea ? safeArea.top : 0;
    let promptLines = [];
    let promptH = 0;
    const promptW = isNarrow ? W - 12 : Math.min(W - 12, 320);
    if (this.o.prompt) {
      promptLines = wrapText(this.o.prompt, promptW - 20).slice(0, isNarrow ? 4 : 3);
      promptH = Math.max(46, promptLines.length * 14 + 14);
    }
    const topBound = (this.o.title ? 24 : 8) + st;
    const availH = H - sb - (promptH ? promptH + 8 : 8);
    const baseY = this.o.prompt ? H - sb - promptH - h - 6 : Math.floor((topBound + availH - h) / 2);
    const y = this.o.y != null ? this.o.y : Math.max(topBound, baseY);
    return { W, H, isNarrow, w, h, x, y, rows, vis, start, sb, promptW, promptH, promptLines };
  }

  _pickCurrent() {
    const pick = this.items[this.i];
    if (typeof pick === 'object' && pick.disabled) {
      audio.playSfx('buzz');
      return;
    }
    audio.playSfx('ok');
    scenes.pop(this);
    this.done(this.i);
  }

  update() {
    const n = this.items.length;
    const lay = this._layout();

    if (pointer.moved || pointer.clicked) {
      let ry = lay.y + 6;
      for (let k = 0; k < lay.vis; k++) {
        const row = lay.rows[lay.start + k];
        if (pointer.hit(lay.x + 4, ry - 1, lay.w - 8, row.h)) {
          this.i = lay.start + k;
          if (pointer.clicked) {
            pointer.consume();
            this._pickCurrent();
            return;
          }
        }
        ry += row.h;
      }
      if (pointer.clicked) {
        pointer.consume();
        if (this.o.cancel !== null && this.o.cancellable !== false) {
          audio.playSfx('back');
          scenes.pop(this);
          this.done(this.o.cancel == null ? -1 : this.o.cancel);
        }
        return;
      }
    }

    if (pointer.wheel) {
      const dir = pointer.wheel > 0 ? 1 : -1;
      pointer.consume();
      this.i = (this.i + dir + n) % n;
      audio.playSfx('tick');
    }

    if (input.repeat('up')) {
      this.i = (this.i + n - 1) % n;
      audio.playSfx('tick');
    }
    if (input.repeat('down')) {
      this.i = (this.i + 1) % n;
      audio.playSfx('tick');
    }
    if (input.pressed('a')) {
      this._pickCurrent();
    } else if ((input.pressed('b') || pointer.rightClicked) && this.o.cancel !== null && this.o.cancellable !== false) {
      pointer.consume();
      audio.playSfx('back');
      scenes.pop(this);
      this.done(this.o.cancel == null ? -1 : this.o.cancel);
    }
  }

  draw(ctx) {
    const lay = this._layout();
    const { W, H, w, h, x, y, rows, vis, start, sb, promptW, promptH, promptLines } = lay;
    if (this.o.prompt) {
      const px = Math.floor((W - promptW) / 2);
      const py = H - sb - promptH - 4;
      drawPaperPanel(ctx, px, py, promptW, promptH);
      promptLines.forEach((ln, k) => {
        drawText(ctx, ln, px + 10, py + 8 + k * 14, PAL.ink, PAL.shadow);
      });
    }
    if (this.o.title) {
      const tw = Math.min(W - 12, Math.max(w, measureText(this.o.title) + 20));
      const tx = Math.floor(x + (w - tw) / 2);
      const ty = Math.max(2, y - 20);
      drawWoodPanel(ctx, tx, ty, tw, 20);
      drawTextCenter(ctx, this.o.title, tx + tw / 2, ty + 4, '#fff8ea', '#3a2214');
    }
    drawPaperPanel(ctx, x, y, w, h);
    let ry = y + 6;
    for (let k = 0; k < vis; k++) {
      const idx = start + k;
      const row = rows[idx];
      if (idx === this.i) {
        ctx.fillStyle = 'rgba(224, 160, 48, 0.28)';
        ctx.fillRect(x + 5, ry - 1, w - 10, row.h - 1);
        cursor(ctx, x + 7, ry + Math.floor((Math.min(row.h, 18) - 8) / 2));
      }
      if (row.icon) ctx.drawImage(row.icon, x + 16, ry + 1);
      const tx = x + 16 + (row.icon ? ICON_W : 0);
      const topPad = row.lines.length === 1 ? Math.floor((row.h - 12) / 2) : 2;
      for (let li = 0; li < row.lines.length; li++) {
        drawText(ctx, row.lines[li], tx, ry + topPad + li * 14, row.dis ? PAL.dim : PAL.ink, PAL.shadow);
      }
      ry += row.h;
    }
    if (start > 0) drawText(ctx, '▲', x + w - 14, y + 4, PAL.dim);
    if (start + vis < this.items.length) drawText(ctx, '▼', x + w - 14, y + h - 14, PAL.dim);
  }
}

export function choiceMenu(items, o) {
  return new Promise((res) => {
    const s = new ChoiceScene(items, o);
    s.done = res;
    scenes.push(s);
  });
}

export async function askConfirm(text, o = {}) {
  const k = await choiceMenu(['是', '否'], Object.assign({ prompt: text, cancel: 1 }, o));
  return k === 0;
}

export function drawBar(ctx, x, y, w, ratio, color = PAL.hpG, h = 3) {
  ctx.fillStyle = PAL.frame;
  ctx.fillRect(x, y, w + 2, h + 2);
  ctx.fillStyle = '#5a4a3c';
  ctx.fillRect(x + 1, y + 1, w, h);
  const fw = Math.max(0, Math.min(w, Math.round(w * ratio)));
  ctx.fillStyle = color;
  ctx.fillRect(x + 1, y + 1, fw, h);
  if (h >= 3 && fw > 0) {
    ctx.fillStyle = 'rgba(255,255,255,0.4)';
    ctx.fillRect(x + 1, y + 1, fw, 1);
  }
}

export function hpBar(ctx, x, y, w, ratio) {
  const c = ratio > 0.5 ? PAL.hpG : ratio > 0.25 ? PAL.hpY : PAL.hpR;
  drawBar(ctx, x, y, w, ratio, c, 3);
}

export function expBar(ctx, x, y, w, ratio) {
  drawBar(ctx, x, y, w, Math.max(0, Math.min(1, ratio)), PAL.exp, 2);
}

export function drawTag(ctx, s, x, y, bg, w) {
  const width = w || measureText(s) + 6;
  ctx.fillStyle = shift(bg, -0.25, 0, 10);
  ctx.fillRect(x, y, width, 14);
  ctx.fillStyle = bg;
  ctx.fillRect(x + 1, y + 1, width - 2, 12);
  drawTextCenter(ctx, s, x + width / 2, y + 1, '#ffffff', shift(bg, -0.3, 0, 10));
  return width;
}
