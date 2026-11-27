import { NUM } from '../data/config.js';
import { ITEMS, CROPS, GEAR, SHOPS, shopTable } from '../data/items.js';
import { ROUTE1_PLOTS } from '../data/maps/ring1_sunset.js';
import { PAL } from '../engine/gfx.js';
import { drawText, drawTextRight, wrapText } from '../engine/font.js';
import { drawBox, drawPaperPanel, drawWoodPanel, cursor, sayDialog, choiceMenu, askConfirm } from '../engine/ui.js';
import * as core from '../engine/core.js';
const { input, pointer, screen, getFrame } = core;
import { audio } from '../engine/audio.js';
import { getImage, getCell, drawBlobTile } from '../engine/sprites.js';
import { clock, season } from './clock.js';
import { session, onNewDay, showToast } from './session.js';

export let PLOTS = ROUTE1_PLOTS || [
  [2, 19], [3, 19], [4, 19], [5, 19],
  [2, 20], [3, 20], [4, 20], [5, 20],
  [2, 21], [3, 21], [4, 21], [5, 21],
];

export function setFarmPlots(coords) {
  if (Array.isArray(coords) && coords.length >= 6) {
    PLOTS = coords;
  }
}

const BUY = shopTable('buys');
const ADD = shopTable('add');
const SHOP_NAMES = shopTable('name');
const FAST = NUM.seedFast;

const planted = (p) => !!(p && p.c && CROPS[p.c]);
const ripe = (p) => !!(planted(p) && p.g >= CROPS[p.c].days);
const cropName = (c) => (ITEMS[c] ? ITEMS[c].name : c);
const quick = (p) => !!(planted(p) && p.q > 0 && !ripe(p));

function plotWatered(h, p, day) {
  return h.farm.w === day || (p && p.w === day) || season.wet(day) || !!h.gear.sprinkler || h.pal === 'mianshen';
}

function watered(h, day) {
  return h.farm.w === day || season.wet(day) || !!h.gear.sprinkler || h.pal === 'mianshen';
}

export function growFarm(t) {
  const h = session.homeState();
  const f = h.farm;
  const from = Math.max(f.d || t, t - 60);
  for (let day = from; day < t; day++) {
    for (const p of f.p) {
      if (planted(p) && plotWatered(h, p, day)) {
        p.g = Math.min(CROPS[p.c].days, p.g + 1);
      }
    }
    if (planted(h.pot)) h.pot.g = Math.min(CROPS[h.pot.c].days, h.pot.g + 1);
  }
  f.d = t;
}

onNewDay((_, t) => growFarm(t));

export function stepFarm() {
  const g = session.g;
  const h = g && g.home;
  if (!h || !h.farm || !Array.isArray(h.farm.p)) return;
  const list = h.farm.p.concat([h.pot]);
  if (!list.some(quick)) return;
  const wet = watered(h, clock.day());
  let done = null;
  list.forEach((p, i) => {
    if (!quick(p) || (i < 12 && !wet)) return;
    if (--p.q <= 0) {
      delete p.q;
      p.g = CROPS[p.c].days;
      done = p;
    }
  });
  if (done) {
    showToast(`${done === h.pot ? '花盆里' : '牧场菜地'}的${cropName(done.c)}熟透啦！`);
  }
}

export function farmStatus() {
  const g = session.g;
  const h = g && g.home;
  if (!h || !h.farm || !Array.isArray(h.farm.p)) return null;
  const f = h.farm;
  const plots = f.p.filter(planted);
  const all = plots.concat(planted(h.pot) ? [h.pot] : []);
  const where = plots.length || !planted(h.pot) ? '菜地' : '花盆';
  if (!all.length) {
    const s = season.of(clock.day());
    const hasSeed = session.bagIds((it) => it.k === 'seed' && (s === 3 ? CROPS[it.crop].pot : CROPS[it.crop].in.includes(s))).length > 0;
    if (hasSeed) return { text: s === 3 ? '冬天可在室内花盆下种' : '牧场菜地还空着呢', ripe: false };
    return null;
  }
  if (all.some(ripe)) return { text: `${where}里有熟菜可收`, ripe: true };
  const head = plots.length ? `地里种着 ${plots.length} 格` : '花盆里种着一株';
  if (plots.length && !watered(h, clock.day())) return { text: `${head} · 今日未浇水`, ripe: false };
  if (all.some(quick)) return { text: `${head} · 速生发芽中`, ripe: false };
  const left = Math.min(...all.map((p) => CROPS[p.c].days - p.g));
  return { text: `${head} · 还差 ${left} 天`, ripe: false };
}

