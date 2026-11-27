import { NUM } from '../data/config.js';
import { ITEMS, FISH, FINDS } from '../data/items.js';
import { FEST } from '../data/town_life.js';
import { PAL } from '../engine/gfx.js';
import { drawTextCenter } from '../engine/font.js';
import { drawBox, sayDialog, choiceMenu } from '../engine/ui.js';
import * as core from '../engine/core.js';
const { input, pointer, screen, getFrame } = core;
import { audio } from '../engine/audio.js';
import { clock, season } from './clock.js';
import { session } from './session.js';

const NF = NUM.fish;

function fishPool() {
  const n = season.now();
  const slot = clock.slot();
  return Object.keys(FISH)
    .filter((id) => {
      const f = FISH[id];
      return f.in.includes(n.s) && (!f.at || f.at.includes(slot)) && (!f.wx || f.wx.includes(n.wx));
    })
    .map((id) => [id, FISH[id].w]);
}

function weightedPick(pool) {
  let sum = 0;
  for (const [, w] of pool) sum += w;
  let r = Math.random() * sum;
  for (const [id, w] of pool) {
    r -= w;
    if (r < 0) return id;
  }
  return pool[pool.length - 1][0];
}

function reel(hard) {
  const zoneW = NF.zone[hard] || 32;
  const speed = NF.speed[hard] || 2.4;
  const zone = 20 + Math.floor(Math.random() * (160 - zoneW - 20));
  let wait = 50 + Math.floor(Math.random() * 90);
  let x = 0;
  let dir = 1;
  let t = 0;
  let res = null;
  let hold = 0;
  return screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20,40,70,0.55)';
      ctx.fillRect(0, 0, W, H);
      const bx = Math.floor((W - 200) / 2);
      const by = Math.floor((H - 72) / 2);
      drawBox(ctx, bx, by, 200, 72, { accent: '#48a8f0' });
      if (wait > 0) {
        drawTextCenter(ctx, `水面飘着浮标${'.'.repeat(1 + ((getFrame() >> 4) % 3))}`, W / 2, by + 16, PAL.ink, PAL.shadow);
        drawTextCenter(ctx, '等波纹动了再点击或按确认！', W / 2, by + 40, PAL.dim);
        return;
      }
      drawTextCenter(
        ctx,
        res === null ? '趁现在！指针进绿格时点击或确认' : res ? '拽上来啦！' : '差一点让它挣脱了……',
        W / 2,
        by + 10,
        res === false ? '#c03a2a' : PAL.ink,
        PAL.shadow
      );
      ctx.fillStyle = '#3a3a48'; ctx.fillRect(bx + 18, by + 36, 164, 14);
      ctx.fillStyle = '#c8d4e8'; ctx.fillRect(bx + 20, by + 38, 160, 10);
      ctx.fillStyle = '#58c878'; ctx.fillRect(bx + 20 + zone, by + 38, zoneW, 10);
      ctx.fillStyle = '#e84838'; ctx.fillRect(bx + 20 + Math.round(x) - 1, by + 34, 3, 18);
      ctx.fillStyle = '#8a94a8'; ctx.fillRect(bx + 20, by + 56, Math.max(0, 160 - t * 0.7), 2);
    },
    (s, done) => {
      const A = input.pressed('a') || pointer.clicked;
      if (pointer.clicked) pointer.consume();
      if (res !== null) {
        if (++hold > 40 || (hold > 12 && A)) done(res);
        return;
      }
      if (wait > 0) {
        wait--;
        if (A) { res = false; wait = 0; audio.playSfx('buzz'); }
        else if (wait === 0) audio.playSfx('encounter');
        return;
      }
      t++;
      x += dir * speed;
      if (x >= 159) { x = 159; dir = -1; }
      else if (x <= 0) { x = 0; dir = 1; }
      if (A) {
        res = x >= zone && x <= zone + zoneW;
        audio.playSfx(res ? 'item' : 'buzz');
      } else if (t * 0.7 >= 160) {
        res = false;
        audio.playSfx('buzz');
      }
    }
  );
}

async function castLine(activeFest) {
  const h = session.homeState();
  const d = session.g.day;
  const pool = fishPool();
  if (!pool.length) { await sayDialog('这会儿水面风平浪静，换个钟点再来下竿吧。'); return; }
  if (!session.spendEnergy(NUM.energy.cost.fish)) { await sayDialog('累得甩不动钓竿了，先歇会儿或吃顿饭吧。'); return; }
  const id = weightedPick(pool);
  const ok = await reel(FISH[id].hard);
  if (!ok) { await sayDialog('线头猛地一沉又轻了，被它吐钩溜走了。'); return; }
  if (ITEMS[id].k === 'fish' && Math.random() < NF.koi) {
    await sayDialog('哟！拖上来一条金红锦鲤，冲你摆摆尾又扑通跳回绿洲水里。');
    return;
  }
  session.addItem(id);
  const s = season.now().s;
  const fresh = ITEMS[id].k === 'fish' && !h.log.fs.some((a) => a.includes(id));
  if (ITEMS[id].k === 'fish') {
    if (!h.log.fs[s].includes(id)) h.log.fs[s].push(id);
    h.log.fc++;
    session.noteTodo('fish');
  }
  await sayDialog(`钓上了「${ITEMS[id].name}」！${fresh ? '（头一回见着的新河鲜！）' : ''}`);
  if (activeFest && ITEMS[id].k === 'fish') {
    const L = (h.fest[activeFest.key] = h.fest[activeFest.key] || {});
    L.n = (L.n | 0) + 1;
  }
  const hr = clock.now().getHours();
  if (d && !d.gd && hr >= NF.patrol.from && hr < NF.patrol.to && Math.random() < NF.patrol.chance) {
    d.gd = 1;
    await sayDialog('岸边巡街的老姜路过瞧了一眼：「水里还有菊石呢，悠着点别把岸边水草踩秃了。」', { name: '老姜' });
  }
}

