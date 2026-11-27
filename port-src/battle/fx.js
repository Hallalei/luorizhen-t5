import { flash, wait } from '../engine/core.js';
import { tint } from '../engine/gfx.js';
import { audio } from '../engine/audio.js';
import { getDinoSprite } from '../engine/sprites.js';
import { MOVE_TYPES } from '../data/dinos/types.js';

export const FX_CENTER = {
  foe: { x: 176, y: 36 },
  player: { x: 64, y: 84 },
};

function other(side) {
  return side === 'player' ? 'foe' : 'player';
}

export class FxKit {
  constructor() {
    this.particles = [];
    this.beams = [];
    this.overlays = [];
  }

  clear() {
    this.particles.length = 0;
    this.beams.length = 0;
    this.overlays.length = 0;
  }

  spark(x, y, col, n = 10, spd = 1.6, life = 18, size = 2) {
    for (let i = 0; i < n; i++) {
      const ang = (Math.PI * 2 * i) / n + (Math.random() - 0.5) * 0.4;
      const v = spd * (0.5 + Math.random() * 0.9);
      this.particles.push({
        kind: 'rect',
        x,
        y,
        vx: Math.cos(ang) * v,
        vy: Math.sin(ang) * v,
        g: 0.04,
        col,
        life,
        maxLife: life,
        size,
      });
    }
  }

  rise(x, y, col, n = 8, life = 22) {
    for (let i = 0; i < n; i++) {
      this.particles.push({
        kind: 'rect',
        x: x + (Math.random() - 0.5) * 32,
        y: y + 14 + Math.random() * 6,
        vx: (Math.random() - 0.5) * 0.35,
        vy: -(0.7 + Math.random() * 0.8),
        g: 0,
        col,
        life,
        maxLife: life,
        size: 2,
      });
    }
  }

  rain(x, y, col, n = 12, life = 20) {
    for (let i = 0; i < n; i++) {
      this.particles.push({
        kind: 'rect',
        x: x + (Math.random() - 0.5) * 44,
        y: y - 24 - Math.random() * 14,
        vx: (Math.random() - 0.5) * 0.6,
        vy: 1.6 + Math.random() * 1.1,
        g: 0.06,
        col,
        life,
        maxLife: life,
        size: 3,
      });
    }
  }

  ring(x, y, col, maxR = 26, life = 18) {
    this.particles.push({
      kind: 'ring',
      x,
      y,
      r: 4,
      maxR,
      col,
      life,
      maxLife: life,
    });
  }

  beam(x0, y0, x1, y1, col, width = 3, life = 14) {
    this.beams.push({ x0, y0, x1, y1, col, width, life, maxLife: life });
  }

  bolt(x0, y0, x1, y1, col = '#f4d040', life = 14) {
    this.beams.push({ x0, y0, x1, y1, col, width: 2, life, maxLife: life, jagged: true });
  }

  fadeOverlay(col, alpha = 0.25, life = 12) {
    this.overlays.push({ col, alpha, life, maxLife: life });
  }

  step() {
    for (let i = this.particles.length - 1; i >= 0; i--) {
      const p = this.particles[i];
      p.life--;
      if (p.life <= 0) {
        this.particles.splice(i, 1);
        continue;
      }
      if (p.kind === 'ring') {
        const t = 1 - p.life / p.maxLife;
        p.r = 4 + (p.maxR - 4) * t;
      } else {
        p.x += p.vx;
        p.y += p.vy;
        p.vy += p.g;
      }
    }
    for (let i = this.beams.length - 1; i >= 0; i--) {
      if (--this.beams[i].life <= 0) this.beams.splice(i, 1);
    }
    for (let i = this.overlays.length - 1; i >= 0; i--) {
      if (--this.overlays[i].life <= 0) this.overlays.splice(i, 1);
    }
  }

  draw(ctx) {
    for (const o of this.overlays) {
      ctx.save();
      ctx.globalAlpha = o.alpha * (o.life / o.maxLife);
      ctx.fillStyle = o.col;
      ctx.fillRect(0, 0, 240, 160);
      ctx.restore();
    }
    for (const b of this.beams) {
      ctx.save();
      ctx.globalAlpha = Math.max(0.25, b.life / b.maxLife);
      ctx.strokeStyle = b.col;
      ctx.lineWidth = b.width;
      ctx.beginPath();
      ctx.moveTo(b.x0, b.y0);
      if (b.jagged) {
        const mx = (b.x0 + b.x1) * 0.5 + (Math.random() - 0.5) * 14;
        const my = (b.y0 + b.y1) * 0.5 + (Math.random() - 0.5) * 12;
        ctx.lineTo(mx, my);
      }
      ctx.lineTo(b.x1, b.y1);
      ctx.stroke();
      ctx.restore();
    }
    for (const p of this.particles) {
      ctx.save();
      ctx.globalAlpha = Math.max(0.2, p.life / p.maxLife);
      if (p.kind === 'ring') {
        ctx.strokeStyle = p.col;
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(p.x, p.y, p.r, 0, Math.PI * 2);
        ctx.stroke();
      } else {
        ctx.fillStyle = p.col;
        ctx.fillRect(Math.round(p.x), Math.round(p.y), p.size, p.size);
      }
      ctx.restore();
    }
  }
}