export function pickItemList(title, ids, opts = {}) {
  if (!ids.length) return Promise.resolve(null);
  let i = 0;
  let top = 0;
  const ROWS = 6;
  return screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20,14,10,0.62)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 260);
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.max(8, Math.floor((H - 164) / 2));
      drawWoodPanel(ctx, ox, oy, pw, 112);
      drawPaperPanel(ctx, ox + 4, oy + 18, pw - 8, 90);
      drawText(ctx, title, ox + 10, oy + 4, '#fff8ea');
      if (ids.length > ROWS) drawTextRight(ctx, `${i + 1}/${ids.length}`, ox + pw - 10, oy + 4, '#eadcc3');
      ids.slice(top, top + ROWS).forEach((id, k) => {
        const y = oy + 23 + k * 14;
        if (top + k === i) {
          ctx.fillStyle = 'rgba(224, 160, 48, 0.28)';
          ctx.fillRect(ox + 8, y - 1, pw - 16, 13);
        }
        const it = ITEMS[id] || {};
        drawText(ctx, opts.name ? opts.name(id) : it.name, ox + 22, y, PAL.ink, PAL.shadow);
        drawTextRight(ctx, opts.right ? opts.right(id) : '×' + session.countItem(id), ox + pw - 14, y, PAL.dim);
        if (top + k === i) cursor(ctx, ox + 11, y + 2);
      });
      drawPaperPanel(ctx, ox, oy + 114, pw, 48);
      const id = ids[i];
      const desc = opts.desc ? opts.desc(id) : (ITEMS[id] || {}).desc || '';
      wrapText(desc, pw - 20).slice(0, 2).forEach((ln, k) => drawText(ctx, ln, ox + 10, oy + 121 + k * 16, PAL.ink, PAL.shadow));
    },
    (s, done) => {
      const W = core.W;
      const H = core.H;
      const n = ids.length;
      const pw = Math.min(W - 12, 260);
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.max(8, Math.floor((H - 164) / 2));
      if (pointer.moved || pointer.clicked) {
        for (let k = 0; k < Math.min(ROWS, n - top); k++) {
          const y = oy + 23 + k * 14;
          if (pointer.hit(ox + 8, y - 1, pw - 16, 14)) {
            i = top + k;
            if (pointer.clicked) {
              pointer.consume();
              audio.playSfx('ok');
              done(ids[i]);
              return;
            }
          }
        }
        if (pointer.clicked) {
          pointer.consume();
          if (!pointer.hit(ox, oy, pw, 162)) {
            audio.playSfx('back');
            done(null);
          }
          return;
        }
      }
      if (pointer.wheel) {
        const dir = pointer.wheel > 0 ? 1 : -1;
        pointer.consume();
        i = (i + dir + n) % n;
        audio.playSfx('tick');
      }
      if (input.repeat('up')) { i = (i + n - 1) % n; audio.playSfx('tick'); }
      if (input.repeat('down')) { i = (i + 1) % n; audio.playSfx('tick'); }
      top = Math.max(0, Math.min(Math.max(0, n - ROWS), i < top ? i : i >= top + ROWS ? i - ROWS + 1 : top));
      if (input.pressed('a')) { audio.playSfx('ok'); done(ids[i]); }
      else if (input.pressed('b') || pointer.rightClicked) { pointer.consume(); audio.playSfx('back'); done(null); }
    }
  );
}