async function fishFestAward(f) {
  const h = session.homeState();
  const L = (h.fest[f.key] = h.fest[f.key] || {});
  const n = L.n | 0;
  await sayDialog(`冰鳞冬钓赛第 ${f.phase + 1} 天！你已经拉上来 ${n} 条河鲜了。`, { name: '老姜' });
  const R = FEST.fishing.tiers;
  let got = false;
  for (const t of R) {
    if (n >= t.n && !L['r' + t.n]) {
      L['r' + t.n] = 1;
      got = true;
      if (t.money) session.g.money += t.money;
      if (t.keep) session.addKeep(t.keep);
      if (t.item) session.addItem(t.item[0], t.item[1]);
      audio.playSfx('item');
      await sayDialog(`够了 ${t.n} 条档位！领到奖赏！`, { name: '老姜' });
    }
  }
  const next = R.find((t) => n < t.n);
  if (!got) await sayDialog(next ? `再钓够 ${next.n - n} 条就能领下一档赏钱啦！` : '今年冬钓赛全部档位你都拿满啦！', { name: '老姜' });
}

export async function interactPond() {
  if (!session.dailyActive()) { await sayDialog('绿洲水清得能照见天上的云，等领了伙伴再来试试竿吧。'); return; }
  const today = clock.day();
  const f = season.fest(today);
  const fishingFest = f && f.f.id === 'fishing' ? f : null;
  const opts = ['甩一竿', '看看水面'];
  if (fishingFest) opts.push('冬钓赛领赏');
  opts.push('收竿');
  for (;;) {
    const k = await choiceMenu(opts, { prompt: fishingFest ? '冰鳞冬钓赛正热闹着呢！' : '绿洲水波晃着几尾影儿。', cancel: opts.length - 1 });
    if (k === 0) { await castLine(fishingFest); continue; }
    if (k === 1) {
      const koi = Math.max(1, session.g.badges.length);
      await sayDialog(`水底闪过几尾金红锦鲤，大伙凑过来数着已经有 ${koi} 条了。`);
    } else if (fishingFest && k === 2) {
      await fishFestAward(fishingFest);
    }
    return;
  }
}

function spawnsForDay(t) {
  const sp = FINDS.spots;
  const s = season.of(t);
  const out = {};
  const n = NUM.finds;
  for (let k = 0; k < n; k++) {
    let i = season.hash(t * 4 + k) % sp.length;
    while (out[i] !== undefined) i = (i + 1) % sp.length;
    const lost = k === n - 1 && season.hash(t + 9) % 2 === 0;
    const list = lost ? FINDS.lost : FINDS.season[s];
    out[i] = list[season.hash(t * 7 + k) % list.length];
  }
  return out;
}

let spCache = { t: -1, m: {} };

export function findAtSpot(i) {
  const d = session.g && session.g.day;
  if (!d || !session.dailyActive()) return null;
  if (spCache.t !== d.d) spCache = { t: d.d, m: spawnsForDay(d.d) };
  return spCache.m[i] !== undefined && !(d.fg || []).includes(i) ? spCache.m[i] : null;
}

export async function pickUpFind(i) {
  const id = findAtSpot(i);
  if (!id) return;
  const d = session.g.day;
  (d.fg = d.fg || []).push(i);
  session.addItem(id);
  session.noteTodo('find');
  audio.playSfx('item');
  const isLost = ITEMS[id].k === 'lost';
  await sayDialog(isLost ? `草丛里捡到一只${ITEMS[id].name}，回头交给镇公所的小满或老姜问问是谁掉的！` : `路边拾起了一样「${ITEMS[id].name}」！`);
}

export function stepForage(x, y, onPick) {
  if (!session.g || session.g.map !== 'route1') return false;
  const i = FINDS.spots.findIndex(([sx, sy]) => sx === x && sy === y);
  if (i < 0 || !findAtSpot(i)) return false;
  onPick(() => pickUpFind(i));
  return true;
}

export function drawFindSpot(ctx, sx, sy, i) {
  const id = findAtSpot(i);
  if (!id) return;
  const k = ITEMS[id].k;
  const bob = (getFrame() >> 5) % 2;
  ctx.fillStyle = 'rgba(0,0,0,0.22)';
  ctx.fillRect(sx + 5, sy + 12, 6, 2);
  ctx.fillStyle =
    k === 'lost'
      ? '#4a8ae0'
      : {
          w_flower: '#f070a0', w_clover: '#3aa85a', w_lotus: '#7ac06a', w_amber: '#e89830',
          w_chestnut: '#8a4a2a', w_ginkgo: '#f0c030', w_pine: '#7a5a3a', w_plum: '#f8d048',
        }[id] || '#ffffff';
  ctx.fillRect(sx + 5, sy + 7 - bob, 6, 5);
  ctx.fillRect(sx + 6, sy + 6 - bob, 4, 1);
  if ((getFrame() >> 4) % 4 === 0) {
    ctx.fillStyle = '#ffffff';
    ctx.fillRect(sx + 12, sy + 4, 1, 3);
    ctx.fillRect(sx + 11, sy + 5, 3, 1);
  }
}

export const forage = {
  interactPond,
  findAtSpot,
  pickUpFind,
  stepForage,
  drawFindSpot,
};
