import * as core from '../engine/core.js';
const { input, pointer, screen, getFrame, wait } = core;
import { COL, drawWoodPanel, drawPaperPanel } from '../engine/ui.js';
import { drawText, drawTextCenter, drawTextRight, wrapText } from '../engine/font.js';
import { audio } from '../engine/audio.js';
import { getCell, getDinoSprite, getDuckSprite, getHudIcon } from '../engine/sprites.js';
import { BADGES } from '../data/config.js';
import { OUTFITS } from '../data/items.js';
import { ALL_SPECIES, LINES, CARDS, FORMS } from '../data/dinos/index.js';
import { dinoName } from '../systems/session.js';

function sparkleRing(ctx, cx, cy, r, t, color = '#f2c14e') {
  ctx.fillStyle = color;
  for (let i = 0; i < 8; i++) {
    const a = (i * Math.PI) / 4 + t * 0.05;
    const px = Math.round(cx + Math.cos(a) * r);
    const py = Math.round(cy + Math.sin(a) * r);
    ctx.fillRect(px, py, 2, 2);
  }
}

const dismissed = () => {
  if (pointer.clicked) { pointer.consume(); return true; }
  return input.pressed('a') || input.pressed('b');
};

export async function showBadgeCeremony({ badge, party = [] }) {
  const bIdx = Math.max(0, BADGES.findIndex((b) => b.id === badge.id));
  audio.jingle('badge');
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      const t = getFrame();
      ctx.fillStyle = 'rgba(20, 12, 8, 0.78)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 224);
      const ph = 136;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, '获得边疆星章！', W / 2, oy + 10, '#9c4534');

      const icon = getCell('badges', bIdx, 0, 24, 24);
      ctx.drawImage(icon, W / 2 - 12, oy + 28);
      if (t % 20 < 14) sparkleRing(ctx, W / 2, oy + 40, 20, t);

      drawTextCenter(ctx, badge.name || '边疆星章', W / 2, oy + 60, COL.ink);
      drawTextCenter(ctx, `驯养上限提升至 Lv${badge.cap || 10}`, W / 2, oy + 76, COL.blue);

      const row = party.slice(0, 3);
      const startX = W / 2 - row.length * 16;
      for (let i = 0; i < row.length; i++) {
        const sp = getDinoSprite(row[i].sp);
        ctx.drawImage(sp, 0, 0, 64, 64, startX + i * 32, oy + 92, 28, 28);
      }
      drawTextCenter(ctx, '点击或按确认继续', W / 2, oy + ph - 18, COL.ink2);
    },
    (s, close) => {
      if (dismissed()) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

export async function showCardCeremony({ cardId, card }) {
  const c = card || CARDS[cardId] || { name: '秘传口诀', desc: '关键时刻扭转战局。' };
  audio.playSfx('jingle');
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      const t = getFrame();
      ctx.fillStyle = 'rgba(20, 12, 8, 0.76)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 212);
      const ph = 124;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, '领悟战术口诀！', W / 2, oy + 10, '#9c4534');

      drawWoodPanel(ctx, W / 2 - 24, oy + 26, 48, 30);
      drawTextCenter(ctx, c.name, W / 2, oy + 35, '#fde6a2');
      if (t % 16 < 10) sparkleRing(ctx, W / 2, oy + 41, 24, t);

      const lines = wrapText(c.desc || c.hint || '', pw - 24).slice(0, 3);
      for (let i = 0; i < lines.length; i++) {
        drawTextCenter(ctx, lines[i], W / 2, oy + 64 + i * 13, COL.ink);
      }
      drawTextCenter(ctx, '点击或按确认收下', W / 2, oy + ph - 18, COL.ink2);
    },
    (s, close) => {
      if (dismissed()) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

export async function showOutfitCeremony({ outfitId }) {
  const o = OUTFITS.find((x) => x.id === outfitId) || { name: '新行装', desc: '换上一身干净的边疆行装。' };
  audio.playSfx('jingle');
  let curtain = 28;
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      const t = getFrame();
      ctx.fillStyle = 'rgba(20, 12, 8, 0.78)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 208);
      const ph = 124;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, '解锁新衣裳！', W / 2, oy + 10, '#9c4534');

      const duck = getDuckSprite(0, [0, 1, 3, 2][(t >> 4) % 4]);
      ctx.drawImage(duck, 0, 0, 16, 32, W / 2 - 12, oy + 26, 24, 48);
      if (curtain > 0) {
        ctx.fillStyle = '#9c4534';
        ctx.fillRect(W / 2 - 22, oy + 26, curtain, 48);
        ctx.fillRect(W / 2 + 22 - curtain, oy + 26, curtain, 48);
      }
      drawTextCenter(ctx, o.name, W / 2, oy + 78, COL.ink);
      drawTextCenter(ctx, (o.desc || '').slice(0, 18), W / 2, oy + 93, COL.ink2);
      drawTextCenter(ctx, '可在大面板换装', W / 2, oy + 107, COL.blue);
    },
    (s, close) => {
      if (curtain > 0) curtain = Math.max(0, curtain - 2);
      else if (dismissed()) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

export async function showNewDinoCeremony({ dino, title = '新伙伴加入！' }) {
  const sp = ALL_SPECIES[dino.sp] || {};
  const lineInfo = LINES[sp.line] || {};
  audio.jingle('catch');
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      const t = getFrame();
      ctx.fillStyle = 'rgba(20, 12, 8, 0.78)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 232);
      const ph = 138;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, title, W / 2, oy + 10, '#9c4534');

      const sprite = getDinoSprite(dino.sp);
      const bob = Math.round(Math.sin(t * 0.12) * 2);
      const sprS = pw < 210 ? 52 : 64;
      ctx.drawImage(sprite, 0, 0, 64, 64, ox + 10, oy + 28 + bob, sprS, sprS);

      const rx = ox + sprS + 16;
      drawText(ctx, dinoName(dino), rx, oy + 30, COL.ink);
      drawText(ctx, `Lv${dino.level || 1} · ${FORMS[dino.form || 0] || '破壳'}`, rx, oy + 45, COL.blue);
      drawText(ctx, `${lineInfo.name || ''} · ${sp.era || ''}`, rx, oy + 59, COL.ink2);
      const lines = wrapText(sp.persona || sp.dex || '', Math.max(88, pw - sprS - 24)).slice(0, 3);
      for (let i = 0; i < lines.length; i++) {
        drawText(ctx, lines[i], rx, oy + 75 + i * 13, COL.ink);
      }
      drawTextCenter(ctx, '点击或按确认收好', W / 2, oy + ph - 17, COL.ink2);
    },
    (s, close) => {
      if (dismissed()) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

export async function showHatchCeremony({ spId, eggName = '温热的龙蛋', dino }) {
  let step = 0;
  audio.playSfx('tick');
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20, 12, 8, 0.82)';
      ctx.fillRect(0, 0, W, H);
      const pw = 180;
      const ph = 112;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, eggName, W / 2, oy + 12, COL.ink);
      const shake = step > 20 && step < 75 ? (step % 6 < 3 ? -2 : 2) : 0;
      ctx.fillStyle = '#f5e7c9';
      ctx.beginPath();
      ctx.ellipse(W / 2 + shake, oy + 56, 14, 18, 0, 0, Math.PI * 2);
      ctx.fill();
      ctx.strokeStyle = '#6c4932';
      ctx.stroke();
      if (step > 45) {
        ctx.strokeStyle = '#9c4534';
        ctx.beginPath();
        ctx.moveTo(W / 2 + shake - 6, oy + 52);
        ctx.lineTo(W / 2 + shake, oy + 58);
        ctx.lineTo(W / 2 + shake + 7, oy + 50);
        ctx.stroke();
      }
      drawTextCenter(ctx, step < 65 ? '蛋壳在轻轻晃动……' : '咔嚓！要破壳了！', W / 2, oy + 86, COL.ink2);
    },
    (s, close) => {
      step++;
      if (step === 25 || step === 50) audio.playSfx('tick');
      if (step >= 85) close();
    },
  );
  if (dino) await showNewDinoCeremony({ dino, title: '幼龙破壳而出！' });
  else await showNewDinoCeremony({ dino: { sp: spId, level: 1, form: 0 }, title: '幼龙破壳而出！' });
  await wait(4);
}