function seedsFor(pot) {
  const s = season.of(clock.day());
  return session.bagIds((it) => it.k === 'seed' && (pot ? CROPS[it.crop].pot : CROPS[it.crop].in.includes(s)));
}

function harvestOne(p) {
  const c = CROPS[p.c];
  const h = session.homeState();
  const s = season.of(clock.day());
  session.addItem(p.c, 1);
  if (!h.log.cs[s].includes(p.c)) h.log.cs[s].push(p.c);
  session.noteTodo('crop');
  if (c.again) {
    p.g = c.days - c.again;
    delete p.q;
    return p;
  }
  return null;
}

async function waterPlots() {
  session.rollDay();
  const h = session.homeState();
  const t = clock.day();
  if (!h.farm.p.some(Boolean)) { await sayDialog('地里还没下种呢，先挑一块土撒下菜籽吧。'); return; }
  if (season.wet(t)) { await sayDialog('今儿天上下着雨雪，土早就湿透啦，不用动手浇。'); return; }
  if (h.gear.sprinkler) { await sayDialog('木槽引水渠正在自己滴水呢，省得挑桶跑啦。'); return; }
  if (h.pal === 'mianshen') { await sayDialog('棉婶一早顺手帮你把菜地全浇透了。'); return; }
  if (h.farm.w === t) { await sayDialog('今天菜地已经浇得水灵灵的了。'); return; }
  if (!session.spendEnergy(NUM.energy.cost.water)) { await sayDialog('太累了抡不动水桶，去喝点热的再干吧。'); return; }
  h.farm.w = t;
  audio.playSfx('heal');
  await sayDialog('拎起水桶把牧场菜地浇了一遍，泥土润润地渗开水光。');
}

async function plantSeed(plotIdx, pot = false) {
  const h = session.homeState();
  const s = season.of(clock.day());
  if (!pot && s === 3) { await sayDialog('大冬天地冻得梆硬，露天菜地种不活，先去屋檐花盆里种吧。'); return false; }
  const seeds = seedsFor(pot);
  if (!seeds.length) {
    const any = session.bagIds((it) => it.k === 'seed').length;
    await sayDialog(any ? `兜里的菜籽眼下${pot ? '不适合种在花盆' : season.NAMES[s] + '季发不了芽'}。` : '兜里没有菜籽，去九筒杂货铺买几包吧。');
    return false;
  }
  const id = await pickItemList(pot ? '往花盆里种哪样？' : '这格种什么菜籽？', seeds, {
    desc: (sid) => {
      const c = CROPS[ITEMS[sid].crop];
      return `${cropName(ITEMS[sid].crop)}：浇水 ${c.days} 天熟${c.again ? `，收后每 ${c.again} 天再结` : ''}。`;
    },
  });
  if (!id) return false;
  const crop = ITEMS[id].crop;
  let fast = 0;
  const makeSeed = () => {
    const p = { c: crop, g: 0 };
    if (h.gift && h.gift.s === id && h.gift.n > 0) {
      h.gift.n--;
      p.q = FAST;
      fast++;
    }
    return p;
  };
  if (pot) {
    session.takeItem(id);
    h.pot = makeSeed();
  } else {
    const empty = h.farm.p.map((p, i) => (!p && i < h.farm.n ? i : -1)).filter((i) => i >= 0 && i !== plotIdx);
    let mode = 0;
    if (empty.length && session.countItem(id) > 1) {
      mode = await choiceMenu(['只种这一格', '空地全种上', '算了'], {
        prompt: `手上有 ${session.countItem(id)} 份${ITEMS[id].name}，怎么撒？`,
        cancel: 2,
      });
      if (mode === 2 || mode < 0) return false;
    }
    session.takeItem(id);
    h.farm.p[plotIdx] = makeSeed();
    if (mode === 1) {
      for (const i of empty) {
        if (!session.takeItem(id)) break;
        h.farm.p[i] = makeSeed();
      }
    }
  }
  audio.playSfx('item');
  await sayDialog(`把${cropName(crop)}籽儿埋进土里，拍平了浮土。${fast ? '这是棉婶催过芽的速生籽，浇水后走几步就冒头！' : ''}`);
  if (!session.g.flags.tip_farm) {
    session.g.flags.tip_farm = true;
    await sayDialog('菜不收不会烂，忘浇水也不会死，只是那天不长个儿。');
  }
  return true;
}

