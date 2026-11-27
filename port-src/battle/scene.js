import * as core from '../engine/core.js';
import { PAL, clear, shift, flipX, drawNineSlice } from '../engine/gfx.js';
import { drawText, drawTextRight, drawTextCenter, wrapText } from '../engine/font.js';
import { COL, drawPanel, drawBox, cursor, downArrow, hpBar, expBar, drawTag } from '../engine/ui.js';
import { audio } from '../engine/audio.js';
import { getDinoSprite, getImage } from '../engine/sprites.js';
import { NUM } from '../data/config.js';
import { ITEMS } from '../data/items.js';
import { MOVE_TYPES, LINES, FIELDS, MARKS, STATUS, CARDS } from '../data/dinos/types.js';
import { MOVES } from '../data/dinos/moves.js';
import {
  createBattle,
  runBattle,
  activeOf,
  alive,
  nameOf,
  lineOf,
  statsOf,
  expRatio,
  moveIdOf,
  movePreview,
} from './engine.js';
import { chooseFoeAction } from './ai.js';
import { FX_CENTER, FxKit, playMoveFx, flashSprite } from './fx.js';

const { input, pointer, getFrame, wait, nextFrame, flash, scenes, fadeIn, fadeOut } = core;

const BG_THEMES = {
  lawn: { sky1: '#f0b878', sky2: '#f7d8a8', hill: '#c89264', ground: '#d4b483', pad: '#e6caa0', rim: '#9a7248' },
  office: { sky1: '#704e38', sky2: '#9a6e4e', hill: '#5c3c28', ground: '#8c6646', pad: '#b08860', rim: '#4a2e1b' },
  gym1: { sky1: '#423a5c', sky2: '#6e5e88', hill: '#342c48', ground: '#645c7a', pad: '#8a82a2', rim: '#282238' },
  gym2: { sky1: '#c8603c', sky2: '#e89660', hill: '#9e4428', ground: '#cc8852', pad: '#e2a874', rim: '#702e1c' },
  beach: { sky1: '#86c6d8', sky2: '#c6e6ee', hill: '#5898b0', ground: '#e4cf9e', pad: '#f0dfb8', rim: '#9e8860' },
  stage: { sky1: '#485c6a', sky2: '#7a909e', hill: '#344450', ground: '#5e707e', pad: '#8496a4', rim: '#24303a' },
  factory: { sky1: '#682c22', sky2: '#a44c34', hill: '#481c16', ground: '#58322a', pad: '#7c483c', rim: '#2c1410' },
  lab: { sky1: '#8894a0', sky2: '#b8c4ce', hill: '#66727e', ground: '#c4ccd4', pad: '#dce2e8', rim: '#505a66' },
  expo: { sky1: '#282242', sky2: '#4c3e74', hill: '#1c1830', ground: '#3c345c', pad: '#5e5284', rim: '#141024' },
};

const CMD_LABELS = ['使招', '行囊', '换龙', '撤退'];

function getView() {
  const vw = Math.max(200, core.W || 426);
  const vh = Math.max(160, core.H || 240);
  const sa = core.safeArea || { top: 0, bottom: 0, left: 0, right: 0 };
  const top = sa.top | 0;
  const bot = vh - (sa.bottom | 0);
  const portrait = vh > vw * 1.05;
  return { vw, vh, top, bot, portrait };
}

function makeSpriteSlot(c, flip = false) {
  return {
    c,
    flip,
    ox: 0,
    oy: 0,
    alpha: 1,
    scale: 1,
    tint: null,
    useTint: false,
  };
}

function drawPlaque(ctx, x, y, w, h, selected = false) {
  const wood = getImage('nine_wood');
  const paper = getImage('nine_paper');
  if (wood) {
    drawNineSlice(ctx, selected && paper ? paper : wood, x, y, w, h, 7);
    if (selected) {
      ctx.strokeStyle = PAL.cursor;
      ctx.lineWidth = 1;
      ctx.strokeRect(x + 1.5, y + 1.5, w - 3, h - 3);
    }
    return;
  }
  drawBox(ctx, x, y, w, h, {
    bg: selected ? '#fff6e2' : PAL.paper,
    outer: selected ? PAL.cursor : PAL.frame,
  });
}