export async function showStampCard({ stamps = [], total = 6, title = '白盐湾六信物集章卡' }) {
  audio.playSfx('ok');
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20, 12, 8, 0.75)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 224);
      const ph = 124;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, title, W / 2, oy + 10, COL.ink);
      const cellW = Math.floor((pw - 32) / 3);
      for (let i = 0; i < total; i++) {
        const col = i % 3;
        const row = Math.floor(i / 3);
        const bx = ox + 14 + col * (cellW + 2);
        const by = oy + 30 + row * 34;
        const bw = cellW - 2;
        const got = i < stamps.length;
        ctx.fillStyle = got ? '#fde6a2' : '#e6d8be';
        ctx.fillRect(bx, by, bw, 28);
        ctx.strokeStyle = got ? '#9c4534' : '#9c866b';
        ctx.strokeRect(bx + 0.5, by + 0.5, bw - 1, 27);
        drawTextCenter(ctx, got ? (stamps[i] || '已印') : `信物${i + 1}`, bx + bw / 2, by + 8, got ? '#9c4534' : COL.ink2);
      }
      drawTextCenter(ctx, `已收集 ${stamps.length} / ${total} · 点击继续`, W / 2, oy + ph - 18, COL.ink2);
    },
    (s, close) => {
      if (dismissed()) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

export async function showTrainRide({ from = '落日镇', to = '白盐湾', lineName = '西部蒸汽支线' }) {
  let frame = 0;
  audio.playSfx('step');
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = '#2d1c2e';
      ctx.fillRect(0, 0, W, H);
      const midY = Math.floor(H * 0.45);
      ctx.fillStyle = '#9c4534';
      ctx.fillRect(0, midY - 12, W, 38);
      ctx.fillStyle = '#47251d';
      ctx.fillRect(0, midY + 26, W, H - midY - 26);

      for (let i = 0; i < Math.ceil(W / 48) + 2; i++) {
        const px = W - ((frame * 4 + i * 48) % (W + 48));
        ctx.fillStyle = '#231610';
        ctx.fillRect(px, midY - 8, 3, 36);
        ctx.fillRect(px - 4, midY - 4, 11, 2);
      }

      ctx.fillStyle = '#8b735a';
      ctx.fillRect(0, midY + 42, W, 2);
      ctx.fillRect(0, midY + 46, W, 2);

      const tx = Math.floor((W - 118) / 2) + Math.round(Math.sin(frame * 0.25));
      const ty = midY + 20 + (frame % 8 < 4 ? 0 : -1);
      ctx.fillStyle = '#231610';
      ctx.fillRect(tx, ty + 6, 118, 18);
      ctx.fillRect(tx + 82, ty, 24, 24);
      ctx.fillRect(tx + 12, ty - 2, 10, 8);
      ctx.fillStyle = '#d46b38';
      ctx.fillRect(tx + 2, ty + 14, 114, 3);
      ctx.fillStyle = '#f2c14e';
      for (let w = 0; w < 4; w++) ctx.fillRect(tx + 12 + w * 26, ty + 20, 8, 6);

      drawTextCenter(ctx, lineName, W / 2, Math.max(16, midY - 48), '#fde6a2');
      drawTextCenter(ctx, `${from}  >>>  ${to}`, W / 2, Math.max(32, midY - 32), '#f7efe0');
    },
    (s, close) => {
      frame++;
      if (frame % 14 === 0) audio.playSfx('step');
      if (frame >= 72) close();
    },
  );
}