export async function useToolOnPlot(i, slot, onHarvestFx) {
  session.rollDay();
  const h = session.homeState();
  const f = h.farm;
  if (i < 0 || i >= f.n) {
    await sayDialog('修齐「黑土灌溉渠扩垦包」就能把 12 格菜地全翻松！');
    return false;
  }
  const p = f.p[i];
  const [px, py] = PLOTS[i] || [0, 0];

  if (ripe(p)) {
    const cropId = p.c;
    f.p[i] = harvestOne(p);
    audio.playSfx('item');
    if (onHarvestFx) onHarvestFx(cropId, px, py);
    showToast(`收下 ${cropName(cropId)}！`);
    return true;
  }

  if (slot && slot.id === 'hoe') {
    if (!p) {
      f.p[i] = { tilled: true };
      audio.playSfx('tick');
      showToast('锄头翻出松软耕土');
      return true;
    }
    showToast('这一格已经翻过土啦');
    return false;
  }

  if (slot && slot.kind === 'item' && ITEMS[slot.id] && ITEMS[slot.id].k === 'seed') {
    const sid = slot.id;
    const crop = ITEMS[sid].crop;
    const sIdx = season.of(clock.day());
    if (sIdx === 3) {
      showToast('大冬天露天地冻住啦，去屋檐花盆种吧');
      return false;
    }
    if (!CROPS[crop].in.includes(sIdx)) {
      showToast(`${cropName(crop)}不在当前季节生根，换个季节再来`);
      return false;
    }
    if (!p) {
      showToast('先切 1 号铁锄头把这格草地翻成耕土');
      return false;
    }
    if (planted(p)) {
      showToast('这格里已经长着庄稼了');
      return false;
    }
    if (!session.takeItem(sid, 1)) {
      showToast('手头没有多余的菜籽了');
      return false;
    }
    f.p[i] = { c: crop, g: 0 };
    audio.playSfx('item');
    showToast(`播下 ${cropName(crop)}籽`);
    return true;
  }

  if (slot && slot.id === 'can') {
    if (!p) {
      showToast('先拿锄头翻土播种再浇水');
      return false;
    }
    const g = session.g;
    if ((g.water | 0) <= 0) {
      showToast('水壶干了！点水塘边再舀满清水');
      return false;
    }
    const today = clock.day();
    if (plotWatered(h, p, today)) {
      showToast('这格土今天已经浇透水了');
      return false;
    }
    g.water = Math.max(0, (g.water | 0) - 1);
    p.w = today;
    h.farm.w = today;
    audio.playSfx('heal');
    showToast(`浇透水光（水壶 ${g.water}/20）`);
    return true;
  }

  await interactPlot(i);
  return true;
}