function moveColor(move) {
  const mt = move && MOVE_TYPES[move.type];
  return (mt && mt.color) || '#d4743c';
}

export async function playMoveFx(scene, side, move) {
  const tgt = other(side);
  const srcPt = FX_CENTER[side];
  const tgtPt = FX_CENTER[tgt];
  const col = moveColor(move);
  const sp = scene.sprites[side];
  const kit = scene.fx;
  const dir = side === 'player' ? 1 : -1;
  const type = (move && move.type) || 'strike';

  // 后撤积蓄
  if (sp) sp.ox = -4 * dir;
  await wait(4);

  if (move && move.guard) {
    audio.playSfx('stamp');
    kit.ring(srcPt.x, srcPt.y, '#e0a030', 28, 16);
    if (sp) sp.ox = 0;
    await wait(14);
    return;
  }

  if (move && move.pow > 0) {
    // 前冲或光束投射
    if (sp) sp.ox = 9 * dir;
    if (type === 'thunder') {
      audio.playSfx('hit2');
      kit.fadeOverlay('#f4d040', 0.2, 8);
      kit.bolt(srcPt.x, srcPt.y - 6, tgtPt.x, tgtPt.y, col, 14);
      kit.spark(tgtPt.x, tgtPt.y, '#fff5a0', 10, 1.8, 16, 2);
      flash(4);
    } else if (type === 'wildfire' || type === 'scorch') {
      audio.playSfx('swish');
      kit.beam(srcPt.x, srcPt.y, tgtPt.x, tgtPt.y, col, 4, 12);
      kit.rise(tgtPt.x, tgtPt.y, col, 12, 20);
      kit.spark(tgtPt.x, tgtPt.y, '#f8b848', 10, 1.5, 16, 2);
    } else if (type === 'sandstorm' || type === 'mudslide') {
      audio.playSfx('rustle');
      kit.rain(tgtPt.x, tgtPt.y, col, 14, 18);
      kit.spark(tgtPt.x, tgtPt.y, col, 10, 1.4, 16, 3);
    } else if (type === 'rockfall' || type === 'crash') {
      audio.playSfx('hit2');
      kit.rain(tgtPt.x, tgtPt.y - 4, col, 8, 16);
      kit.ring(tgtPt.x, tgtPt.y, col, 26, 16);
      kit.spark(tgtPt.x, tgtPt.y, col, 12, 1.7, 16, 3);
    } else if (type === 'roar') {
      audio.playSfx('cry');
      kit.ring(srcPt.x, srcPt.y, col, 24, 14);
      kit.ring(tgtPt.x, tgtPt.y, col, 28, 16);
      kit.spark(tgtPt.x, tgtPt.y, col, 8, 1.3, 14, 2);
    } else {
      audio.playSfx('hit');
      kit.spark(tgtPt.x, tgtPt.y, col, 10, 1.8, 15, 2);
      kit.ring(tgtPt.x, tgtPt.y, col, 20, 12);
    }
    await wait(12);
    if (sp) sp.ox = 0;
    await wait(6);
    return;
  }

  // 变化/辅助/蓄气类
  if (sp) sp.ox = 0;
  if (move && move.id === 'gather') {
    audio.playSfx('absorb');
    kit.rise(srcPt.x, srcPt.y, '#58b8d8', 10, 20);
    kit.ring(srcPt.x, srcPt.y, '#58b8d8', 24, 16);
    await wait(16);
    return;
  }

  audio.playSfx('shine');
  const eff = (move && move.eff) || {};
  if (eff.heal) {
    kit.rise(srcPt.x, srcPt.y, '#48b868', 10, 20);
  } else if (eff.status || eff.foeBoost || eff.foeMark || eff.lock || eff.drainPP) {
    kit.beam(srcPt.x, srcPt.y, tgtPt.x, tgtPt.y, col, 2, 12);
    kit.spark(tgtPt.x, tgtPt.y, col, 9, 1.3, 16, 2);
  } else {
    kit.rise(srcPt.x, srcPt.y, col, 10, 18);
    kit.ring(srcPt.x, srcPt.y, col, 22, 14);
  }
  await wait(16);
}

export async function flashSprite(scene, side, color = '#ffffff', times = 2) {
  const sp = scene.sprites[side];
  if (!sp || !sp.c) return;
  const img = getDinoSprite(sp.c.sp);
  sp.tint = tint(img, color);
  for (let i = 0; i < times; i++) {
    sp.useTint = true;
    await wait(4);
    sp.useTint = false;
    await wait(4);
  }
  sp.tint = null;
}