export async function showSleepSummary(summary) {
  const { daysCount = 1, passedOut = false, breakdown = { cats: {}, items: [], total: 0 }, moneyAfter = 500 } = summary || {};
  const cats = breakdown.cats || {};
  let tick = 0;
  audio.playSfx('jingle');

  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = '#181428';
      ctx.fillRect(0, 0, W, H);
      for (let i = 0; i < 18; i++) {
        const sx = (i * 53 + 17) % W;
        const sy = (i * 29 + 11) % Math.max(40, H - 80);
        ctx.fillStyle = (tick + i * 7) % 30 < 18 ? '#fde6a2' : '#9ca8d0';
        ctx.fillRect(sx, sy, 2, 2);
      }

      const pw = Math.min(W - 12, 280);
      const ph = 166;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 20, pw - 8, ph - 24);
      drawTextCenter(ctx, `隔夜出货箱结算 · 第 ${daysCount} 天晨`, W / 2, oy + 5, '#fff8ea');

      const rows = [
        [8, '牧场耕作收成', cats.crop | 0],
        [10, '绿洲垂钓河鲜', cats.fish | 0],
        [11, '荒原拾遗野采', cats.find | 0],
        [7, '其余寄卖杂货', cats.other | 0],
      ];
      for (let i = 0; i < rows.length; i++) {
        const [iconIdx, label, val] = rows[i];
        const ry = oy + 28 + i * 20;
        ctx.drawImage(getHudIcon(iconIdx), ox + 14, ry);
        drawText(ctx, label, ox + 36, ry + 2, COL.ink);
        drawTextRight(ctx, `+${val} G`, ox + pw - 16, ry + 2, val > 0 ? '#9c4534' : COL.ink2);
      }

      ctx.fillStyle = '#c4ae8c';
      ctx.fillRect(ox + 14, oy + 112, pw - 28, 1);
      drawText(ctx, '今日入账', ox + 16, oy + 118, COL.ink);
      drawTextRight(ctx, `+${breakdown.total | 0} G（余额 ${moneyAfter} G）`, ox + pw - 16, oy + 118, '#b85a18');

      if (passedOut) {
        drawTextCenter(ctx, '夜深熬太晚晕倒了，次日精力恢复打折', W / 2, oy + 136, COL.red);
      } else {
        drawTextCenter(ctx, '清晨 06:00 · 点击或按确认起床', W / 2, oy + 138, COL.ink2);
      }
    },
    (s, close) => {
      tick++;
      if (tick > 20 && dismissed()) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

export const ceremony = {
  badge: showBadgeCeremony,
  card: showCardCeremony,
  outfit: showOutfitCeremony,
  newDino: showNewDinoCeremony,
  hatch: showHatchCeremony,
  stampCard: showStampCard,
  trainRide: showTrainRide,
  sleepSummary: showSleepSummary,
};