export async function interactPlot(i) {
  session.rollDay();
  const h = session.homeState();
  const f = h.farm;
  if (i >= f.n) {
    await sayDialog(i < 9 ? '这片硬红土得跟棉婶多熟络、或者修通水渠才能翻开。' : '修齐「黑土灌溉渠扩垦包」就能把 12 格菜地全翻松！');
    return;
  }
  const p = f.p[i];
  if (ripe(p)) {
    let n = 0;
    const names = [];
    const crops = [];
    f.p.forEach((q, k) => {
      if (k < f.n && ripe(q)) {
        if (!names.includes(cropName(q.c))) { names.push(cropName(q.c)); crops.push(q.c); }
        f.p[k] = harvestOne(q);
        n++;
      }
    });
    audio.playSfx('item');
    await sayDialog(`一口气收了 ${n} 份：${names.join('、')}！`);
    if (!session.g.flags.tip_crop) {
      session.g.flags.tip_crop = true;
      await sayDialog('自家种出来的鲜菜，既能扔进寄卖箱、卖给酒馆货棚加价收，拿去送熟人更好感翻倍！');
    }
    return;
  }
  if (!p || !planted(p)) {
    const k = await choiceMenu(['撒种子', '浇一遍水', '看看罢了'], { prompt: p && p.tilled ? '这一格耕土翻好了，随时可以下种。' : '这一格红土还没翻整。', cancel: 2 });
    if (k === 0) await plantSeed(i, false);
    else if (k === 1) await waterPlots();
    return;
  }
  const left = CROPS[p.c].days - p.g;
  const w = plotWatered(h, p, clock.day());
  const k = await choiceMenu(['浇水', '铲掉重种', '再等等'], {
    prompt: quick(p) ? `${cropName(p.c)}正在发芽（${w ? '今天润过水' : '还没浇水'}）` : `${cropName(p.c)}还差 ${left} 天熟（${w ? '已浇' : '待浇'}）`,
    cancel: 2,
  });
  if (k === 0) await waterPlots();
  else if (k === 1 && (await askConfirm(`要把这株${cropName(p.c)}铲掉吗？`, { index: 1 }))) f.p[i] = null;
}

export async function interactPot() {
  session.rollDay();
  const h = session.homeState();
  const p = h.pot;
  if (ripe(p)) {
    h.pot = harvestOne(p);
    audio.playSfx('item');
    await sayDialog(`从屋檐花盆里摘下了熟透的${cropName(p.c)}！`);
    return;
  }
  if (!p) {
    await plantSeed(0, true);
    return;
  }
  const left = CROPS[p.c].days - p.g;
  const k = await choiceMenu(['照看一眼', '拔掉换种'], {
    prompt: quick(p) ? `花盆里的${cropName(p.c)}正在窜芽。` : `花盆里的${cropName(p.c)}还差 ${left} 天熟。`,
    cancel: 0,
  });
  if (k === 1 && (await askConfirm('确定拔掉花盆里的这株苗吗？', { index: 1 }))) h.pot = null;
}

export async function inspectFarmSign() {
  const s = season.of(clock.day());
  const can = Object.keys(CROPS).filter((c) => CROPS[c].in.includes(s)).map(cropName);
  await sayDialog(`木牌刻着字：牧场菜地，${season.NAMES[s]}季能栽「${s === 3 ? '大冬天冻土种不了，转用室内花盆' : can.join('、')}」。`);
}

export function drawCropSprite(ctx, x, y, p) {
  const c = CROPS[p.c];
  const st = ripe(p) ? 3 : Math.min(2, Math.floor((p.g / c.days) * 3));
  const props = getImage('props_sheet');
  if (props && c.propRow != null) {
    ctx.drawImage(getCell('props_sheet', st, 3 + c.propRow, 16, 16), x, y);
    return;
  }
  const G1 = '#3f8a4a';
  const G2 = '#58b868';
  const px = (col, a, b, w, hh) => { ctx.fillStyle = col; ctx.fillRect(x + a, y + b, w, hh); };
  if (st === 0) { px(G2, 7, 9, 2, 3); px(G1, 6, 8, 1, 2); px(G1, 9, 8, 1, 2); return; }
  const hgt = st === 1 ? 5 : 8;
  if (c.shape === 'leaf') {
    for (const a of [4, 7, 10]) { px(a === 7 ? G2 : G1, a, 12 - hgt, 2, hgt); px(c.color, a, 12 - hgt, 2, st === 3 ? 3 : 1); }
  } else if (c.shape === 'root') {
    px(G1, 5, 11 - hgt, 2, hgt - 1); px(G2, 8, 10 - hgt, 2, hgt); px(G1, 10, 12 - hgt, 2, hgt - 2);
    if (st === 3) { px(c.color, 5, 10, 6, 3); px('#d8d8d0', 5, 12, 6, 1); }
  } else if (c.shape === 'ground') {
    px(G1, 3, 9, 10, 2); px(G2, 4, 8, 3, 1); px(G2, 9, 8, 3, 1);
    if (st === 3) { px(c.color, 5, 6, 6, 6); px('rgba(255,255,255,0.45)', 6, 7, 2, 2); px(G1, 7, 5, 2, 1); }
  } else if (c.shape === 'flower') {
    px(G1, 7, 13 - hgt - 2, 2, hgt + 1); px(G2, 5, 9, 2, 2); px(G2, 9, 8, 2, 2);
    if (st === 3) { px(c.color, 5, 1, 6, 6); px('#7a4a1a', 7, 3, 2, 2); }
  } else {
    px(G1, 4, 12 - hgt, 8, hgt); px(G2, 5, 12 - hgt, 3, 2); px(G2, 9, 13 - hgt, 2, 2);
    if (st === 3) for (const [a, b] of [[5, 7], [9, 6], [7, 9], [10, 9]]) px(c.color, a, b, 2, 2);
  }
}