function drawArenaBg(ctx, bgName, L) {
  const { vw, arenaH, foeCx, foeBaseY, plCx, plBaseY, portrait } = L;
  const th = BG_THEMES[bgName] || BG_THEMES.lawn;
  const skyMid = Math.round(arenaH * 0.25);
  const horizon = Math.round(arenaH * 0.44);

  ctx.fillStyle = th.sky1;
  ctx.fillRect(0, 0, vw, skyMid);
  ctx.fillStyle = th.sky2;
  ctx.fillRect(0, skyMid, vw, horizon - skyMid);

  // 全宽远山层叠剪影
  ctx.fillStyle = th.hill;
  const step = Math.max(58, Math.round(vw / 5));
  for (let hx = -10; hx < vw; hx += step) {
    const mw = Math.round(step * 0.72);
    ctx.fillRect(hx, horizon - 12, mw, 14);
    ctx.fillRect(hx + Math.round(mw * 0.22), horizon - 20, Math.round(mw * 0.5), 8);
  }

  // 地面与自然横纹
  ctx.fillStyle = th.ground;
  ctx.fillRect(0, horizon, vw, arenaH - horizon);
  ctx.fillStyle = shift(th.ground, 0, 0, -4);
  for (let gy = horizon + 14; gy < arenaH; gy += 16) {
    ctx.fillRect(0, gy, vw, 2);
  }

  // 敌我生态沙石踏台
  const padRxF = portrait ? 38 : 44;
  const padRyF = portrait ? 10 : 11;
  ctx.fillStyle = th.rim;
  ctx.beginPath();
  ctx.ellipse(foeCx, foeBaseY - 2, padRxF + 3, padRyF + 2, 0, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = th.pad;
  ctx.beginPath();
  ctx.ellipse(foeCx, foeBaseY - 4, padRxF, padRyF, 0, 0, Math.PI * 2);
  ctx.fill();

  const padRxP = portrait ? 42 : 48;
  const padRyP = portrait ? 11 : 12;
  ctx.fillStyle = th.rim;
  ctx.beginPath();
  ctx.ellipse(plCx, plBaseY - 2, padRxP + 3, padRyP + 2, 0, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = th.pad;
  ctx.beginPath();
  ctx.ellipse(plCx, plBaseY - 4, padRxP, padRyP, 0, 0, Math.PI * 2);
  ctx.fill();
}

function drawEnPips(ctx, x, y, en) {
  const max = NUM.battle.enMax || 10;
  for (let i = 0; i < max; i++) {
    ctx.fillStyle = i < (en | 0) ? PAL.gold : '#c8bba2';
    ctx.fillRect(x + i * 5, y, 4, 3);
  }
}

function drawStatusMarkRow(ctx, c, marks, x, y) {
  let cx = x;
  if (c.status && STATUS[c.status.id]) {
    const st = STATUS[c.status.id];
    const w = drawTag(ctx, st.name, cx, y, st.id === 'stun' ? '#d09020' : '#6878b8');
    cx += w + 2;
  }
  for (const id of Object.keys(marks || {})) {
    if (marks[id] > 0 && MARKS[id]) {
      const m = MARKS[id];
      const w = drawTag(ctx, m.name, cx, y, m.good ? '#489858' : '#b85038');
      cx += w + 2;
    }
  }
}

function drawKindDot(ctx, kind, mult, x, y) {
  if (kind === 'atk') {
    if (mult >= 2) {
      ctx.fillStyle = PAL.hpG;
      ctx.fillRect(x, y, 5, 5);
      ctx.fillStyle = '#ffffff';
      ctx.fillRect(x + 1, y + 1, 2, 2);
    } else if (mult < 1) {
      ctx.fillStyle = PAL.dim;
      ctx.fillRect(x, y, 5, 5);
    } else {
      ctx.fillStyle = '#d4743c';
      ctx.fillRect(x + 1, y + 1, 3, 3);
    }
  } else if (kind === 'def') {
    ctx.fillStyle = '#5090d0';
    ctx.fillRect(x + 1, y + 1, 3, 3);
  } else {
    ctx.fillStyle = '#9068b8';
    ctx.fillRect(x + 1, y + 1, 3, 3);
  }
}

class BattleScene {
  constructor(b) {
    this.b = b;
    this.fx = new FxKit();
    this.sprites = {
      foe: makeSpriteSlot(activeOf(b, 'foe'), false),
      player: makeSpriteSlot(activeOf(b, 'player'), true),
    };
    this.flippedCache = new Map();
    this.msg = '';
    this.msgWait = false;
    this.mode = 'text'; // text | cmd | moves | bag | party | learn | lv
    this.cmdIdx = 0;
    this.moveIdx = 0;
    this.bagTab = 'item'; // item | card
    this.bagIdx = 0;
    this.bagScroll = 0;
    this.partyIdx = 0;
    this.partyForced = false;
    this.learnIdx = 0;
    this.learnMoveId = null;
    this.lvInfo = null;
    this.lasso = null;
    this.banner = null;
    this.resolveChoice = null;
    this.resolveText = null;
    this.hit = { cmds: [], moves: [], extra: [], bagTabs: [], bagRows: [], partyRows: [], learnRows: [], modalRect: null };
  }

  computeLayout() {
    const { vw, vh, top, bot, portrait } = getView();
    if (portrait) {
      const availH = Math.max(180, bot - top);
      const arenaH = Math.round(top + availH * 0.50);
      const msgH = 38;
      const deckY = arenaH + msgH + 2;
      const deckH = Math.max(66, bot - deckY);
      const foeCx = Math.round(vw * 0.72);
      const foeBaseY = Math.max(82, Math.round(top + (arenaH - top) * 0.56));
      const plCx = Math.round(vw * 0.28);
      const plBaseY = arenaH - 4;
      const spriteScale = arenaH - top >= 190 && vw >= 200 ? 1.15 : 1;
      FX_CENTER.foe.x = foeCx;
      FX_CENTER.foe.y = foeBaseY - 26;
      FX_CENTER.player.x = plCx;
      FX_CENTER.player.y = plBaseY - 24;
      return {
        vw, vh, top, bot, portrait: true,
        arenaH, msgY: arenaH + 1, msgH,
        deckX: 0, deckY, deckW: vw, deckH,
        foeCx, foeBaseY, plCx, plBaseY, spriteScale,
      };
    }

    const cmdH = 50;
    const arenaH = Math.max(108, bot - cmdH);
    const deckW = Math.min(vw - 8, 340);
    const deckX = Math.floor((vw - deckW) / 2);
    const foeCx = Math.round(vw * 0.72);
    const foeBaseY = Math.round(top + (arenaH - top) * 0.60);
    const plCx = Math.round(vw * 0.27);
    const plBaseY = arenaH - 4;
    const spriteScale = arenaH >= 150 ? 1.15 : 1;
    FX_CENTER.foe.x = foeCx;
    FX_CENTER.foe.y = foeBaseY - 26;
    FX_CENTER.player.x = plCx;
    FX_CENTER.player.y = plBaseY - 24;
    return {
      vw, vh, top, bot, portrait: false,
      arenaH, msgY: arenaH, msgH: cmdH - 2,
      deckX, deckY: arenaH, deckW, deckH: cmdH - 2,
      foeCx, foeBaseY, plCx, plBaseY, spriteScale,
    };
  }

  syncSprites() {
    this.sprites.foe.c = activeOf(this.b, 'foe');
    this.sprites.player.c = activeOf(this.b, 'player');
  }

  getSpriteImg(spId, flip) {
    const raw = getDinoSprite(spId);
    if (!flip) return raw;
    let cached = this.flippedCache.get(spId);
    if (!cached) {
      cached = flipX(raw);
      this.flippedCache.set(spId, cached);
    }
    return cached;
  }

  drawDino(ctx, side, cx, baseY, baseScale = 1) {
    const slot = this.sprites[side];
    if (!slot || !slot.c || slot.alpha <= 0) return;
    const raw = slot.useTint && slot.tint ? slot.tint : this.getSpriteImg(slot.c.sp, slot.flip);
    const sc = baseScale * slot.scale;
    const w = Math.round((raw.width || 64) * sc);
    const h = Math.round((raw.height || 64) * sc);
    const bob = slot.ox === 0 && slot.oy === 0 && alive(slot.c) ? ((getFrame() >> 5) % 2) : 0;
    const dx = Math.round(cx - w / 2 + slot.ox);
    const dy = Math.round(baseY - h + slot.oy + bob);
    ctx.save();
    ctx.globalAlpha = slot.alpha;
    ctx.drawImage(raw, dx, dy, w, h);
    ctx.restore();
  }

  drawHudCards(ctx, L) {
    const b = this.b;
    const foe = activeOf(b, 'foe');
    const me = activeOf(b, 'player');
    const { vw, top, arenaH, portrait } = L;

    // 敌方信息牌（左上，避开顶部安全区）
    const fw = portrait ? Math.min(118, Math.max(96, vw - 90)) : 132;
    const fx = portrait ? 4 : Math.max(6, Math.round(vw * 0.03));
    const fy = top + 4;
    drawBox(ctx, fx, fy, fw, 40);
    drawText(ctx, nameOf(foe).slice(0, 6), fx + 6, fy + 4, COL.ink);
    drawTextRight(ctx, `Lv${foe.level}`, fx + fw - 6, fy + 4, COL.dim);
    hpBar(ctx, fx + 8, fy + 18, fw - 16, foe.hp / Math.max(1, statsOf(foe).hp));
    drawEnPips(ctx, fx + 8, fy + 25, foe.en);
    drawStatusMarkRow(ctx, foe, b.marks.foe, fx + 6, fy + 29);

    if (b.field && FIELDS[b.field]) {
      const f = FIELDS[b.field];
      const lbl = b.fieldCleared ? `${f.name}(散)` : f.name;
      drawTag(ctx, lbl, fx, fy + 42, b.fieldCleared ? PAL.dim : '#9a6438');
    }

    // 我方信息牌（右下，紧贴战场底部）
    const pw = portrait ? Math.min(122, Math.max(100, vw - 86)) : 136;
    const px = portrait ? vw - pw - 4 : Math.min(vw - pw - 6, Math.round(vw * 0.64));
    const py = arenaH - 46;
    const fMax = statsOf(me).hp;
    drawBox(ctx, px, py, pw, 44);
    drawText(ctx, nameOf(me).slice(0, 6), px + 6, py + 4, COL.ink);
    drawTextRight(ctx, `Lv${me.level}`, px + pw - 6, py + 4, COL.dim);
    hpBar(ctx, px + 8, py + 17, pw - 16, me.hp / Math.max(1, fMax));
    drawTextRight(ctx, `${me.hp}/${fMax}`, px + pw - 6, py + 22, COL.ink);
    drawEnPips(ctx, px + 8, py + 24, me.en);
    expBar(ctx, px + 8, py + 36, pw - 16, expRatio(me));
    drawStatusMarkRow(ctx, me, b.marks.player, px + 6, py - 14);
  }

  drawBottom(ctx, L) {
    this.hit.cmds = [];
    this.hit.moves = [];
    this.hit.extra = [];

    if (L.portrait) {
      this.drawPortraitBottom(ctx, L);
      return;
    }
    this.drawLandscapeBottom(ctx, L);
  }

  drawPortraitBottom(ctx, L) {
    const { vw, msgY, msgH, deckX, deckY, deckW, deckH } = L;
    const me = activeOf(this.b, 'player');

    // 中段全宽战况横幅
    drawBox(ctx, 4, msgY, vw - 8, msgH);
    if (this.mode === 'text') {
      const lines = wrapText(this.msg || '', vw - 26).slice(0, 2);
      lines.forEach((line, i) => drawText(ctx, line, 11, msgY + 6 + i * 13, COL.ink));
      if (this.msgWait) downArrow(ctx, vw - 18, msgY + msgH - 12);
    } else if (this.mode === 'cmd') {
      const foe = activeOf(this.b, 'foe');
      const ln = LINES[lineOf(foe)];
      drawText(ctx, `${nameOf(me).slice(0, 5)}接下来怎么办？`, 11, msgY + 6, COL.ink);
      if (ln) drawText(ctx, `对手:${ln.name} · 气${me.en | 0}/${NUM.battle.enMax}`, 11, msgY + 20, COL.dim);
    } else if (this.mode === 'moves') {
      const idx = this.moveIdx < 4 ? this.moveIdx : this.moveIdx === 4 ? -1 : -2;
      const id = moveIdOf(this.b, 'player', idx);
      const mv = id ? MOVES[id] : null;
      if (!mv) {
        drawText(ctx, '该招式位空置', 11, msgY + 12, COL.dim);
      } else {
        const prev = movePreview(this.b, 'player', idx);
        const mt = MOVE_TYPES[mv.type];
        const kindLbl = prev.kind === 'atk' ? `威${mv.pow}` : prev.kind === 'def' ? '守御' : '变化';
        drawText(ctx, `${mv.name} [${mt ? mt.name : ''}] ${kindLbl}`, 11, msgY + 6, (mt && mt.color) || COL.ink);
        let hint = prev.cost ? `耗${prev.cost}气` : '不耗气';
        let hCol = (me.en | 0) >= prev.cost ? COL.ink : PAL.hpR;
        if (prev.why === 'cooldown') { hint = '不可连防'; hCol = PAL.hpR; }
        else if (prev.why === 'lock') { hint = '招式被封'; hCol = PAL.hpR; }
        else if (prev.kind === 'atk') {
          hint += prev.mult >= 2 ? ' · 克制×2' : prev.mult < 1 ? ' · 微弱×0.5' : ' · 常规×1';
          if (prev.mult >= 2) hCol = PAL.hpG;
        } else if (mv.id === 'gather') {
          hint += ` · 回${NUM.battle.gather || 5}气`;
        } else if (mv.guard) {
          hint += ' · 减伤七成';
        }
        drawText(ctx, hint, 11, msgY + 20, hCol);
      }
    } else {
      drawText(ctx, this.msg || '请选择目标…', 11, msgY + 12, COL.ink);
    }

    // 下半屏全宽操作舱（九宫格木框托盘）
    const wood = getImage('nine_wood');
    if (wood) drawNineSlice(ctx, wood, deckX, deckY, deckW, deckH, 7);
    else drawPanel(ctx, deckX, deckY, deckW, deckH);

    const pad = 6;
    const innerX = deckX + pad;
    const innerY = deckY + pad;
    const innerW = deckW - pad * 2;
    const innerH = deckH - pad * 2;

    if (this.mode === 'moves') {
      // 上排 2×2 宽大招式卡 + 底排 [硬顶][口诀/喘气][返回]
      const gridH = Math.max(46, Math.round(innerH * 0.67));
      const botH = innerH - gridH - 4;
      const bw = Math.floor((innerW - 4) / 2);
      const bh = Math.floor((gridH - 4) / 2);
      for (let slot = 0; slot < 4; slot++) {
        const col = slot % 2;
        const row = (slot / 2) | 0;
        const bx = innerX + col * (bw + 4);
        const by = innerY + row * (bh + 4);
        const id = moveIdOf(this.b, 'player', slot);
        const mv = id ? MOVES[id] : null;
        const sel = this.moveIdx === slot;
        drawPlaque(ctx, bx, by, bw, bh, sel);
        this.hit.moves.push({ slot, x: bx, y: by, w: bw, h: bh });
        if (!mv) {
          drawTextCenter(ctx, '---', bx + bw / 2, by + Math.floor(bh / 2) - 5, COL.dim);
          continue;
        }
        const prev = movePreview(this.b, 'player', slot);
        const mt = MOVE_TYPES[mv.type];
        drawKindDot(ctx, prev.kind, prev.mult, bx + 6, by + 7);
        drawText(ctx, mv.name.slice(0, 5), bx + 14, by + 5, prev.usable ? COL.ink : COL.dim);
        if (mt) drawText(ctx, mt.name, bx + 6, by + bh - 15, mt.color || COL.dim);
        const costText = prev.cost ? `${prev.cost}气` : '0气';
        drawTextRight(ctx, costText, bx + bw - 6, by + bh - 15, (me.en | 0) >= prev.cost ? COL.ink : PAL.hpR);
      }

      // 底部三个宽大快捷钮：[喘气] [硬顶] [返回]
      const botY = innerY + gridH + 4;
      const ew = Math.floor((innerW - 8) / 3);
      const extras = [
        { act: 'gather', slot: 4, label: '喘口气' },
        { act: 'brace', slot: 5, label: '硬顶' },
        { act: 'back', slot: -1, label: '返回' },
      ];
      extras.forEach((ex, i) => {
        const bx = innerX + i * (ew + 4);
        const sel = ex.slot >= 0 && this.moveIdx === ex.slot;
        drawPlaque(ctx, bx, botY, ew, botH, sel);
        let tCol = COL.ink;
        if (ex.act === 'brace') {
          const prev = movePreview(this.b, 'player', -2);
          if (!prev || !prev.usable) tCol = COL.dim;
        }
        drawTextCenter(ctx, ex.label, bx + ew / 2, botY + Math.floor(botH / 2) - 5, tCol);
        this.hit.extra.push({ act: ex.act, slot: ex.slot, x: bx, y: botY, w: ew, h: botH });
      });
      return;
    }

    // 2×2 大号触控木牌按钮（主指令）
    const hasCards = this.b.cards && this.b.cards.length > this.b.cardsUsed.size;
    const cardStrip = hasCards ? 20 : 0;
    const btnAreaH = innerH - (cardStrip ? cardStrip + 4 : 0);
    const bw = Math.floor((innerW - 6) / 2);
    const bh = Math.floor((btnAreaH - 6) / 2);
    for (let i = 0; i < 4; i++) {
      const col = i % 2;
      const row = (i / 2) | 0;
      const bx = innerX + col * (bw + 6);
      const by = innerY + row * (bh + 6);
      const active = this.mode === 'cmd' && this.cmdIdx === i;
      drawPlaque(ctx, bx, by, bw, bh, active);
      drawTextCenter(ctx, CMD_LABELS[i], bx + bw / 2, by + Math.floor(bh / 2) - 5, this.mode === 'cmd' ? COL.ink : COL.dim);
      this.hit.cmds.push({ idx: i, x: bx, y: by, w: bw, h: bh });
    }
    if (hasCards) {
      const cy = innerY + btnAreaH + 4;
      drawPlaque(ctx, innerX, cy, innerW, cardStrip, false);
      drawTextCenter(ctx, `战前口诀卡（可用 ${this.b.cards.length - this.b.cardsUsed.size} 张）`, innerX + innerW / 2, cy + 4, '#9a6438');
      this.hit.extra.push({ act: 'cards', x: innerX, y: cy, w: innerW, h: cardStrip });
    }
  }

  drawLandscapeBottom(ctx, L) {
    const { deckX, deckY, deckW, deckH } = L;
    const me = activeOf(this.b, 'player');

    if (this.mode === 'cmd') {
      const foe = activeOf(this.b, 'foe');
      const ln = LINES[lineOf(foe)];
      const rightW = 114;
      const leftW = deckW - rightW - 4;
      drawBox(ctx, deckX, deckY, leftW, deckH);
      drawText(ctx, `${nameOf(me).slice(0, 6)} 接下来怎么办？`, deckX + 8, deckY + 6, COL.ink);
      if (ln) drawText(ctx, `对手:${ln.name}`, deckX + 8, deckY + 19, COL.dim);
      if (this.b.cards && this.b.cards.length > this.b.cardsUsed.size) {
        drawText(ctx, '[口诀卡可用]', deckX + 8, deckY + 31, '#9a6438');
        this.hit.extra.push({ act: 'cards', x: deckX + 6, y: deckY + 29, w: 92, h: 16 });
      }

      const rx = deckX + leftW + 4;
      drawBox(ctx, rx, deckY, rightW, deckH);
      const cellW = Math.floor((rightW - 10) / 2);
      const cellH = Math.floor((deckH - 8) / 2);
      for (let i = 0; i < 4; i++) {
        const col = i % 2;
        const row = (i / 2) | 0;
        const bx = rx + 5 + col * cellW;
        const by = deckY + 4 + row * cellH;
        if (i === this.cmdIdx) cursor(ctx, bx + 1, by + 5);
        drawText(ctx, CMD_LABELS[i], bx + 9, by + 3, COL.ink);
        this.hit.cmds.push({ idx: i, x: bx, y: by, w: cellW, h: cellH });
      }
      return;
    }

    if (this.mode === 'moves') {
      const infoW = 86;
      const gridW = deckW - infoW - 4;
      drawBox(ctx, deckX, deckY, gridW, deckH);
      const cellW = Math.floor((gridW - 14) / 2);
      const cellH = Math.floor((deckH - 8) / 3);
      for (let slot = 0; slot < 6; slot++) {
        const col = slot % 2;
        const row = (slot / 2) | 0;
        const bx = deckX + 7 + col * cellW;
        const by = deckY + 4 + row * cellH;
        const idx = slot < 4 ? slot : slot === 4 ? -1 : -2;
        const id = moveIdOf(this.b, 'player', idx);
        const mv = id ? MOVES[id] : null;
        if (slot === this.moveIdx) cursor(ctx, bx, by + 2);
        this.hit.moves.push({ slot, x: bx, y: by, w: cellW, h: cellH });
        if (!mv) {
          drawText(ctx, '---', bx + 12, by, COL.dim);
          continue;
        }
        const prev = movePreview(this.b, 'player', idx);
        drawKindDot(ctx, prev.kind, prev.mult, bx + 6, by + 3);
        drawText(ctx, mv.name.slice(0, 6), bx + 13, by, prev.usable ? COL.ink : COL.dim);
      }

      const ix = deckX + gridW + 4;
      drawBox(ctx, ix, deckY, infoW, deckH);
      const selIdx = this.moveIdx < 4 ? this.moveIdx : this.moveIdx === 4 ? -1 : -2;
      const selId = moveIdOf(this.b, 'player', selIdx);
      const selMv = selId ? MOVES[selId] : null;
      if (!selMv) {
        drawText(ctx, '空招位', ix + 8, deckY + 18, COL.dim);
        return;
      }
      const prev = movePreview(this.b, 'player', selIdx);
      const mt = MOVE_TYPES[selMv.type];
      drawText(ctx, mt ? mt.name : '招式', ix + 7, deckY + 5, (mt && mt.color) || COL.ink);
      const kindLbl = prev.kind === 'atk' ? `威${selMv.pow}` : prev.kind === 'def' ? '守御' : '变化';
      drawTextRight(ctx, kindLbl, ix + infoW - 7, deckY + 5, COL.dim);
      drawText(ctx, prev.cost ? `耗${prev.cost}气` : '不耗气', ix + 7, deckY + 18, (me.en | 0) >= prev.cost ? COL.ink : PAL.hpR);
      if (prev.why === 'cooldown') drawText(ctx, '不可连防', ix + 7, deckY + 31, PAL.hpR);
      else if (prev.why === 'lock') drawText(ctx, '已被封锁', ix + 7, deckY + 31, PAL.hpR);
      else if (prev.kind === 'atk') {
        const effText = prev.mult >= 2 ? '克制×2' : prev.mult < 1 ? '微弱×0.5' : '常规×1';
        const effCol = prev.mult >= 2 ? PAL.hpG : prev.mult < 1 ? PAL.dim : COL.ink;
        drawText(ctx, effText, ix + 7, deckY + 31, effCol);
      } else {
        drawText(ctx, selMv.id === 'gather' ? `回${NUM.battle.gather || 5}气` : selMv.guard ? '减伤七成' : '场上调度', ix + 7, deckY + 31, COL.dim);
      }
      return;
    }

    drawBox(ctx, deckX, deckY, deckW, deckH);
    const lines = wrapText(this.msg || '', deckW - 22).slice(0, 2);
    lines.forEach((line, i) => drawText(ctx, line, deckX + 10, deckY + 8 + i * 14, COL.ink));
    if (this.msgWait) downArrow(ctx, deckX + deckW - 16, deckY + deckH - 12);
  }

  bagEntries() {
    if (this.bagTab === 'card') {
      return (this.b.cards || [])
        .filter((id) => !this.b.cardsUsed.has(id))
        .map((id) => {
          const k = CARDS.find((x) => x.id === id);
          return { kind: 'card', id, name: k ? k.name : id, desc: k ? k.desc : '' };
        });
    }
    const out = [];
    for (const [id, n] of Object.entries(this.b.bag || {})) {
      if (!(n > 0)) continue;
      const it = ITEMS[id];
      if (!it || (it.use !== 'catch' && it.use !== 'heal' && it.use !== 'cure')) continue;
      out.push({ kind: 'item', id, count: n, name: it.name, desc: it.desc || '', it });
    }
    return out;
  }

  modalRect(L, maxW = 240, maxH = 148) {
    const mw = Math.min(L.vw - 14, maxW);
    const mh = Math.min(L.bot - L.top - 14, L.portrait ? Math.max(180, maxH + 46) : maxH);
    const mx = Math.floor((L.vw - mw) / 2);
    const my = Math.floor((L.top + L.bot - mh) / 2);
    this.hit.modalRect = { x: mx, y: my, w: mw, h: mh };
    return { mx, my, mw, mh };
  }

  drawBagModal(ctx, L) {
    const { mx, my, mw, mh } = this.modalRect(L, 240, 134);
    drawPanel(ctx, mx, my, mw, mh);
    const tabItemCol = this.bagTab === 'item' ? PAL.cursor : COL.dim;
    const tabCardCol = this.bagTab === 'card' ? PAL.cursor : COL.dim;
    drawText(ctx, '[行囊]', mx + 10, my + 7, tabItemCol);
    drawText(ctx, '[口诀]', mx + 58, my + 7, tabCardCol);
    drawTextRight(ctx, '点选/B返回', mx + mw - 10, my + 7, COL.dim);
    this.hit.bagTabs = [
      { tab: 'item', x: mx + 8, y: my + 4, w: 46, h: 16 },
      { tab: 'card', x: mx + 56, y: my + 4, w: 46, h: 16 },
    ];

    const rows = this.bagEntries();
    this.hit.bagRows = [];
    if (!rows.length) {
      drawTextCenter(ctx, this.bagTab === 'card' ? '没有可用的战前口诀' : '行囊里没有对战用品', mx + mw / 2, my + Math.floor(mh / 2) - 6, COL.dim);
      return;
    }
    const rowH = L.portrait ? 20 : 16;
    const maxShow = Math.max(4, Math.floor((mh - 48) / rowH));
    const start = Math.max(0, Math.min(this.bagScroll, Math.max(0, rows.length - maxShow)));
    for (let i = 0; i < maxShow && start + i < rows.length; i++) {
      const idx = start + i;
      const r = rows[idx];
      const ry = my + 24 + i * rowH;
      if (idx === this.bagIdx) {
        ctx.fillStyle = '#eadcc3';
        ctx.fillRect(mx + 8, ry - 1, mw - 16, rowH - 2);
        cursor(ctx, mx + 10, ry + 3);
      }
      drawText(ctx, r.name, mx + 18, ry + 1, COL.ink);
      if (r.kind === 'item') drawTextRight(ctx, `×${r.count}`, mx + mw - 10, ry + 1, COL.dim);
      else drawTextRight(ctx, '可用', mx + mw - 10, ry + 1, PAL.hpG);
      this.hit.bagRows.push({ idx, x: mx + 8, y: ry - 1, w: mw - 16, h: rowH });
    }
    const sel = rows[this.bagIdx];
    if (sel) {
      const desc = wrapText(sel.desc, mw - 22)[0] || '';
      drawText(ctx, desc, mx + 10, my + mh - 18, COL.dim);
    }
  }

  drawPartyModal(ctx, L) {
    const party = this.b.player.party;
    const rowH = L.portrait ? 24 : 18;
    const { mx, my, mw, mh } = this.modalRect(L, 240, 32 + party.length * rowH);
    drawPanel(ctx, mx, my, mw, mh);
    drawText(ctx, this.partyForced ? '选择出战恐龙：' : '切换出战恐龙：', mx + 10, my + 7, COL.ink);
    if (!this.partyForced) drawTextRight(ctx, 'B/点外取消', mx + mw - 10, my + 7, COL.dim);

    this.hit.partyRows = [];
    party.forEach((c, i) => {
      const ry = my + 24 + i * rowH;
      if (i === this.partyIdx) {
        ctx.fillStyle = '#eadcc3';
        ctx.fillRect(mx + 8, ry - 1, mw - 16, rowH - 2);
        cursor(ctx, mx + 10, ry + 4);
      }
      const max = statsOf(c).hp;
      const isOut = i === this.b.player.active;
      const col = !alive(c) ? PAL.hpR : isOut ? '#3878a8' : COL.ink;
      drawText(ctx, `${nameOf(c).slice(0, 5)}`, mx + 18, ry + 2, col);
      drawText(ctx, `Lv${c.level}`, mx + 80, ry + 2, COL.dim);
      const barW = Math.max(32, mw - 158);
      hpBar(ctx, mx + 110, ry + 6, barW, c.hp / Math.max(1, max));
      drawTextRight(ctx, `${c.hp}/${max}`, mx + mw - 10, ry + 2, col);
      this.hit.partyRows.push({ idx: i, x: mx + 8, y: ry - 1, w: mw - 16, h: rowH });
    });
  }

  drawLearnModal(ctx, L) {
    const me = activeOf(this.b, 'player');
    const nm = MOVES[this.learnMoveId];
    const rowH = L.portrait ? 22 : 17;
    const { mx, my, mw, mh } = this.modalRect(L, 244, 48 + 5 * rowH);
    drawPanel(ctx, mx, my, mw, mh);
    drawText(ctx, `忘掉哪招来学「${nm ? nm.name : ''}」？`, mx + 10, my + 7, COL.ink);

    this.hit.learnRows = [];
    for (let i = 0; i < 5; i++) {
      const ry = my + 24 + i * rowH;
      if (i === this.learnIdx) {
        ctx.fillStyle = '#eadcc3';
        ctx.fillRect(mx + 8, ry - 1, mw - 16, rowH - 2);
        cursor(ctx, mx + 10, ry + 3);
      }
      if (i < 4 && me.moves[i]) {
        const mv = MOVES[me.moves[i].id];
        drawText(ctx, mv ? mv.name : me.moves[i].id, mx + 18, ry + 1, COL.ink);
        if (mv) drawTextRight(ctx, `${MOVE_TYPES[mv.type]?.name || ''} 耗${mv.cost || 0}`, mx + mw - 10, ry + 1, COL.dim);
      } else {
        drawText(ctx, '放弃学习新招', mx + 18, ry + 1, PAL.dim);
      }
      this.hit.learnRows.push({ idx: i, x: mx + 8, y: ry - 1, w: mw - 16, h: rowH });
    }
    if (nm) {
      drawText(ctx, `新招:${MOVE_TYPES[nm.type]?.name || ''} 威${nm.pow || 0} 耗${nm.cost || 0}气`, mx + 10, my + mh - 18, '#9a6438');
    }
  }

  drawLvModal(ctx, L) {
    if (!this.lvInfo) return;
    const { oldS, newS, c } = this.lvInfo;
    const pw = 114;
    const ph = 78;
    const px = Math.min(L.vw - pw - 6, Math.max(8, L.foeCx - Math.floor(pw / 2)));
    const py = L.top + 16;
    drawPanel(ctx, px, py, pw, ph);
    drawText(ctx, `${nameOf(c).slice(0, 4)} Lv.${c.level}!`, px + 8, py + 6, PAL.cursor);
    const rows = [
      ['体力', oldS.hp, newS.hp],
      ['攻击', oldS.atk, newS.atk],
      ['防御', oldS.def, newS.def],
      ['速度', oldS.spd, newS.spd],
    ];
    rows.forEach(([k, a, b], i) => {
      const ry = py + 21 + i * 13;
      drawText(ctx, k, px + 8, ry, COL.ink);
      drawTextRight(ctx, `${a}->${b}`, px + pw - 8, ry, b > a ? PAL.hpG : COL.ink);
    });
  }

  drawLasso(ctx) {
    if (!this.lasso) return;
    const { x, y, r, rot } = this.lasso;
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(rot);
    ctx.strokeStyle = '#d49a48';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(0, 0, r, 0, Math.PI * 2);
    ctx.stroke();
    ctx.restore();
  }

  drawBanner(ctx, L) {
    if (!this.banner) return;
    const bw = Math.min(L.vw - 16, 210);
    const bx = Math.floor((L.vw - bw) / 2);
    const by = Math.max(L.top + 28, Math.floor(L.arenaH * 0.34));
    drawPanel(ctx, bx, by, bw, 36);
    drawTextCenter(ctx, this.banner.title, L.vw / 2, by + 6, PAL.cursor);
    if (this.banner.sub) drawTextCenter(ctx, this.banner.sub, L.vw / 2, by + 20, COL.ink);
  }

  update() {
    this.fx.step();
    const L = this.computeLayout();

    if (this.mode === 'text' && this.msgWait && this.resolveText) {
      if (input.pressed('a') || input.pressed('b') || pointer.clicked) {
        audio.playSfx('tick');
        const r = this.resolveText;
        this.resolveText = null;
        this.msgWait = false;
        r();
      }
      return;
    }

    if (this.mode === 'lv' && this.resolveText) {
      if (input.pressed('a') || input.pressed('b') || pointer.clicked) {
        audio.playSfx('ok');
        const r = this.resolveText;
        this.resolveText = null;
        this.lvInfo = null;
        this.mode = 'text';
        r();
      }
      return;
    }

    if (this.mode === 'cmd' && this.resolveChoice) {
      const activateCmd = (idx) => {
        this.cmdIdx = idx;
        audio.playSfx('ok');
        if (idx === 0) {
          this.mode = 'moves';
        } else if (idx === 1) {
          this.bagTab = 'item';
          this.bagIdx = 0;
          this.bagScroll = 0;
          this.mode = 'bag';
        } else if (idx === 2) {
          this.partyIdx = this.b.player.active;
          this.partyForced = false;
          this.mode = 'party';
        } else {
          const r = this.resolveChoice;
          this.resolveChoice = null;
          this.mode = 'text';
          r({ type: 'run' });
        }
      };

      if (pointer.moved) {
        const hit = this.hit.cmds.find((b) => pointer.hit(b.x, b.y, b.w, b.h));
        if (hit) this.cmdIdx = hit.idx;
      }
      if (pointer.clicked) {
        const hit = this.hit.cmds.find((b) => pointer.hit(b.x, b.y, b.w, b.h));
        if (hit) {
          activateCmd(hit.idx);
          return;
        }
        const ex = this.hit.extra.find((b) => b.act === 'cards' && pointer.hit(b.x, b.y, b.w, b.h));
        if (ex) {
          audio.playSfx('ok');
          this.bagTab = 'card';
          this.bagIdx = 0;
          this.bagScroll = 0;
          this.mode = 'bag';
          return;
        }
      }

      if (input.pressed('left') || input.pressed('right')) {
        audio.playSfx('tick');
        this.cmdIdx ^= 1;
      } else if (input.pressed('up') || input.pressed('down')) {
        audio.playSfx('tick');
        this.cmdIdx ^= 2;
      } else if (input.pressed('select') && this.b.cards && this.b.cards.length > this.b.cardsUsed.size) {
        audio.playSfx('ok');
        this.bagTab = 'card';
        this.bagIdx = 0;
        this.bagScroll = 0;
        this.mode = 'bag';
      } else if (input.pressed('a')) {
        activateCmd(this.cmdIdx);
      }
      return;
    }

    if (this.mode === 'moves' && this.resolveChoice) {
      const tryUseMove = (slot) => {
        this.moveIdx = slot;
        const idx = slot < 4 ? slot : slot === 4 ? -1 : -2;
        const prev = movePreview(this.b, 'player', idx);
        if (!prev || !prev.usable) {
          audio.playSfx('buzz');
          return;
        }
        audio.playSfx('ok');
        const r = this.resolveChoice;
        this.resolveChoice = null;
        this.mode = 'text';
        r({ type: 'move', idx });
      };

      if (pointer.moved) {
        const hit = this.hit.moves.find((b) => pointer.hit(b.x, b.y, b.w, b.h));
        if (hit) this.moveIdx = hit.slot;
        const ex = this.hit.extra.find((b) => b.slot >= 0 && pointer.hit(b.x, b.y, b.w, b.h));
        if (ex) this.moveIdx = ex.slot;
      }
      if (pointer.rightClicked || (pointer.clicked && pointer.y < L.arenaH)) {
        audio.playSfx('back');
        this.mode = 'cmd';
        return;
      }
      if (pointer.clicked) {
        const hit = this.hit.moves.find((b) => pointer.hit(b.x, b.y, b.w, b.h));
        if (hit) {
          tryUseMove(hit.slot);
          return;
        }
        const ex = this.hit.extra.find((b) => pointer.hit(b.x, b.y, b.w, b.h));
        if (ex) {
          if (ex.act === 'back') {
            audio.playSfx('back');
            this.mode = 'cmd';
          } else {
            tryUseMove(ex.slot);
          }
          return;
        }
      }

      if (input.pressed('left') || input.pressed('right')) {
        audio.playSfx('tick');
        this.moveIdx ^= 1;
      } else if (input.pressed('up')) {
        audio.playSfx('tick');
        this.moveIdx = (this.moveIdx + 4) % 6;
      } else if (input.pressed('down')) {
        audio.playSfx('tick');
        this.moveIdx = (this.moveIdx + 2) % 6;
      } else if (input.pressed('b')) {
        audio.playSfx('back');
        this.mode = 'cmd';
      } else if (input.pressed('a')) {
        tryUseMove(this.moveIdx);
      }
      return;
    }

    if (this.mode === 'bag' && this.resolveChoice) {
      const rows = this.bagEntries();
      const useBagRow = (rowIdx) => {
        const sel = rows[rowIdx];
        if (!sel) return;
        if (sel.kind === 'card') {
          audio.playSfx('ok');
          const r = this.resolveChoice;
          this.resolveChoice = null;
          this.mode = 'text';
          r({ type: 'card', id: sel.id });
        } else {
          if (sel.it.use === 'catch' && this.b.kind !== 'wild') {
            audio.playSfx('buzz');
            return;
          }
          audio.playSfx('ok');
          const r = this.resolveChoice;
          this.resolveChoice = null;
          this.mode = 'text';
          r({ type: 'item', id: sel.id });
        }
      };

      if (pointer.rightClicked) {
        audio.playSfx('back');
        this.mode = 'cmd';
        return;
      }
      if (pointer.wheel && rows.length) {
        const dir = pointer.wheel > 0 ? 1 : -1;
        this.bagIdx = (this.bagIdx + dir + rows.length) % rows.length;
        if (this.bagIdx < this.bagScroll) this.bagScroll = this.bagIdx;
        if (this.bagIdx >= this.bagScroll + 4) this.bagScroll = this.bagIdx - 3;
      }
      if (pointer.clicked) {
        const mr = this.hit.modalRect;
        if (mr && !pointer.hit(mr.x, mr.y, mr.w, mr.h)) {
          audio.playSfx('back');
          this.mode = 'cmd';
          return;
        }
        const tHit = this.hit.bagTabs.find((t) => pointer.hit(t.x, t.y, t.w, t.h));
        if (tHit) {
          audio.playSfx('tick');
          this.bagTab = tHit.tab;
          this.bagIdx = 0;
          this.bagScroll = 0;
          return;
        }
        const rHit = this.hit.bagRows.find((r) => pointer.hit(r.x, r.y, r.w, r.h));
        if (rHit) {
          this.bagIdx = rHit.idx;
          useBagRow(rHit.idx);
          return;
        }
      }

      if (input.pressed('left') || input.pressed('right')) {
        audio.playSfx('tick');
        this.bagTab = this.bagTab === 'item' ? 'card' : 'item';
        this.bagIdx = 0;
        this.bagScroll = 0;
      } else if (input.pressed('up') && rows.length) {
        audio.playSfx('tick');
        this.bagIdx = (this.bagIdx + rows.length - 1) % rows.length;
        if (this.bagIdx < this.bagScroll) this.bagScroll = this.bagIdx;
        if (this.bagIdx >= this.bagScroll + 4) this.bagScroll = this.bagIdx - 3;
      } else if (input.pressed('down') && rows.length) {
        audio.playSfx('tick');
        this.bagIdx = (this.bagIdx + 1) % rows.length;
        if (this.bagIdx >= this.bagScroll + 4) this.bagScroll = this.bagIdx - 3;
        if (this.bagIdx < this.bagScroll) this.bagScroll = this.bagIdx;
      } else if (input.pressed('b')) {
        audio.playSfx('back');
        this.mode = 'cmd';
      } else if (input.pressed('a') && rows.length) {
        useBagRow(this.bagIdx);
      }
      return;
    }

    if (this.mode === 'party' && this.resolveChoice) {
      const len = this.b.player.party.length;
      const pickParty = (idx) => {
        const picked = this.b.player.party[idx];
        if (!picked || !alive(picked) || idx === this.b.player.active) {
          audio.playSfx('buzz');
          return;
        }
        this.partyIdx = idx;
        audio.playSfx('ok');
        const r = this.resolveChoice;
        this.resolveChoice = null;
        this.mode = 'text';
        r(this.partyForced ? idx : { type: 'switch', idx });
      };

      const mr = this.hit.modalRect;
      if (!this.partyForced && (pointer.rightClicked || (pointer.clicked && mr && !pointer.hit(mr.x, mr.y, mr.w, mr.h)))) {
        audio.playSfx('back');
        this.mode = 'cmd';
        return;
      }
      if (pointer.wheel && len) {
        this.partyIdx = (this.partyIdx + (pointer.wheel > 0 ? 1 : -1) + len) % len;
      }
      if (pointer.clicked) {
        const pHit = this.hit.partyRows.find((r) => pointer.hit(r.x, r.y, r.w, r.h));
        if (pHit) {
          pickParty(pHit.idx);
          return;
        }
      }

      if (input.pressed('up')) {
        audio.playSfx('tick');
        this.partyIdx = (this.partyIdx + len - 1) % len;
      } else if (input.pressed('down')) {
        audio.playSfx('tick');
        this.partyIdx = (this.partyIdx + 1) % len;
      } else if (input.pressed('b') && !this.partyForced) {
        audio.playSfx('back');
        this.mode = 'cmd';
      } else if (input.pressed('a')) {
        pickParty(this.partyIdx);
      }
      return;
    }

    if (this.mode === 'learn' && this.resolveChoice) {
      if (pointer.rightClicked) {
        audio.playSfx('back');
        const r = this.resolveChoice;
        this.resolveChoice = null;
        this.mode = 'text';
        r(-1);
        return;
      }
      if (pointer.clicked) {
        const lHit = this.hit.learnRows.find((r) => pointer.hit(r.x, r.y, r.w, r.h));
        if (lHit) {
          this.learnIdx = lHit.idx;
          audio.playSfx('ok');
          const r = this.resolveChoice;
          this.resolveChoice = null;
          this.mode = 'text';
          r(lHit.idx < 4 ? lHit.idx : -1);
          return;
        }
      }
      if (input.pressed('up')) {
        audio.playSfx('tick');
        this.learnIdx = (this.learnIdx + 4) % 5;
      } else if (input.pressed('down')) {
        audio.playSfx('tick');
        this.learnIdx = (this.learnIdx + 1) % 5;
      } else if (input.pressed('b')) {
        audio.playSfx('back');
        const r = this.resolveChoice;
        this.resolveChoice = null;
        this.mode = 'text';
        r(-1);
      } else if (input.pressed('a')) {
        audio.playSfx('ok');
        const r = this.resolveChoice;
        this.resolveChoice = null;
        this.mode = 'text';
        r(this.learnIdx < 4 ? this.learnIdx : -1);
      }
    }
  }

  draw(ctx) {
    const L = this.computeLayout();
    clear(ctx, L.vw, L.vh, '#241811');

    ctx.save();
    ctx.beginPath();
    ctx.rect(0, 0, L.vw, L.arenaH);
    ctx.clip();
    drawArenaBg(ctx, this.b.bg || 'lawn', L);
    this.drawDino(ctx, 'foe', L.foeCx, L.foeBaseY, L.spriteScale);
    this.drawDino(ctx, 'player', L.plCx, L.plBaseY, L.spriteScale);
    this.drawLasso(ctx);
    this.fx.draw(ctx);
    ctx.restore();

    this.drawHudCards(ctx, L);
    this.drawBottom(ctx, L);
    this.drawBanner(ctx, L);
    if (this.mode === 'bag') this.drawBagModal(ctx, L);
    else if (this.mode === 'party') this.drawPartyModal(ctx, L);
    else if (this.mode === 'learn') this.drawLearnModal(ctx, L);
    else if (this.mode === 'lv') this.drawLvModal(ctx, L);
  }

  io() {
    const sc = this;
    return {
      refresh() {
        sc.syncSprites();
      },
      async text(str) {
        sc.msg = str || '';
        sc.mode = 'text';
        sc.msgWait = true;
        await new Promise((res) => {
          sc.resolveText = res;
        });
      },
      async hp(side, c, from, to) {
        const steps = 12;
        const orig = c.hp;
        for (let i = 1; i <= steps; i++) {
          c.hp = Math.round(from + ((to - from) * i) / steps);
          await nextFrame();
        }
        c.hp = orig;
      },
      async exp(c, from, to) {
        const steps = 10;
        const orig = c.exp;
        audio.playSfx('exp');
        for (let i = 1; i <= steps; i++) {
          c.exp = Math.round(from + ((to - from) * i) / steps);
          await nextFrame();
        }
        c.exp = orig;
      },
      async levelUp(c, oldS, newS) {
        audio.playSfx('levelup');
        sc.lvInfo = { c, oldS, newS };
        sc.mode = 'lv';
        await new Promise((res) => {
          sc.resolveText = res;
        });
      },
      async learnMove(c, moveId) {
        sc.learnMoveId = moveId;
        sc.learnIdx = 0;
        sc.mode = 'learn';
        return new Promise((res) => {
          sc.resolveChoice = res;
        });
      },
      async chooseAction() {
        sc.syncSprites();
        sc.mode = 'cmd';
        return new Promise((res) => {
          sc.resolveChoice = res;
        });
      },
      async chooseSwitch(_b, forced) {
        sc.syncSprites();
        const firstAlive = sc.b.player.party.findIndex(alive);
        sc.partyIdx = firstAlive >= 0 ? firstAlive : 0;
        sc.partyForced = !!forced;
        sc.mode = 'party';
        return new Promise((res) => {
          sc.resolveChoice = res;
        });
      },
      async anim(name, side, extra) {
        const slot = side ? sc.sprites[side] : null;
        if (name === 'intro') {
          sc.sprites.foe.alpha = 0;
          sc.sprites.player.alpha = 0;
          await wait(6);
          return;
        }
        if (name === 'send' && slot) {
          sc.syncSprites();
          audio.playSfx('send');
          slot.alpha = 1;
          slot.scale = 0.25;
          for (let i = 1; i <= 6; i++) {
            slot.scale = 0.25 + 0.75 * (i / 6);
            await nextFrame();
          }
          slot.scale = 1;
          audio.playSfx('cry');
          return;
        }
        if (name === 'recall' && slot) {
          audio.playSfx('swish');
          for (let i = 1; i <= 6; i++) {
            slot.scale = Math.max(0.1, 1 - i * 0.15);
            slot.alpha = Math.max(0, 1 - i / 6);
            await nextFrame();
          }
          slot.scale = 1;
          slot.alpha = 0;
          return;
        }
        if (name === 'faint' && slot) {
          audio.playSfx('faint');
          for (let i = 1; i <= 10; i++) {
            slot.oy = i * 3;
            slot.alpha = Math.max(0, 1 - i / 10);
            await nextFrame();
          }
          slot.oy = 0;
          slot.alpha = 0;
          return;
        }
        if (name === 'attack' || name === 'buff') {
          await playMoveFx(sc, side, extra);
          return;
        }
        if (name === 'gather') {
          await playMoveFx(sc, side, { id: 'gather', type: 'care', pow: 0 });
          return;
        }
        if (name === 'guard') {
          await playMoveFx(sc, side, Object.assign({ guard: true, pow: 0 }, extra && extra.move));
          return;
        }
        if (name === 'hit' && slot) {
          const r = extra || {};
          audio.playSfx(r.mult >= 2 ? 'hit2' : r.mult < 1 ? 'hit0' : 'hit');
          if (r.crit) flash(5);
          await flashSprite(sc, side, '#ffffff', 2);
          return;
        }
        if (name === 'heal') {
          audio.playSfx('heal');
          const pt = FX_CENTER[side || 'player'];
          sc.fx.rise(pt.x, pt.y, PAL.hpG, 10, 18);
          await wait(14);
          return;
        }
        if (name === 'stat') {
          audio.playSfx(extra ? 'up' : 'down');
          const pt = FX_CENTER[side || 'player'];
          if (extra) sc.fx.rise(pt.x, pt.y, PAL.gold, 8, 16);
          else sc.fx.rain(pt.x, pt.y, '#5888d8', 8, 16);
          await wait(12);
          return;
        }
        if (name === 'status') {
          audio.playSfx('status');
          const pt = FX_CENTER[side || 'player'];
          sc.fx.spark(pt.x, pt.y, extra === 'stun' ? '#f0b830' : '#7888d0', 10, 1.4, 16, 2);
          await wait(12);
          return;
        }
        if (name === 'mark') {
          audio.playSfx('stamp');
          const pt = FX_CENTER[side || 'player'];
          sc.fx.ring(pt.x, pt.y, PAL.gold, 24, 16);
          await wait(12);
          return;
        }
        if (name === 'spirit' && extra) {
          audio.playSfx('shine');
          sc.banner = { title: `【${extra.name}】`, sub: extra.desc || '' };
          await wait(32);
          sc.banner = null;
          return;
        }
        if (name === 'card' && extra) {
          audio.playSfx('shine');
          sc.banner = { title: `口诀·${extra.name}`, sub: extra.desc || '' };
          await wait(28);
          sc.banner = null;
          return;
        }
        if (name === 'catch') {
          const { shakes = 0, ok = false } = extra || {};
          audio.playSfx('throw');
          const p0 = FX_CENTER.player;
          const p1 = FX_CENTER.foe;
          for (let i = 0; i <= 14; i++) {
            const t = i / 14;
            sc.lasso = {
              x: p0.x + (p1.x - p0.x) * t,
              y: p0.y + (p1.y - p0.y) * t - Math.sin(t * Math.PI) * 28,
              r: 6 + Math.sin(t * Math.PI) * 5,
              rot: t * 8,
            };
            await nextFrame();
          }
          sc.sprites.foe.alpha = 0.35;
          for (let s = 0; s < shakes; s++) {
            audio.playSfx('shake');
            for (let k = -3; k <= 3; k++) {
              sc.lasso.x = p1.x + Math.sin(k) * 3;
              sc.lasso.rot += 0.25;
              await wait(2);
            }
            await wait(10);
          }
          if (ok) {
            audio.playSfx('caught');
            sc.fx.spark(p1.x, p1.y, PAL.gold, 14, 1.8, 22, 3);
            sc.sprites.foe.alpha = 0;
            sc.lasso = null;
            await wait(24);
          } else {
            audio.playSfx('buzz');
            sc.fx.spark(p1.x, p1.y, '#d4542c', 8, 1.6, 14, 2);
            sc.sprites.foe.alpha = 1;
            sc.lasso = null;
            await wait(10);
          }
        }
      },
    };
  }
}

function normalizeCfg(cfg = {}) {
  if (cfg.player && cfg.foe) return cfg;
  const foes = cfg.foes || (cfg.sp ? [[cfg.sp, cfg.level || 5]] : (cfg.trainer && cfg.trainer.party) || []);
  const bg = cfg.bg || (cfg.trainer && cfg.trainer.bg) || 'lawn';
  const b = createBattle(Object.assign({}, cfg, { foes }));
  b.bg = bg;
  return b;
}

export async function playBattle(cfg, onDone) {
  const b = normalizeCfg(cfg);
  const scene = new BattleScene(b);
  audio.playBgm(b.trainer && b.trainer.boss ? 'gym' : 'battle');
  scenes.push(scene);
  await fadeIn(200);
  const res = await runBattle(b, scene.io(), chooseFoeAction);
  await wait(8);
  await fadeOut(260);
  scenes.pop(scene);
  if (typeof onDone === 'function') onDone(res);
  return res;
}