export function drawRipeArrow(ctx, sx, sy) {
  const bob = [0, 1, 2, 1][(getFrame() >> 3) % 4];
  const y = sy - 3 + bob;
  ctx.fillStyle = '#7a4a10';
  ctx.fillRect(sx + 5, y - 1, 6, 4); ctx.fillRect(sx + 4, y + 2, 8, 2);
  ctx.fillRect(sx + 5, y + 4, 6, 1); ctx.fillRect(sx + 6, y + 5, 4, 1); ctx.fillRect(sx + 7, y + 6, 2, 1);
  ctx.fillStyle = '#ffd040';
  ctx.fillRect(sx + 6, y, 4, 3); ctx.fillRect(sx + 5, y + 3, 6, 1);
  ctx.fillRect(sx + 6, y + 4, 4, 1); ctx.fillRect(sx + 7, y + 5, 2, 1);
}

function findPlotIndex(x, y) {
  for (let i = 0; i < PLOTS.length; i++) {
    if (PLOTS[i][0] === x && PLOTS[i][1] === y) return i;
  }
  return -1;
}

export function drawPlotTile(ctx, sx, sy, i) {
  const g = session.g;
  if (!g || !g.home) return;
  const h = session.homeState(g);
  const f = h.farm;
  if (i >= f.n) return;
  const p = f.p[i];
  if (!p) return;

  const coord = PLOTS[i];
  const day = season.now().day;
  const wet = plotWatered(h, p, day);
  const hasAuto = !!getImage('autotile_sheet');
  if (hasAuto && coord) {
    const isTilled = (nx, ny) => {
      const idx = findPlotIndex(nx, ny);
      return idx >= 0 && idx < f.n && !!f.p[idx];
    };
    const isWet = (nx, ny) => {
      const idx = findPlotIndex(nx, ny);
      return idx >= 0 && idx < f.n && !!f.p[idx] && plotWatered(h, f.p[idx], day);
    };
    drawBlobTile(ctx, 'autotile_sheet', 80, sx, sy, isTilled, coord[0], coord[1]);
    if (wet) drawBlobTile(ctx, 'autotile_sheet', 96, sx, sy, isWet, coord[0], coord[1]);
  } else {
    const props = getImage('props_sheet');
    if (props) {
      ctx.drawImage(getCell('props_sheet', wet ? 7 : 6, 2, 16, 16), sx, sy);
    } else {
      ctx.drawImage(getCell('tiles', wet ? 1 : 0, 2, 16, 16), sx, sy);
    }
  }
  if (planted(p)) {
    drawCropSprite(ctx, sx, sy, p);
    if (ripe(p)) drawRipeArrow(ctx, sx, sy);
  }
}

export function shipValue() {
  const s = session.homeState().ship;
  let v = 0;
  let n = 0;
  for (const id in s) {
    v += s[id] * (ITEMS[id] ? ITEMS[id].sell | 0 : 0);
    n += s[id];
  }
  return { v, n };
}

export async function openShipBox() {
  const h = session.homeState();
  for (;;) {
    const r = shipValue();
    const k = await choiceMenu(['放东西进去', '拿出来', '关上木盖'], {
      prompt: r.n ? `寄卖木箱装着 ${r.n} 样东西，明早结 ${r.v} 银元。` : '寄卖木箱空着，自己种的、钓来的、捡到的都能丢进去。',
      cancel: 2,
    });
    if (k === 0) {
      const ids = session.bagIds((it) => it.sell > 0);
      if (!ids.length) { await sayDialog('包里眼下没有可寄卖的收成或河鲜。'); continue; }
      const id = await pickItemList('往木箱里放哪样？', ids, { right: (x) => `×${session.countItem(x)}  ${ITEMS[x].sell}` });
      if (!id) continue;
      const n = session.countItem(id);
      const j = n > 1 ? await choiceMenu(['放 1 份', `全放（${n} 份）`, '算了'], { prompt: `${ITEMS[id].name} 每份结 ${ITEMS[id].sell} 银元`, cancel: 2 }) : 0;
      if (j === 2 || j < 0) continue;
      const cnt = j === 1 ? n : 1;
      session.takeItem(id, cnt);
      h.ship[id] = (h.ship[id] | 0) + cnt;
      audio.playSfx('item');
    } else if (k === 1) {
      const ids = Object.keys(h.ship);
      if (!ids.length) { await sayDialog('箱子里啥也没有。'); continue; }
      for (const id of ids) session.addItem(id, h.ship[id]);
      h.ship = {};
      await sayDialog('把寄卖木箱里的东西全都搬回行囊里了。');
    } else return;
  }
}

export function buyPrice(shop, id) {
  let k = (BUY[shop] || {})[id];
  if (!k) return 0;
  if (typeof k === 'object') k = season.hash(clock.day()) % 2 === 0 ? k.even : k.odd;
  return Math.round(((ITEMS[id] ? ITEMS[id].sell : 0) * k) / 5) * 5;
}

async function sellToShop(shop) {
  for (;;) {
    const ids = session.bagIds((_, id) => buyPrice(shop, id) > 0);
    if (!ids.length) {
      await sayDialog(`店里眼下只高价收：${Object.keys(BUY[shop]).map((id) => ITEMS[id].name).join('、')}。`);
      return;
    }
    const id = await pickItemList('卖哪样给铺子？', ids, { right: (x) => `×${session.countItem(x)}  ${buyPrice(shop, x)}` });
    if (!id) return;
    const n = session.countItem(id);
    const v = buyPrice(shop, id) * n;
    session.takeItem(id, n);
    session.g.money += v;
    audio.playSfx('item');
    await sayDialog(`把 ${n} 份${ITEMS[id].name}交给了柜台，换回 ${v} 银元！`);
  }
}

async function takeawayShop(shop) {
  const ids = Object.keys(ITEMS).filter((id) => ITEMS[id].shop === shop);
  for (;;) {
    const id = await pickItemList(`随身带点什么？（银元 ${session.g.money}）`, ids, { right: (x) => String(ITEMS[x].price) });
    if (!id) return;
    const it = ITEMS[id];
    if (session.g.money < it.price) { audio.playSfx('buzz'); await sayDialog('兜里的银元还差一点。'); continue; }
    session.g.money -= it.price;
    session.addItem(id);
    audio.playSfx('item');
    await sayDialog(`买好了${it.name}，塞进行囊！`);
  }
}

export async function openCounter(shop, label, eatFn) {
  if (!session.dailyActive()) { await eatFn(); return; }
  const opts = [label];
  const acts = [eatFn];
  if (Object.keys(ITEMS).some((id) => ITEMS[id].shop === shop)) {
    opts.push('买点带走');
    acts.push(() => takeawayShop(shop));
  }
  if (BUY[shop] && session.bagIds((_, id) => buyPrice(shop, id) > 0).length) {
    opts.push('卖自家好货');
    acts.push(() => sellToShop(shop));
  }
  if (opts.length === 1) { await eatFn(); return; }
  opts.push('逛逛就走');
  const k = await choiceMenu(opts, { cancel: opts.length - 1 });
  if (k >= 0 && k < acts.length) await acts[k]();
}

export async function extraIngredient(shop) {
  for (const [need, plus, line] of ADD[shop] || []) {
    const ids = need.map((n) => (n === 'fish' ? session.bagIds((it) => it.k === 'fish')[0] : session.countItem(n) ? n : null));
    if (ids.some((x) => !x)) continue;
    const names = ids.map((id) => ITEMS[id].name).join('和');
    if (!(await askConfirm(`要把自家的${names}递给掌柜加进锅里吗？`))) continue;
    for (const id of ids) session.takeItem(id);
    await sayDialog(line);
    return plus;
  }
  return 0;
}

export async function openGeneralStore(openBattleShopFn) {
  if (!session.dailyActive()) { await openBattleShopFn(); return; }
  const h = session.homeState();
  for (;;) {
    const opts = ['套索与干粮', '挑菜籽', '带吃食'];
    const acts = [openBattleShopFn, buySeeds, () => takeawayShop('mart')];
    if (!h.gear.sprinkler) { opts.push('接引水渠'); acts.push(buySprinkler); }
    if (session.bagIds((_, id) => buyPrice('mart', id) > 0).length) {
      opts.push('卖货给铺子');
      acts.push(() => sellToShop('mart'));
    }
    opts.push('走啦');
    const k = await choiceMenu(opts, { prompt: `九筒晃着骰子：「要买哪样？（银元 ${session.g.money}）」`, cancel: opts.length - 1 });
    if (k < 0 || k >= acts.length) return;
    await acts[k]();
  }

  async function buySeeds() {
    const s = season.of(clock.day());
    const ids = Object.keys(ITEMS).filter((id) => ITEMS[id].k === 'seed');
    const tag = (id) => {
      const c = CROPS[ITEMS[id].crop];
      return c.in.includes(s) ? '' : c.pot ? ' [花盆]' : ' [非本季]';
    };
    for (;;) {
      const id = await pickItemList(`挑菜籽（银元 ${session.g.money}）`, ids, {
        name: (x) => ITEMS[x].name + tag(x),
        right: (x) => String(ITEMS[x].price),
        desc: (x) => {
          const c = CROPS[ITEMS[x].crop];
          return `浇水 ${c.days} 天收；适合 ${c.in.map((k) => season.NAMES[k]).join('')}季${c.pot ? '（冬天可种花盆）' : ''}。`;
        },
      });
      if (!id) return;
      const it = ITEMS[id];
      const j = await choiceMenu(['买 1 份', '买 3 份', '买 6 份', '算了'], {
        prompt: `${it.name} 每份 ${it.price} 银元`,
        cancel: 3,
      });
      if (j < 0 || j === 3) continue;
      const cnt = [1, 3, 6][j];
      if (session.g.money < cnt * it.price) { audio.playSfx('buzz'); await sayDialog('银元不够买这么多份菜籽。'); continue; }
      session.g.money -= cnt * it.price;
      session.addItem(id, cnt);
      audio.playSfx('item');
      await sayDialog(`包好了 ${cnt} 份${it.name}！`);
    }
  }

  async function buySprinkler() {
    const it = GEAR.sprinkler;
    if (!(await askConfirm(`花 ${it.price} 银元装一套${it.name}？（${it.desc}）`, { index: 1 }))) return;
    if (session.g.money < it.price) { audio.playSfx('buzz'); await sayDialog('还差些银元，再多卖几筐菜来凑吧。'); return; }
    session.g.money -= it.price;
    await session.giveGear('sprinkler');
  }
}

export const farm = {
  PLOTS,
  growFarm,
  stepFarm,
  farmStatus,
  pickItemList,
  setFarmPlots,
  useToolOnPlot,
  interactPlot,
  interactPot,
  inspectFarmSign,
  drawPlotTile,
  drawCropSprite,
  drawRipeArrow,
  shipValue,
  openShipBox,
  buyPrice,
  openCounter,
  extraIngredient,
  openGeneralStore,
};
