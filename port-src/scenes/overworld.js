import * as core from '../engine/core.js';
const { TS, fadeOut, fadeIn, getFadeAlpha, resetFade, input, pointer, scenes, getFrame, wait } = core;
import { COL, drawWoodPanel, drawPaperPanel, sayDialog, choiceMenu } from '../engine/ui.js';
import { PAL, clear, createCanvas } from '../engine/gfx.js';
import { drawText, drawTextCenter, drawTextRight, measureText } from '../engine/font.js';
import { audio } from '../engine/audio.js';
import { getImage, getCell, getDinoSprite, getDuckSprite, getHudIcon, drawBlobTile } from '../engine/sprites.js';
import { storage } from '../engine/storage.js';
import { NUM, UI_TEXT } from '../data/config.js';
import { ALL_SPECIES } from '../data/dinos/index.js';
import { ITEMS, FINDS, CROPS } from '../data/items.js';
import { TOWNSFOLK, TRAINERS } from '../data/townsfolk/index.js';
import { MAPS, isSolidTile, isEncTile } from '../data/maps/index.js';
import { STORY } from '../data/story/index.js';
import { getGame, homeState, session, showToast, setToast, setPickupListener } from '../systems/session.js';
import { clock, season } from '../systems/clock.js';
import { farm, PLOTS } from '../systems/farm.js';
import { forage } from '../systems/forage.js';
import { life } from '../systems/life.js';
import { social } from '../systems/social.js';
import { story } from '../systems/story.js';
import { ceremony } from './ceremony.js';
import { menu } from './menu.js';

let battleRunner = null;
export function bindBattle(fn) {
  battleRunner = fn;
}

const DIRS = {
  down: [0, 1, 0, 4],
  left: [-1, 0, 1, 8],
  right: [1, 0, 2, 12],
  up: [0, -1, 3, 16],
};

const BG_PAL = {
  lawn: { wall: '#9a5e3a', wallTop: '#c48352', floor: '#a89268', floorAlt: '#9e885e', border: '#6c4932' },
  office: { wall: '#4d3627', wallTop: '#6b4d37', floor: '#5e4736', floorAlt: '#523c2d', border: '#2e1f15' },
  gym1: { wall: '#312b42', wallTop: '#4c4466', floor: '#46415c', floorAlt: '#3e3952', border: '#201c2e' },
  gym2: { wall: '#8f472d', wallTop: '#b8633e', floor: '#c9935b', floorAlt: '#bf8850', border: '#5c2c1b' },
  beach: { wall: '#8c7456', wallTop: '#b59a74', floor: '#e2cc9c', floorAlt: '#d8c08e', border: '#594732' },
  stage: { wall: '#2e3e4a', wallTop: '#475f70', floor: '#3e5261', floorAlt: '#364957', border: '#1c2830' },
  factory: { wall: '#52251d', wallTop: '#7a3829', floor: '#402621', floorAlt: '#4f2c24', border: '#240f0b' },
  lab: { wall: '#5c6670', wallTop: '#7e8b96', floor: '#b8c0c8', floorAlt: '#aeb7bf', border: '#3c444d' },
  expo: { wall: '#262038', wallTop: '#433863', floor: '#352e4a', floorAlt: '#2d2740', border: '#171224' },
};

const SHEET_IDX = {
  '~': 0, '"': 2, ':': 3, '=': 4, '_': 5, '|': 6, '.': 7,
  'W': 8, 'A': 8, 'Z': 8, 'L': 8, 'R': 8, 'B': 8, 'G': 8, 'C': 8, 'I': 8, 'Q': 8,
  'w': 9, 'p': 9, 'i': 9, 'H': 10, 'q': 10,
  '<': 12, '>': 12, '[': 12, ']': 12, 'E': 13, 'Y': 15, 'F': 15, '%': 16,
  'K': 24, 'b': 24, 'S': 25, 'v': 25, 'y': 25, 'P': 26, 'X': 26,
  'm': 27, 'u': 27, '1': 2, 'N': 28, 'U': 29, 'J': 30, 'j': 30,
  't': 31, 'T': 31, 'h': 31,
};

const BLDG_KEY_MAP = {
  station: 'b_station',
  post_front: 'b_post_front',
  store_front: 'b_store_front',
  tavern: 'b_tavern',
  sheriff: 'b_sheriff',
  stable: 'b_stable',
  ranch_house: 'b_ranch_house',
  barn: 'b_barn',
  deng_hut: 'b_deng_hut',
  locomotive: 'b_locomotive',
};

function isInteriorMap(mp) {
  if (!mp) return false;
  if (mp.borderBiome === 'interior') return true;
  return ['b1', 'gym1', 'hk_hall', 'sz_lab'].includes(mp.id);
}

function isMineMap(mp) {
  return !!(mp && (mp.biome === 'mine' || mp.id === 'mine1' || mp.id === 'sz_mold'));
}

const FURNISHING_INT = {
  bar: [96, 48, 48, 32],
  bottle_shelf: [144, 48, 48, 32],
  card_table: [0, 96, 32, 32],
  fireplace: [32, 96, 32, 40],
  specimen: [64, 96, 32, 32],
  bookshelf: [96, 96, 32, 32],
  shelf: [128, 96, 32, 32],
  desk: [160, 96, 32, 28],
  plant: [0, 136, 16, 24],
  stool: [16, 136, 16, 24],
  barrels: [32, 136, 24, 24],
  lab_bench: [64, 136, 32, 24],
  screen: [96, 136, 32, 24],
};

const WALL_DECOR_INT = {
  window: [96, 0, 32, 32],
  painting: [160, 0, 16, 16],
  wanted: [176, 0, 16, 16],
  fossil_wall: [160, 16, 32, 16],
};

function drawRadialGlow(ctx, cx, cy, rad, coreRgba, midRgba) {
  if (rad <= 0) return;
  const grad = ctx.createRadialGradient(cx, cy, 2, cx, cy, rad);
  grad.addColorStop(0, coreRgba);
  grad.addColorStop(0.45, midRgba);
  grad.addColorStop(1, 'rgba(255, 180, 80, 0)');
  ctx.fillStyle = grad;
  ctx.beginPath();
  ctx.arc(cx, cy, rad, 0, Math.PI * 2);
  ctx.fill();
}

const ROUTE1_TREES = [[1, 16], [17, 23], [22, 23], [39, 14], [39, 17]];
const ROUTE1_LAMPS = [[8, 8], [17, 8], [21, 8], [32, 8], [18, 15], [31, 15]];

const tileCache = new Map();

const BORDER_SLICE = {
  forest: [0, 6],
  canyon: [2, 6],
  ocean: [4, 6],
  rift: [2, 6],
  interior: [6, 6],
};

function inferBorderBiome(mp) {
  if (mp && mp.borderBiome) return mp.borderBiome;
  if (!mp) return 'forest';
  const id = mp.id || '';
  if (['tower', 'b1', 'gym1', 'gym2', 'hk_hall', 'hk_gym', 'sz_mold', 'sz_lab', 'sz_hall'].includes(id)) return 'interior';
  if (id === 'mine1') return 'rift';
  if (mp.bg === 'beach' || id.startsWith('hk_')) return 'ocean';
  if (mp.bg === 'factory' || mp.bg === 'gym2' || id.startsWith('sz_') || id === 'wild1' || id === 'route2') return 'canyon';
  return 'forest';
}

function drawBorderTile(ctx, borderBiome, sx, sy, wx, wy, f) {
  const bImg = getImage('biome_sheet');
  const [bCol, bRow] = BORDER_SLICE[borderBiome] || BORDER_SLICE.forest;
  if (bImg && bImg.width >= 128 && bImg.height >= 128) {
    const cx = bCol + (wx & 1);
    const cy = bRow + (wy & 1);
    ctx.drawImage(bImg, cx * 16, cy * 16, 16, 16, sx, sy, 16, 16);
    if (borderBiome === 'ocean' && (((wx * 3 + wy * 5 + (f >> 4)) & 7) === 0)) {
      ctx.fillStyle = 'rgba(255, 255, 255, 0.25)';
      ctx.fillRect(sx + 3, sy + 7, 6, 1);
    }
    return;
  }
  if (borderBiome === 'interior') {
    ctx.fillStyle = ((wx + wy) & 1) ? '#261810' : '#22150e';
    ctx.fillRect(sx, sy, 16, 16);
    ctx.fillStyle = '#332116';
    ctx.fillRect(sx, sy, 16, 1);
    return;
  }
  if (borderBiome === 'ocean') {
    ctx.fillStyle = ((wx + wy + (f >> 5)) & 1) ? '#2f6a96' : '#285e88';
    ctx.fillRect(sx, sy, 16, 16);
    if (((wx * 3 + wy * 7 + (f >> 4)) & 5) === 0) {
      ctx.fillStyle = 'rgba(220, 244, 255, 0.36)';
      ctx.fillRect(sx + 3, sy + 6, 7, 1);
    }
    return;
  }
  if (borderBiome === 'canyon' || borderBiome === 'rift') {
    const key = borderBiome === 'rift' ? 'ground_sand' : 'ground_sand';
    if (!drawGroundSlice(ctx, key, sx, sy, wx, wy)) {
      ctx.fillStyle = borderBiome === 'rift' ? '#4d2b24' : '#9c5a3c';
      ctx.fillRect(sx, sy, 16, 16);
    }
    ctx.fillStyle = borderBiome === 'rift' ? 'rgba(30, 14, 18, 0.42)' : 'rgba(130, 52, 28, 0.25)';
    ctx.fillRect(sx, sy, 16, 16);
    return;
  }
  if (!drawGroundSlice(ctx, 'ground_grass', sx, sy, wx, wy)) {
    ctx.fillStyle = '#527c3d';
    ctx.fillRect(sx, sy, 16, 16);
  }
  ctx.fillStyle = 'rgba(20, 42, 18, 0.22)';
  ctx.fillRect(sx, sy, 16, 16);
}

function drawGroundSlice(ctx, key, sx, sy, x, y) {
  const img = getImage(key);
  if (img && img.width >= 64 && img.height >= 64) {
    ctx.drawImage(img, (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 16, 16);
    return true;
  }
  return false;
}

function getTileSprite(bg, ch, sIdx, frameTick, biome = '') {
  const animSlot = ch === '~' ? ((frameTick >> 4) % 2) : 0;
  const ck = `${bg}:${biome}:${sIdx}:${ch}:${animSlot}`;
  if (tileCache.has(ck)) return tileCache.get(ck);

  const c = createCanvas(TS, TS);
  const g = c.getContext('2d');
  const pal = BG_PAL[bg] || BG_PAL.lawn;
  const bImg = getImage('biome_sheet');
  const hasB = !!(bImg && bImg.width >= 128 && bImg.height >= 128);

  if (ch === '~') {
    if (hasB && biome === 'hotspring') {
      g.drawImage(bImg, (2 + animSlot) * 16, 0, 16, 16, 0, 0, 16, 16);
    } else if (hasB && (biome === 'ocean' || bg === 'beach')) {
      g.drawImage(bImg, (4 + animSlot) * 16, 16, 16, 16, 0, 0, 16, 16);
    } else {
      const idx = animSlot ? 1 : 0;
      g.drawImage(getCell('tiles', idx % 8, Math.floor(idx / 8), 16, 16), 0, 0);
      if (biome === 'hotspring') {
        g.fillStyle = 'rgba(180, 236, 248, 0.45)';
        g.fillRect(0, 0, 16, 16);
      } else if (bg === 'factory' && biome !== 'mine') {
        g.fillStyle = 'rgba(220, 75, 30, 0.55)';
        g.fillRect(0, 0, 16, 16);
      }
    }
    tileCache.set(ck, c);
    return c;
  }

  const isInterior = ['office', 'gym1', 'lab', 'stage', 'expo'].includes(bg);
  if (hasB && isInterior) {
    if (ch === 'W' || ch === 'A' || ch === 'Z' || ch === 'L' || ch === 'R' || ch === 'G' || ch === 'C' || ch === 'I' || ch === 'Q' || ch === 'B') {
      g.drawImage(bImg, (sIdx & 1) * 16, 48, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === ',' || ch === ' ' || ch === '.' || ch === 'g' || ch === 'o' || ch === '0') {
      g.drawImage(bImg, (2 + (ch === 'o' ? 1 : 0)) * 16, 48, 16, 16, 0, 0, 16, 16);
      if (ch === 'g') {
        g.drawImage(bImg, 4 * 16, 48, 16, 16, 0, 0, 16, 16);
      }
      tileCache.set(ck, c);
      return c;
    }
    if (ch === 'K' || ch === 'b') {
      g.drawImage(bImg, 6 * 16, 48, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === 'Y' || ch === 'F') {
      g.drawImage(bImg, 7 * 16, 48, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
  }

  if (hasB && biome === 'mine') {
    if (ch === 'W' || ch === 'B' || ch === 'Y' || ch === 'F') {
      g.drawImage(bImg, 2 * 16, 32, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === ',' || ch === ' ' || ch === '.') {
      g.drawImage(bImg, (ch === '.' ? 1 : 0) * 16, 32, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === '=' || ch === '_') {
      g.drawImage(bImg, (ch === '=' ? 7 : 6) * 16, 32, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
  }

  if (hasB && (biome === 'hotspring' || biome === 'forest')) {
    if (ch === ',' || ch === ' ' || ch === 'Y') {
      g.drawImage(bImg, (sIdx & 1) * 16, 0, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (biome === 'hotspring' && ch === '.') {
      g.drawImage(bImg, 64, 0, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === '=') {
      g.drawImage(bImg, 80, 0, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === 'E' || ch === 'H') {
      g.drawImage(bImg, 112, 0, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
  }

  if (hasB && (biome === 'canyon' || biome === 'rift')) {
    if (ch === ',' || ch === ' ' || ch === '.') {
      g.drawImage(bImg, (ch === '.' ? 1 : 0) * 16, 16, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === 'W' || ch === 'Y' || ch === 'B') {
      g.drawImage(bImg, (ch === 'W' ? 3 : 2) * 16, 16, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
  }

  if (hasB && (biome === 'harbor' || biome === 'beach' || biome === 'lake')) {
    if (ch === ',' || ch === ' ') {
      g.drawImage(bImg, biome === 'lake' ? 0 : 96, biome === 'lake' ? 0 : 16, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
    if (ch === '=' || (biome !== 'lake' && ch === ':')) {
      g.drawImage(bImg, 112, 16, 16, 16, 0, 0, 16, 16);
      tileCache.set(ck, c);
      return c;
    }
  }

  if (bg === 'lawn' || bg === 'gym2') {
    g.fillStyle = ch === ':' ? '#cfa876' : sIdx === 2 ? '#c49654' : sIdx === 3 ? '#c8ccd2' : '#7ba656';
    g.fillRect(0, 0, 16, 16);
  } else {
    g.fillStyle = ((sIdx + ch.charCodeAt(0)) & 1) ? pal.floor : pal.floorAlt;
    g.fillRect(0, 0, 16, 16);
  }

  if (ch === ',' || ch === ' ' || ch === '.' || ch === 'g' || ch === 'o' || ch === '0') {
    if (ch === 'o' || ch === 'g') {
      g.fillStyle = pal.floor;
      g.fillRect(0, 0, 16, 16);
      g.fillStyle = ch === 'o' ? 'rgba(0,0,0,0.08)' : 'rgba(255,255,255,0.06)';
      if (ch === 'o') { g.fillRect(0, 15, 16, 1); g.fillRect(15, 0, 1, 16); }
      else g.fillRect(1, 1, 14, 14);
    }
    tileCache.set(ck, c);
    return c;
  }

  if (ch === 'W' || ch === 'A' || ch === 'Z' || ch === 'L' || ch === 'R' || ch === 'G' || ch === 'C' || ch === 'I' || ch === 'Q' || ch === 'B') {
    g.fillStyle = pal.wall;
    g.fillRect(0, 0, 16, 16);
    g.fillStyle = pal.wallTop;
    g.fillRect(0, 0, 16, 5);
    g.fillStyle = pal.border;
    g.fillRect(0, 14, 16, 2);
    tileCache.set(ck, c);
    return c;
  }

  const si = SHEET_IDX[ch];
  if (si != null) {
    const cell = getCell('tiles', si % 8, Math.floor(si / 8), 16, 16);
    g.drawImage(cell, 0, 0);
  }
  tileCache.set(ck, c);
  return c;
}

export function createOverworldScene() {
  let g = null;
  let busy = false;
  let moving = null;
  let stepTicks = 0;
  let toastText = '';
  let toastTimer = 0;
  let partnerTrail = [];
  let playerPath = [];
  let pendingTarget = null;
  let harvestBounces = [];
  let pickups = [];
  let lastCamX = 0;
  let lastCamY = 0;
  let bannerText = '';
  let bannerTimer = 0;
  let shakeTimer = 0;
  let playerBubble = null;
  let springTick = 0;
  let springNotified = false;
  let steamPuffs = [];
  let ambientParticles = [];
  const grassSway = new Map();

  setToast((msg) => {
    toastText = String(msg || '');
    toastTimer = 150;
  });

  setPickupListener((itemId, qty) => {
    const it = ITEMS[itemId];
    pickups.push({
      id: itemId,
      name: it ? it.name : itemId,
      iconIdx: it && it.iconIdx != null ? it.iconIdx : 8,
      qty,
      timer: 145,
    });
    if (pickups.length > 4) pickups.shift();
  });

  function spawnHarvestBounce(cropId, tx, ty) {
    const it = ITEMS[cropId];
    harvestBounces.push({
      sx: tx * TS + 8,
      sy: ty * TS + 4,
      t: 0,
      dur: 24,
      iconIdx: it && it.iconIdx != null ? it.iconIdx : 8,
    });
  }

  function currentMap() {
    return MAPS[g.map] || MAPS.route1;
  }

  function tileAt(mp, x, y) {
    const row = mp.rows && mp.rows[y];
    if (!row || x < 0 || x >= row.length) return 'Y';
    return row[x];
  }

  function staticMapNpcs(mp) {
    const list = [];
    for (const n of mp.npcs || []) {
      if (n.if && !story.checkCond(n.if, g)) continue;
      list.push(n);
    }
    return list;
  }

  function refreshActors(mp) {
    return life.syncActors(mp, g, staticMapNpcs(mp));
  }

  function isBlocked(mp, x, y) {
    const ch = tileAt(mp, x, y);
    if (ch === '%' || ch === 'u') return false;
    if (ch === 'X' || ch === 'Z') return true;
    if (isSolidTile(ch)) return true;
    if (life.actorAt(x, y)) return true;
    return false;
  }

  function isSolidForNpc(mp, x, y) {
    const ch = tileAt(mp, x, y);
    if (ch === '%' || ch === 'X' || ch === 'Z') return true;
    if (ch === 'u') return false;
    return isSolidTile(ch);
  }

  function plotAt(mp, x, y) {
    if (mp.id !== 'route1') return -1;
    const h = homeState(g);
    for (let i = 0; i < (h.farm.n || 6) && i < PLOTS.length; i++) {
      if (PLOTS[i][0] === x && PLOTS[i][1] === y) return i;
    }
    return -1;
  }

  function objectAt(mp, x, y) {
    return (mp.objects || []).find((o) => o.x === x && o.y === y) || null;
  }

  function spotAt(mp, x, y) {
    return (mp.spots || []).find((s) => s.x === x && s.y === y) || null;
  }

  function findPlayerPath(mp, gx, gy, allowGoalSolid = false) {
    const rows = mp.rows || [];
    const mh = rows.length;
    const mw = rows[0] ? rows[0].length : 0;
    if (gx < 0 || gx >= mw || gy < 0 || gy >= mh) return [];
    if (g.x === gx && g.y === gy) return [];

    const q = [[g.x, g.y]];
    const parent = new Map();
    const key = (x, y) => `${x},${y}`;
    parent.set(key(g.x, g.y), null);
    let found = null;
    let head = 0;
    while (head < q.length && parent.size < 900) {
      const [cx, cy] = q[head++];
      for (const [dx, dy] of [[0, 1], [1, 0], [-1, 0], [0, -1]]) {
        const nx = cx + dx;
        const ny = cy + dy;
        if (nx < 0 || nx >= mw || ny < 0 || ny >= mh) continue;
        const nk = key(nx, ny);
        if (parent.has(nk)) continue;
        const isGoal = nx === gx && ny === gy;
        if (isGoal && allowGoalSolid) {
          found = [cx, cy];
          break;
        }
        if (!isGoal && isBlocked(mp, nx, ny)) continue;
        if (isGoal && isBlocked(mp, nx, ny)) continue;
        parent.set(nk, [cx, cy]);
        if (isGoal) {
          found = [nx, ny];
          break;
        }
        q.push([nx, ny]);
      }
      if (found) break;
    }
    if (!found) return [];
    const out = [];
    let cur = found;
    while (cur && !(cur[0] === g.x && cur[1] === g.y)) {
      const p = parent.get(key(cur[0], cur[1]));
      if (!p) break;
      const dx = cur[0] - p[0];
      const dy = cur[1] - p[1];
      const dName = dx > 0 ? 'right' : dx < 0 ? 'left' : dy > 0 ? 'down' : 'up';
      out.push(dName);
      cur = p;
    }
    out.reverse();
    return out;
  }

  async function warpTo(toMap, tx, ty, dir = 'down') {
    if (!MAPS[toMap]) return;
    playerPath = [];
    pendingTarget = null;
    springNotified = false;
    steamPuffs = [];
    ambientParticles = [];
    grassSway.clear();
    try {
      await fadeOut(200);
      g.map = toMap;
      g.x = tx;
      g.y = ty;
      g.dir = dir;
      partnerTrail = [];
      life.resetActors(toMap);
      const mp = currentMap();
      if (mp.music) audio.playBgm(mp.music);
      bannerText = mp.name || '';
      bannerTimer = 115;
      session.noteTodo('place', toMap);
      if (toMap === 'hk_street' && !g.flags.hk_arrive) g.flags.hk_arrive = true;
      if (toMap === 'sz_street' && !g.flags.sz_arrive) g.flags.sz_arrive = true;
    } finally {
      await fadeIn(200);
      resetFade();
    }
    await story.checkHeartEvent({ mapId: toMap, g });
  }

  async function walkScripted(who, path) {
    if (who !== 'me') return;
    for (const d of path) {
      const vec = DIRS[d];
      if (!vec) continue;
      g.dir = d;
      for (let i = 0; i < 8; i++) {
        stepTicks++;
        await wait(1);
      }
      g.x += vec[0];
      g.y += vec[1];
    }
  }

  async function sleepAndTally(passedOut = false) {
    if (!passedOut) {
      const k = await choiceMenu(
        ['睡到明早 06:00（结算出货箱）', '小憩片刻（回满伙伴体力）', '先不睡'],
        { title: '牧场小屋木床' },
      );
      if (k === 1) {
        session.healParty();
        const d = session.rollDay();
        if (d && d.e < NUM.energy.max) session.gainEnergy(4);
        audio.playSfx('heal');
        await sayDialog('在干草木床上小憩了一会儿，全队精力与体力回满了！');
        return;
      }
      if (k !== 0) return;
    } else {
      await sayDialog('凌晨两点眼皮沉得睁不开了……巡夜的老姜把你送回了木床上！');
    }
    try {
      await fadeOut(260);
      const summary = await session.sleepNight(passedOut, g);
      if (passedOut) {
        g.map = 'route1';
        g.x = 4;
        g.y = 15;
        g.dir = 'down';
      }
      life.resetActors(g.map);
      await ceremony.sleepSummary(summary);
    } finally {
      await fadeIn(260);
      resetFade();
    }
  }

  async function runBattle(opts) {
    if (!battleRunner) {
      await sayDialog('战前准备尚未就绪。');
      return 'lose';
    }
    const mp = currentMap();
    const kind = opts.kind || (opts.trainer ? 'trainer' : 'wild');
    const en = session.beginBattleEnergy(kind);
    const cfg = {
      kind,
      party: g.party,
      sp: opts.sp,
      level: opts.level,
      foes: opts.foes,
      trainer: opts.trainer || null,
      field: opts.field || (opts.trainer && opts.trainer.field) || null,
      bg: opts.bg || mp.bg || 'lawn',
      legendCap: session.legendCap(),
      bag: g.bag,
      expMul: en ? en.mul : 1,
      innov: g.innov,
      cards: g.cards,
    };
    let outcome = 'lose';
    try {
      await fadeOut(180);
      const res = await battleRunner(cfg);
      if (mp.music) audio.playBgm(mp.music);
      outcome = (res && res.outcome) || 'lose';
      if (opts.sp) g.seen[opts.sp] = true;
      if (opts.trainer && Array.isArray(opts.trainer.party)) {
        for (const [spId] of opts.trainer.party) g.seen[spId] = true;
      }

      let freshCatch = false;
      if (outcome === 'caught' && res && res.caught) {
        const c = res.caught;
        freshCatch = !g.pit[c.sp];
        g.seen[c.sp] = true;
        g.pit[c.sp] = (g.pit[c.sp] | 0) + 1;
        g.stats.caught = (g.stats.caught | 0) + 1;
        if (g.party.length < 6) g.party.push(c);
        else g.box.push(c);
      }
      if (outcome === 'win') {
        g.money = (g.money | 0) + ((res && res.moneyWon) | 0);
        g.stats.wins = (g.stats.wins | 0) + 1;
      }
      g.stats.battles = (g.stats.battles | 0) + 1;
      session.endBattleEnergy({ kind }, outcome, { fresh: freshCatch });

      if (outcome === 'lose' && !opts.noLose) {
        g._justLost = true;
        session.healParty();
        const hSpot = g.heal || { map: 'tower', x: 34, y: 18, dir: 'up' };
        await warpTo(hSpot.map, hSpot.x, hSpot.y, hSpot.dir || 'up');
        await sayDialog('勉强撑着一口气回到驿站铺床旁……歇了一觉后大家精神头都缓回来了。');
      } else {
        await fadeIn(220);
        resetFade();
        if (outcome === 'caught' && res && res.caught) {
          if (g.party.length >= 6 && g.box.includes(res.caught)) {
            await sayDialog(UI_TEXT.partyFull || '身边已带满 6 只伙伴，送回棉婶牧场休养。');
          }
          await ceremony.newDino({ dino: res.caught, title: '收服新伙伴！' });
        }
        if (outcome === 'lose' && opts.noLose) {
          session.healParty();
          await sayDialog('打得有点吃力……先喘口气把伙伴缓回来！');
        } else if (outcome === 'win' || outcome === 'caught') {
          await story.runEvolveCheck(g);
        }
      }
      await storage.saveNow();
      return outcome;
    } finally {
      if (getFadeAlpha() > 0) await fadeIn(160);
      resetFade();
    }
  }

  async function checkEggStep() {
    if (!g.egg) return;
    g.egg.steps = (g.egg.steps | 0) - 1;
    if (g.egg.steps > 0) return;
    const egg = g.egg;
    g.egg = null;
    const res = await session.addDino(egg.sp, 3, true);
    await ceremony.hatch({ spId: egg.sp, eggName: egg.name || '温热的龙蛋', dino: res && res.dino });
  }

  async function checkWildEncounter(mp, ch) {
    if (!mp.encounters || !isEncTile(ch)) return;
    const rate = mp.encounters.rate || 0.12;
    if (Math.random() > rate) return;
    const rows = season.wildExtra(mp.encounters, ALL_SPECIES, g.badges.length > 0);
    if (!rows.length) return;
    const totalW = rows.reduce((s, r) => s + r[1], 0);
    let r = Math.random() * totalW;
    let chosen = rows[0];
    for (const row of rows) {
      r -= row[1];
      if (r <= 0) { chosen = row; break; }
    }
    const [spId, , lo, hi] = chosen;
    const lv = lo + Math.floor(Math.random() * (hi - lo + 1));
    if (g.flags.dnd_on && g.party[0] && g.party[0].level - lv >= 5) return;
    audio.playSfx('encounter');
    await runBattle({ kind: 'wild', sp: spId, level: lv });
  }

  async function checkTrainerSight(mp) {
    for (const n of refreshActors(mp)) {
      if (!n.trainer || g.flags['tr_' + n.trainer]) continue;
      const sight = n.sight || 3;
      const vec = DIRS[n.dir || 'down'];
      if (!vec) continue;
      for (let d = 1; d <= sight; d++) {
        const tx = n.tx + vec[0] * d;
        const ty = n.ty + vec[1] * d;
        if (isSolidTile(tileAt(mp, tx, ty))) break;
        if (tx === g.x && ty === g.y) {
          playerPath = [];
          const t = TRAINERS[n.trainer];
          audio.playSfx('alert');
          await sayDialog(`${(t && t.title) || n.name}：${(t && t.before) || '站住，来切磋一场！'}`);
          const res = await runBattle({ kind: t && t.boss ? 'gym' : 'trainer', trainerId: n.trainer, trainer: t });
          if (res === 'win') {
            g.flags['tr_' + n.trainer] = true;
            if (t && t.after) await sayDialog(`${t.title}：${t.after}`);
          }
          return true;
        }
      }
    }
    return false;
  }

  async function onStepLanded() {
    const mp = currentMap();
    await checkEggStep();
    forage.stepForage();
    farm.stepFarm();

    const portals = [...(mp.warps || []), ...(mp.doors || [])];
    for (const w of portals) {
      if (w.x === g.x && w.y === g.y) {
        const trg = (mp.triggers || []).find((t) => t.x === g.x && t.y === g.y);
        if (trg && trg.run) {
          await story.runStory(trg.run, g);
          if (g.x !== w.x || g.y !== w.y) return;
        }
        audio.playSfx('door');
        await warpTo(w.to, w.tx ?? 1, w.ty ?? 1, w.dir || g.dir);
        return;
      }
    }

    const trg = (mp.triggers || []).find((t) => t.x === g.x && t.y === g.y);
    if (trg && trg.run) {
      await story.runStory(trg.run, g);
      return;
    }

    const saw = await checkTrainerSight(mp);
    if (!saw) await checkWildEncounter(mp, tileAt(mp, g.x, g.y));
  }

  async function talkToActor(actor, mp) {
    life.faceActorToward(actor.id, g.x, g.y);
    const person = TOWNSFOLK[actor.id];
    if (actor.trainer && !g.flags['tr_' + actor.trainer]) {
      const t = TRAINERS[actor.trainer];
      await sayDialog(`${(t && t.title) || actor.name}：${(t && t.before) || '来过几招！'}`);
      const res = await runBattle({ kind: t && t.boss ? 'gym' : 'trainer', trainerId: actor.trainer, trainer: t });
      if (res === 'win') {
        g.flags['tr_' + actor.trainer] = true;
        if (t && t.after) await sayDialog(`${t.title}：${t.after}`);
      }
      return;
    }
    const mustStoryFirst =
      (actor.id === 'mianshen' && (!g.flags.got_starter || !g.flags.got_retro)) ||
      (actor.id === 'atuo' && g.flags.got_starter && !g.flags.egg_given);
    if (mustStoryFirst && actor.talk && STORY[actor.talk]) {
      await story.runStory(actor.talk, g);
      return;
    }
    if (person) {
      const relayed = await social.checkRelayNpc(person, g);
      if (relayed) return;
      if (await story.checkHeartEvent({ npcId: actor.id, mapId: mp.id, g })) return;
      // Direct gift delivery if player is holding a gift in the hotbar!
      const held = session.heldGiftItem(g);
      if (held && person.social) {
        await social.giveSpecificGift(person, held.id, g);
        return;
      }
    }
    if (person && person.life) {
      const hasStory = !!(actor.talk && STORY[actor.talk]);
      await social.interactSocial(person, mp.id, g, hasStory
        ? { extraLabel: '正经事 / 委托', onExtra: () => story.runStory(actor.talk, g) }
        : {});
      return;
    }
    if (actor.talk && STORY[actor.talk]) {
      await story.runStory(actor.talk, g);
      return;
    }
    if (actor.trainer && g.flags['tr_' + actor.trainer]) {
      const t = TRAINERS[actor.trainer];
      await sayDialog(`${(t && t.title) || actor.name}：${(t && t.after) || '这一手真叫人佩服！'}`);
    }
  }

  async function interactTile(tx, ty) {
    const mp = currentMap();
    const actor = life.actorAt(tx, ty);
    if (actor) {
      await talkToActor(actor, mp);
      return true;
    }

    const pIdx = plotAt(mp, tx, ty);
    if (pIdx >= 0) {
      await farm.useToolOnPlot(pIdx, session.activeSlot(g), spawnHarvestBounce);
      return true;
    }

    if (mp.id === 'route1') {
      const fIdx = (FINDS.spots || []).findIndex(([sx, sy]) => sx === tx && sy === ty);
      if (fIdx >= 0 && forage.findAtSpot(fIdx)) {
        await forage.pickUpFind(fIdx);
        return true;
      }
    }

    if (tileAt(mp, tx, ty) === '~') {
      const slot = session.activeSlot(g);
      if (slot && slot.id === 'can') {
        g.water = (NUM.hotbar && NUM.hotbar.waterMax) || 20;
        audio.playSfx('heal');
        showToast('铜水壶舀满了清水 (20/20)');
        return true;
      }
      if (mp.biome === 'hotspring' || mp.id === 'backhill') {
        session.healParty();
        session.gainEnergy(NUM.energy.max || 20);
        audio.playSfx('heal');
        playerBubble = { iconIdx: 21, timer: 90 };
        await sayDialog('在雾气蒸腾的乳蓝汤泉边好好泡了一阵……浑身暖洋洋的，精力与恐龙全员体力都回满了！');
        return true;
      }
      if (mp.id === 'route1' || mp.biome === 'lake' || mp.biome === 'beach') {
        await forage.interactPond();
        return true;
      }
    }

    const sp = spotAt(mp, tx, ty);
    if (sp) {
      const sk = sp.talk || sp.run;
      if (sk && STORY[sk]) {
        await story.runStory(sk, g);
        return true;
      }
      if (sp.heal) {
        session.healParty();
        session.gainEnergy(NUM.energy.max || 20);
        audio.playSfx('heal');
        playerBubble = { iconIdx: 21, timer: 90 };
        showToast('热泉暖雾扑面，精力与全队体力回满！');
        return true;
      }
      if (sp.text) {
        await sayDialog(sp.text);
        return true;
      }
    }

    const obj = objectAt(mp, tx, ty);
    if (obj) {
      if (obj.kind === 'bed' || obj.run === 'tower.rest') {
        await sleepAndTally(false);
        return true;
      }
      if (obj.kind === 'shipping_bin' || obj.run === 'farm.shipBox') {
        await farm.openShipBox();
        return true;
      }
      if (obj.run === 'shop.window' && obj.args && obj.args.shop) {
        await story.openShop(obj.args.shop, g);
        return true;
      }
      const okKey = obj.run || obj.talk;
      if (okKey && STORY[okKey]) {
        await story.runStory(okKey, g);
        return true;
      }
      if (obj.text) {
        await sayDialog(obj.text);
        return true;
      }
    }

    // Check warps/doors clicked directly
    const portal = [...(mp.warps || []), ...(mp.doors || [])].find((w) => w.x === tx && w.y === ty);
    if (portal) {
      audio.playSfx('door');
      await warpTo(portal.to, portal.tx ?? 1, portal.ty ?? 1, portal.dir || g.dir);
      return true;
    }

    if (mp.id === 'route1' && tx === 6 && ty === 19) {
      await farm.inspectFarmSign();
      return true;
    }
    return false;
  }

  async function interactFacing() {
    const vec = DIRS[g.dir || 'down'];
    const fx = g.x + vec[0];
    const fy = g.y + vec[1];
    if (await interactTile(fx, fy)) return;
    await interactTile(g.x, g.y);
  }

  function layoutHud() {
    const W = core.W;
    const H = core.H;
    const safeArea = core.safeArea;
    const st = safeArea ? safeArea.top : 0;
    const sb = safeArea ? safeArea.bottom : 0;
    const sl = safeArea ? safeArea.left : 0;
    const sr = safeArea ? safeArea.right : 0;
    const isCompact = W < 235;
    const slotSize = 22;
    const gap = 2;
    const cols = isCompact ? 4 : 8;
    const rows = isCompact ? 2 : 1;
    const totalW = cols * slotSize + (cols - 1) * gap;
    const totalH = rows * slotSize + (rows - 1) * gap;
    const hbX = Math.floor((W - totalW) / 2);
    const hbY = H - sb - totalH - (isCompact ? 6 : 4);
    const bagBtn = isCompact ? [sl + 4, st + 4, 38, 18] : [sl + 6, st + 6, 42, 20];
    const mapBtn = isCompact ? [sl + 44, st + 4, 34, 18] : [sl + 52, st + 6, 42, 20];
    const clkW = isCompact ? 104 : 112;
    const clkH = 50;
    const clkX = W - sr - clkW - (isCompact ? 4 : 6);
    const clkY = st + (isCompact ? 4 : 6);
    const enH = isCompact ? 46 : 54;
    const enX = W - sr - (isCompact ? 16 : 18);
    const enY = H - sb - enH - (isCompact ? 6 : 8);
    return {
      isCompact, slotSize, gap, cols, rows, totalW, totalH,
      hbX, hbY, bagBtn, mapBtn, clkX, clkY, clkW, clkH, enX, enY, enH, st, sb,
    };
  }

  async function handleWorldClick() {
    const hud = layoutHud();
    if (pointer.hit(hud.bagBtn[0], hud.bagBtn[1], hud.bagBtn[2], hud.bagBtn[3])) {
      pointer.consume();
      audio.playSfx('tick');
      busy = true;
      try { await menu.open(g, 0); } finally { busy = false; }
      return;
    }
    if (pointer.hit(hud.mapBtn[0], hud.mapBtn[1], hud.mapBtn[2], hud.mapBtn[3])) {
      pointer.consume();
      audio.playSfx('tick');
      busy = true;
      try { await menu.open(g, 3); } finally { busy = false; }
      return;
    }
    for (let i = 0; i < 8; i++) {
      const col = i % hud.cols;
      const row = Math.floor(i / hud.cols);
      const sx = hud.hbX + col * (hud.slotSize + hud.gap);
      const sy = hud.hbY + row * (hud.slotSize + hud.gap);
      if (pointer.hit(sx, sy, hud.slotSize, hud.slotSize)) {
        pointer.consume();
        session.selectSlot(i, g);
        audio.playSfx('tick');
        return;
      }
    }

    const { tx, ty } = pointer.toWorld(lastCamX, lastCamY);
    pointer.consume();
    const mp = currentMap();
    const dist = Math.abs(tx - g.x) + Math.abs(ty - g.y);

    // Check if clicked tile has an interactive target (NPC, plot, spot, object, pond, portal)
    const hasActor = !!life.actorAt(tx, ty);
    const hasPlot = plotAt(mp, tx, ty) >= 0;
    const hasSpot = !!spotAt(mp, tx, ty);
    const hasObj = !!objectAt(mp, tx, ty);
    const hasPond = tileAt(mp, tx, ty) === '~';
    const hasPortal = [...(mp.warps || []), ...(mp.doors || [])].some((w) => w.x === tx && w.y === ty);
    const interactive = hasActor || hasPlot || hasSpot || hasObj || hasPond || hasPortal;

    if (interactive && dist <= 1) {
      if (tx !== g.x || ty !== g.y) {
        const dx = tx - g.x;
        const dy = ty - g.y;
        g.dir = Math.abs(dx) >= Math.abs(dy) ? (dx > 0 ? 'right' : 'left') : (dy > 0 ? 'down' : 'up');
      }
      busy = true;
      try { await interactTile(tx, ty); } finally { busy = false; }
      return;
    }

    if (interactive) {
      const allowGoalSolid = hasActor || hasSpot || hasObj || hasPond;
      const path = findPlayerPath(mp, tx, ty, allowGoalSolid);
      if (path.length) {
        playerPath = path;
        pendingTarget = { tx, ty };
        return;
      }
    }

    // Walk directly to clicked ground tile
    const path = findPlayerPath(mp, tx, ty, false);
    if (path.length) {
      playerPath = path;
      pendingTarget = null;
    }
  }

  return {
    init(initGame) {
      g = initGame || getGame();
      busy = false;
      moving = null;
      playerPath = [];
      pendingTarget = null;
      playerBubble = null;
      shakeTimer = 0;
      steamPuffs = [];
      ambientParticles = [];
      grassSway.clear();
      life.resetActors(g.map);
      story.bindUI({
        battle: runBattle,
        ceremony,
        chapterCard: (opts) => menu.chapterEnd({ ...opts, g }),
        walk: walkScripted,
        warp: warpTo,
        shake: (n) => { shakeTimer = Math.max(shakeTimer, n | 0); },
        emote: (who, idx, frames) => {
          if (who === 'me') playerBubble = { iconIdx: idx, timer: frames || 90 };
          else life.triggerBubble(who, idx, frames || 90);
        },
      });
      const mp = currentMap();
      if (mp.music) audio.playBgm(mp.music);
      bannerText = mp.name || '';
      bannerTimer = 115;
    },

    async onEntered(isNew) {
      if (isNew || (g && !g.flags.intro_done)) {
        busy = true;
        try {
          await story.runStory('prologue', g);
        } finally {
          busy = false;
        }
      }
    },

    async enterWorld(initGame, isNew) {
      this.init(initGame);
      await this.onEntered(isNew);
    },

    draw(ctx) {
      if (!g) return;
      const W = core.W;
      const H = core.H;
      const mp = currentMap();
      const rows = mp.rows || [];
      const mh = rows.length;
      const mw = rows[0] ? rows[0].length : 1;
      const f = getFrame();
      const hud = layoutHud();
      const borderBiome = inferBorderBiome(mp);

      clear(ctx, W, H, mp.void || '#1c140e');

      const vec = moving ? DIRS[moving.dir] : [0, 0];
      const offX = moving ? vec[0] * moving.px : 0;
      const offY = moving ? vec[1] * moving.px : 0;
      const pxWorld = g.x * TS + offX;
      const pyWorld = g.y * TS + offY;

      let camX = pxWorld + TS / 2 - W / 2;
      let camY = pyWorld + TS / 2 - H / 2;
      if (mw * TS > W) camX = Math.max(0, Math.min(mw * TS - W, camX));
      else camX = Math.floor((mw * TS - W) / 2);
      if (mh * TS > H) camY = Math.max(0, Math.min(mh * TS - H, camY));
      else camY = Math.floor((mh * TS - H) / 2);
      if (shakeTimer > 0) {
        camX += Math.round(Math.sin(shakeTimer * 2.1) * 3);
        camY += Math.round(Math.cos(shakeTimer * 1.7) * 2);
      }
      camX = Math.round(camX);
      camY = Math.round(camY);
      lastCamX = camX;
      lastCamY = camY;

      const sIdx = season.now().s;
      const bakedBg = mp.bgImage ? getImage(mp.bgImage) : null;
      const x0 = Math.floor(camX / TS) - 1;
      const y0 = Math.floor(camY / TS) - 1;
      const x1 = Math.ceil((camX + W) / TS) + 1;
      const y1 = Math.ceil((camY + H) / TS) + 1;

      // =====================================================================
      // LAYER 1: Back (Base Ground + 47-Tile Blob Autotile + Micro-Details)
      // =====================================================================
      const bImg = getImage('biome_sheet');
      const g64Img = getImage('grounds_64');
      const autoImg = getImage('autotile_sheet');
      const cliffImg = getImage('cliffs_cave_sheet');
      const intImg = getImage('interior_sheet');
      const hasB = !!(bImg && bImg.width >= 128 && bImg.height >= 128);
      const hasG64 = !!(g64Img && g64Img.width >= 256 && g64Img.height >= 64);
      const hasAuto = !!(autoImg && autoImg.width >= 80 && autoImg.height >= 128);
      const hasCliff = !!(cliffImg && cliffImg.width >= 192 && cliffImg.height >= 160);
      const hasInt = !!(intImg && intImg.width >= 192 && intImg.height >= 160);
      const interior = isInteriorMap(mp);
      const mine = isMineMap(mp);
      const biome = mp.biome || '';

      const isSameChar = (target) => (nx, ny) => tileAt(mp, nx, ny) === target;
      const isRoadChar = (nx, ny) => {
        const c = tileAt(mp, nx, ny);
        return c === ':' || c === '=';
      };
      const isStoneChar = (nx, ny) => tileAt(mp, nx, ny) === '.';
      const isWaterChar = (nx, ny) => tileAt(mp, nx, ny) === '~';
      const isCarpetChar = (nx, ny) => {
        const c = tileAt(mp, nx, ny);
        return c === 'g' || c === '=';
      };
      const floorType = mp.floorStyle === 'lab' ? 64 : mp.floorStyle === 'stone' ? 32 : mp.floorStyle === 'wood' ? 0
        : (mp.id === 'sz_lab') ? 64 : (['gym1', 'hk_hall', 'hk_gym', 'sz_hall'].includes(mp.id)) ? 32 : 0;
      const wallType = mp.northWall === 'tavern' ? 32 : (mp.northWall === 'lab' || mp.northWall === 'stone') ? 64
        : mp.id === 'b1' ? 32 : (['sz_lab', 'gym1', 'hk_hall', 'hk_gym', 'sz_hall'].includes(mp.id)) ? 64 : 0;

      for (let y = y0; y <= y1; y++) {
        for (let x = x0; x <= x1; x++) {
          const sx = x * TS - camX;
          const sy = y * TS - camY;
          if (x < 0 || y < 0 || x >= mw || y >= mh) {
            if (mine) {
              ctx.fillStyle = '#100c14';
              ctx.fillRect(sx, sy, TS, TS);
            } else if (interior) {
              ctx.fillStyle = '#120d0a';
              ctx.fillRect(sx, sy, TS, TS);
            } else {
              const outBorder = (borderBiome === 'ocean' && y < 0) ? 'forest' : borderBiome;
              drawBorderTile(ctx, outBorder, sx, sy, x, y, f);
            }
          } else if (!bakedBg) {
            const ch = tileAt(mp, x, y);
            if (interior && ch === 'X') {
              ctx.fillStyle = '#120d0a';
              ctx.fillRect(sx, sy, TS, TS);
              continue;
            }
            if (mine && ch === 'X') {
              ctx.fillStyle = '#100c14';
              ctx.fillRect(sx, sy, TS, TS);
              if (hasCliff) drawBlobTile(ctx, 'cliffs_cave_sheet', 48, sx, sy, isSameChar('X'), x, y);
              continue;
            }

            // 1a. Natural seamless 64x64 base ground underneath tile (so autotile margins blend smoothly!)
            if (interior && hasInt) {
              ctx.drawImage(intImg, floorType + (x & 1) * 16, 48 + (y & 1) * 16, 16, 16, sx, sy, 16, 16);
            } else if (mine) {
              if (hasG64) ctx.drawImage(g64Img, 192 + (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 16, 16);
              else if (hasB) ctx.drawImage(bImg, ((x + y) & 1) * 16, 32, 16, 16, sx, sy, 16, 16);
            } else if (biome === 'canyon' || biome === 'rift' || mp.bg === 'gym2') {
              if (hasG64) ctx.drawImage(g64Img, 64 + (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 16, 16);
              else if (hasB) ctx.drawImage(bImg, ((x + y) & 1) * 16, 16, 16, 16, sx, sy, 16, 16);
            } else if (biome === 'harbor' || biome === 'beach' || biome === 'lake' || mp.bg === 'beach') {
              if (hasG64) ctx.drawImage(g64Img, 128 + (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 16, 16);
              else if (hasB) ctx.drawImage(bImg, biome === 'lake' ? ((x + y) & 1) * 16 : 96, biome === 'lake' ? 0 : 16, 16, 16, sx, sy, 16, 16);
            } else if (biome === 'hotspring' || biome === 'forest' || biome === 'courtyard') {
              if (hasG64) ctx.drawImage(g64Img, (x & 3) * 16, (y & 3) * 16, 16, 16, sx, sy, 16, 16);
              else if (hasB) ctx.drawImage(bImg, ((x + y) & 1) * 16, 0, 16, 16, sx, sy, 16, 16);
            } else if (mp.bg === 'lawn' || mp.bg === 'beach') {
              const gKey = mp.bg === 'beach' ? 'ground_sand' : 'ground_grass';
              if (!drawGroundSlice(ctx, gKey, sx, sy, x, y)) {
                ctx.drawImage(getTileSprite(mp.bg, ',', sIdx, f, biome), sx, sy);
              }
            } else {
              ctx.drawImage(getTileSprite(mp.bg || 'lawn', 'o', (x + y) & 1 ? sIdx ^ 1 : sIdx, f, biome), sx, sy);
            }

            // 1b. Autotile overlays (Paths, Stone, Water/HotSpring/Ocean, Carpets)
            if (hasAuto) {
              if (!mine && !interior && ch === ':') {
                drawBlobTile(ctx, 'autotile_sheet', 0, sx, sy, isRoadChar, x, y);
              } else if (!mine && !interior && ch === '.') {
                if (biome === 'hotspring') drawBlobTile(ctx, 'autotile_sheet', 16, sx, sy, isStoneChar, x, y);
                else drawBlobTile(ctx, 'autotile_sheet', 16, sx, sy, isStoneChar, x, y);
              } else if (ch === '~') {
                const waterRow = biome === 'hotspring' ? 48 : (biome === 'ocean' || biome === 'beach' || biome === 'harbor' || mp.id.startsWith('hk_')) ? 64 : 32;
                drawBlobTile(ctx, 'autotile_sheet', waterRow, sx, sy, isWaterChar, x, y);
                if (waterRow === 64 && (((x + (f >> 4)) & 3) === 0)) {
                  ctx.fillStyle = 'rgba(244, 252, 255, 0.35)';
                  ctx.fillRect(sx + 3, sy + 6 + (((f >> 4) + x) & 1), 8, 1);
                } else if (waterRow !== 64 && (((x * 3 + y * 5 + (f >> 4)) % 7) === 0)) {
                  ctx.fillStyle = 'rgba(255, 255, 255, 0.32)';
                  ctx.fillRect(sx + 4, sy + 7, 6, 1);
                }
              } else if (interior && (ch === 'g' || ch === '=')) {
                drawBlobTile(ctx, 'autotile_sheet', 112, sx, sy, isCarpetChar, x, y);
              }
            } else if (ch === '~' || ch === ':' || ch === '.' || ch === 'g') {
              ctx.drawImage(getTileSprite(mp.bg || 'lawn', ch, sIdx, f, biome), sx, sy);
            }

            // 1c. Mine rail tracks & special Back tiles
            if (mine && (ch === '_' || ch === '=')) {
              if (hasB) ctx.drawImage(bImg, (ch === '=' ? 7 : 6) * 16, 32, 16, 16, sx, sy, 16, 16);
              else ctx.drawImage(getTileSprite(mp.bg, ch, sIdx, f, biome), sx, sy);
            } else if (!interior && ch === '=' && (!mp.bridges || !mp.bridges.length) && (!mp.cliffs || !mp.cliffs.length)) {
              if (hasB) ctx.drawImage(bImg, 80, 0, 16, 16, sx, sy, 16, 16);
            }

            // 1d. Sparse ~16% Surface Micro-Details (clover/pebbles/leaves/shells)
            if (hasInt && !interior && (ch === ',' || ch === ' ' || ch === 'a')) {
              const mh32 = ((x * 73856093) ^ (y * 19349663)) >>> 0;
              if ((mh32 % 100) < 16) {
                let dIdx = 0;
                if (mine) dIdx = 1;
                else if (biome === 'canyon' || biome === 'rift') dIdx = (mh32 & 1) ? 1 : 2;
                else if (biome === 'beach' || biome === 'harbor' || biome === 'ocean') dIdx = 3;
                else if (biome === 'forest' || biome === 'hotspring') dIdx = (mh32 % 3 === 0) ? 2 : 0;
                else dIdx = mh32 & 1;
                ctx.drawImage(intImg, 128 + dIdx * 16, 136, 16, 16, sx, sy, 16, 16);
              }
            }
          }
        }
      }

      if (bakedBg) {
        ctx.drawImage(bakedBg, -camX, -camY);
        for (let y = 19; y <= 24; y++) {
          for (let x = 9; x <= 16; x++) {
            if (tileAt(mp, x, y) === '~' && ((x + y + (f >> 4)) % 5 === 0)) {
              ctx.fillStyle = 'rgba(255, 255, 255, 0.35)';
              ctx.fillRect(x * TS - camX + 3, y * TS - camY + 6, 6, 1);
            }
          }
        }
      }

      // Farm plots (unplowed grass stays clean; tilled plots auto-connect via Row 5/6)
      if (mp.id === 'route1') {
        const h = homeState(g);
        for (let i = 0; i < (h.farm.n || 6) && i < PLOTS.length; i++) {
          const [fx, fy] = PLOTS[i];
          farm.drawPlotTile(ctx, fx * TS - camX, fy * TS - camY, i);
        }
        const props = getImage('props_sheet');
        if (props) {
          ctx.drawImage(props, 80, 0, 32, 24, 7 * TS - camX - 4, 19 * TS - camY - 8, 32, 24);
          ctx.drawImage(props, 64, 64, 16, 16, 6 * TS - camX, 19 * TS - camY, 16, 16);
        }
        for (let i = 0; i < (FINDS.spots || []).length; i++) {
          const [fx, fy] = FINDS.spots[i];
          if (forage.findAtSpot(i)) forage.drawFindSpot(ctx, fx * TS - camX, fy * TS - camY, i);
        }
        if (!g.flags.got_starter) {
          const starters = [['parasaur', 25, 19], ['spino', 27, 19], ['tapejara', 29, 19]];
          for (const [spId, dx, dy] of starters) {
            const bob = ((f + dx * 7) >> 4) % 2;
            ctx.fillStyle = 'rgba(0,0,0,0.22)';
            ctx.fillRect(dx * TS - camX + 2, dy * TS - camY + 12, 12, 3);
            ctx.drawImage(getDinoSprite(spId), 0, 0, 64, 64, dx * TS - camX - 4, dy * TS - camY - 6 + bob, 24, 24);
          }
        }
      }

      // =====================================================================
      // LAYER 2: Buildings / Cliffs / Cutaway Walls / Mine Gate / Wood Bridges
      // =====================================================================
      if (!bakedBg) {
        if (hasCliff && Array.isArray(mp.cliffs)) {
          for (const cl of mp.cliffs) {
            const baseCol = cl.kind === 'canyon' ? 128 : 0;
            for (let dx = 0; dx < (cl.w || 1); dx++) {
              const cx = cl.x + dx;
              const sx = cx * TS - camX;
              const sy = cl.y * TS - camY;
              if (cl.stairX != null && (cx === cl.stairX || cx === cl.stairX + 1)) {
                const stX = cl.kind === 'canyon' ? 176 : 48 + (cx - cl.stairX) * 16;
                ctx.drawImage(cliffImg, stX, 0, 16, 48, sx, sy, 16, 48);
              } else {
                const seg = dx === 0 ? 0 : dx === cl.w - 1 ? 32 : 16;
                ctx.drawImage(cliffImg, baseCol + seg, 0, 16, 48, sx, sy, 16, 48);
              }
            }
          }
        }

        if (hasCliff && mp.mineGate) {
          ctx.drawImage(cliffImg, 80, 0, 48, 48, mp.mineGate.x * TS - camX, mp.mineGate.y * TS - camY, 48, 48);
        }

        if (hasCliff && Array.isArray(mp.bridges)) {
          for (const br of mp.bridges) {
            const sx = br.x * TS - camX;
            const sy = br.y * TS - camY;
            if (br.dir === 'v') {
              const bh = br.h || 2;
              for (let dy = 0; dy < bh; dy++) {
                const isTip = dy === bh - 1;
                ctx.drawImage(cliffImg, 160, 72, 32, isTip ? 24 : 16, sx - ((br.w || 2) < 2 ? 8 : 0), sy + dy * TS, 32, isTip ? 24 : 16);
              }
            } else {
              for (let dx = 0; dx < (br.w || 2); dx++) {
                ctx.drawImage(cliffImg, 128 + (dx % 2) * 16, 72, 16, 24, sx + dx * TS, sy - 4, 16, 24);
              }
            }
          }
        }

        // Mine 2-tile north rock walls & ladders + Interior 3-tile cutaway north walls
        const WALL_CHARS = 'WAZLRGCIQBwH';
        for (let y = Math.max(0, y0); y <= Math.min(mh - 1, y1 + 2); y++) {
          for (let x = Math.max(0, x0); x <= Math.min(mw - 1, x1); x++) {
            const ch = tileAt(mp, x, y);
            const sx = x * TS - camX;
            const sy = y * TS - camY;
            if (mine) {
              if (ch === 'H' || ch === 'E') {
                if (hasCliff) ctx.drawImage(cliffImg, (ch === 'H' || y > mh / 2) ? 112 : 96, 80, 16, 16, sx, sy, 16, 16);
              } else if ((ch === 'W' || ch === 'B' || ch === '>') && hasCliff) {
                const below = tileAt(mp, x, y + 1);
                const v = ((x * 13 + y * 7) & 7) === 0 ? 3 : ((x * 5 + y * 11) & 3) === 0 ? 2 : (x & 1);
                if (below !== 'W' && below !== 'B' && below !== '>' && below !== 'X') {
                  ctx.drawImage(cliffImg, v * 16, 64, 16, 32, sx, sy - 16, 16, 32);
                } else if (below === 'X') {
                  ctx.drawImage(cliffImg, (x & 1) * 16, 64, 16, 16, sx, sy, 16, 16);
                }
              } else if (ch !== 'X' && hasCliff && tileAt(mp, x, y - 1) === 'X' && tileAt(mp, x, y - 2) === 'X') {
                const v = ((x * 13 + y * 7) & 7) === 0 ? 3 : ((x * 5 + y * 11) & 3) === 0 ? 2 : (x & 1);
                ctx.drawImage(cliffImg, v * 16, 64, 16, 32, sx, sy - 32, 16, 32);
              }
            } else if (interior) {
              const isWall = WALL_CHARS.includes(ch);
              if (isWall && hasInt) {
                const below = tileAt(mp, x, y + 1);
                const belowIsFloor = below !== 'X' && !WALL_CHARS.includes(below) && below !== 'E';
                if (belowIsFloor) {
                  ctx.drawImage(intImg, wallType + (x & 1) * 16, 0, 16, 48, sx, sy - 32, 16, 48);
                } else {
                  const above = tileAt(mp, x, y - 1);
                  if (above === 'X' || y === 0) {
                    ctx.fillStyle = '#241710';
                    ctx.fillRect(sx, sy, 16, 16);
                  }
                }
              } else if ((ch === 'E' || ch === 'H') && hasCliff) {
                if (hasInt) ctx.drawImage(intImg, wallType + (x & 1) * 16, 0, 16, 48, sx, sy - 32, 16, 48);
                ctx.drawImage(cliffImg, 112, 80, 16, 16, sx, sy, 16, 16);
              } else if (ch === 'D' && hasInt) {
                ctx.drawImage(intImg, 96, 32, 32, 16, sx - 8, sy, 32, 16);
              }
            } else if (!mp.cliffs && (ch === 'W' || ch === 'B') && hasB) {
              ctx.drawImage(bImg, (biome === 'canyon' || biome === 'rift') ? 32 : 0, 16, 16, 16, sx, sy, 16, 16);
            }
          }
        }

        // Wall-mounted decor (windows, paintings, wanted boards, fossil plaques)
        if (hasInt && Array.isArray(mp.furnishings)) {
          for (const fu of mp.furnishings) {
            const wd = WALL_DECOR_INT[fu.kind];
            if (wd) {
              ctx.drawImage(intImg, wd[0], wd[1], wd[2], wd[3], fu.x * TS - camX, fu.y * TS - camY - (wd[3] - 16), wd[2], wd[3]);
            }
          }
        }
      }

      // Spot highlights & ore/fossil/tablet/shrine sprites
      if (hasB && Array.isArray(mp.spots)) {
        for (const sp of mp.spots) {
          const sx = sp.x * TS - camX;
          const sy = sp.y * TS - camY;
          if (sp.kind === 'ore') ctx.drawImage(bImg, 48, 32, 16, 16, sx, sy, 16, 16);
          else if (sp.kind === 'fossil') ctx.drawImage(bImg, 64, 32, 16, 16, sx, sy, 16, 16);
          else if (sp.kind === 'tablet' || sp.kind === 'shrine') ctx.drawImage(bImg, 80, 32, 16, 16, sx, sy, 16, 16);
          else if (sp.kind === 'clue') {
            if ((f >> 4) % 2 === 0) {
              ctx.fillStyle = 'rgba(253, 230, 162, 0.75)';
              ctx.fillRect(sx + 6, sy + 6, 4, 4);
            }
          }
        }
      }

      // Soft targeting outline ONLY when holding hoe/can/seed on route1 farm or aiming at interactive target
      const facingVec = DIRS[g.dir || 'down'];
      const targetX = g.x + facingVec[0];
      const targetY = g.y + facingVec[1];
      const activeTool = session.activeSlot(g);
      const isFarmTool = activeTool && (activeTool.id === 'hoe' || activeTool.id === 'can' || (ITEMS[activeTool.id] && ITEMS[activeTool.id].k === 'seed'));
      if ((mp.id === 'route1' && plotAt(mp, targetX, targetY) >= 0 && isFarmTool) || objectAt(mp, targetX, targetY) || spotAt(mp, targetX, targetY)) {
        ctx.strokeStyle = 'rgba(107, 232, 90, 0.75)';
        ctx.lineWidth = 1;
        ctx.strokeRect(targetX * TS - camX + 0.5, targetY * TS - camY + 0.5, TS - 1, TS - 1);
      }

      // =====================================================================
      // LAYER 3: Front (Strict bottomY Y-Sorted Entities, Trunks, Grass Sway)
      // =====================================================================
      const drawables = [];
      const propsImg = getImage('props_sheet');

      if (mp.id === 'route1' && propsImg) {
        for (const [tx, ty] of ROUTE1_TREES) {
          drawables.push({
            sortY: (ty + 1) * TS,
            draw: () => ctx.drawImage(propsImg, 0, 28, 32, 20, tx * TS - camX - 8, (ty + 1) * TS - camY - 20, 32, 20),
          });
        }
        for (const [lx, ly] of ROUTE1_LAMPS) {
          drawables.push({
            sortY: ly * TS + 10,
            draw: () => ctx.drawImage(propsImg, 48, 0, 16, 32, lx * TS - camX, ly * TS - camY - 18, 16, 32),
          });
        }
      }

      // Declarative mp.trees: lower trunk + ground shadow in Layer 3 Front
      if (hasCliff && Array.isArray(mp.trees)) {
        for (const tr of mp.trees) {
          const xOff = tr.kind === 'oak' ? 48 : tr.kind === 'cycad' ? 96 : 0;
          drawables.push({
            sortY: (tr.y + 1) * TS,
            draw: () => ctx.drawImage(cliffImg, xOff, 140, 48, 20, tr.x * TS - camX - 16, (tr.y + 1) * TS - camY - 20, 48, 20),
          });
        }
      }

      // Furnishings (interior furniture, tents, hollow logs, mine arches lower posts)
      if (Array.isArray(mp.furnishings)) {
        for (const fu of mp.furnishings) {
          if (fu.kind === 'sunbeam' || WALL_DECOR_INT[fu.kind]) continue;
          if (fu.kind === 'tent' && hasCliff) {
            drawables.push({
              sortY: (fu.y + 2) * TS,
              draw: () => ctx.drawImage(cliffImg, 144, 96, 48, 36, fu.x * TS - camX, fu.y * TS - camY - 4, 48, 36),
            });
          } else if (fu.kind === 'hollow_log' && hasCliff) {
            drawables.push({
              sortY: (fu.y + 1) * TS + 6,
              draw: () => ctx.drawImage(cliffImg, 144, 132, 48, 28, fu.x * TS - camX, fu.y * TS - camY - 8, 48, 28),
            });
          } else if (fu.kind === 'mine_arch' && hasCliff) {
            drawables.push({
              sortY: (fu.y + 1) * TS,
              draw: () => ctx.drawImage(cliffImg, 64, 80, 32, 16, fu.x * TS - camX, fu.y * TS - camY, 32, 16),
            });
          } else if (hasInt && FURNISHING_INT[fu.kind]) {
            const [fx, fy, fw, fh] = FURNISHING_INT[fu.kind];
            drawables.push({
              sortY: fu.y * TS + Math.max(16, fh - 8),
              draw: () => ctx.drawImage(intImg, fx, fy, fw, fh, fu.x * TS - camX, fu.y * TS - camY - Math.max(0, fh - 24), fw, fh),
            });
          }
        }
      }

      // Swaying multi-blade wild grass (", & non-mine u) & glowing mine crystal clusters (mine u/")
      if (!bakedBg) {
        for (let y = Math.max(0, y0); y <= Math.min(mh - 1, y1); y++) {
          for (let x = Math.max(0, x0); x <= Math.min(mw - 1, x1); x++) {
            const ch = tileAt(mp, x, y);
            if ((ch === '"' || ch === 'u') && !mine) {
              const sw = grassSway.get(`${x},${y}`) || 0;
              const off = sw > 0 ? Math.round(Math.sin(sw * 0.55) * (sw / 8)) : Math.round(Math.sin(f * 0.05 + x * 0.8 + y * 0.5) * 0.7);
              const v = (x * 7 + y * 13) % 3;
              drawables.push({
                sortY: (y + 1) * TS - 3,
                draw: () => {
                  const sx = x * TS - camX + off;
                  const sy = (y + 1) * TS - camY - 22;
                  if (hasCliff) ctx.drawImage(cliffImg, 128 + v * 16, 48, 16, 24, sx, sy, 16, 24);
                },
              });
            } else if (mine && (ch === 'u' || ch === '"')) {
              const sw = grassSway.get(`${x},${y}`) || 0;
              const off = sw > 0 ? Math.round(Math.sin(sw * 0.55) * 1) : 0;
              drawables.push({
                sortY: (y + 1) * TS - 3,
                draw: () => {
                  if (hasCliff) ctx.drawImage(cliffImg, 176, 48, 16, 24, x * TS - camX + off, (y + 1) * TS - camY - 22, 16, 24);
                },
              });
            }
          }
        }
      }

      // Outer Biome Skirt 32x32 scattered trees/pillars + fallback non-mp.trees 'Y' & beach ';' tiles
      if (hasB) {
        for (let y = y0; y <= y1; y++) {
          for (let x = x0; x <= x1; x++) {
            const outOfBounds = x < 0 || y < 0 || x >= mw || y >= mh;
            if (outOfBounds && !mine && !interior) {
              const outBorder = (borderBiome === 'ocean' && y < 0) ? 'forest' : borderBiome;
              if ((outBorder === 'forest' || outBorder === 'canyon') && (((x * 7 + y * 13) & 7) === 0)) {
                const bx = outBorder === 'canyon' ? 32 : 0;
                drawables.push({
                  sortY: (y + 1) * TS,
                  draw: () => ctx.drawImage(bImg, bx, 64, 32, 32, x * TS - camX - 8, (y + 1) * TS - camY - 30, 32, 32),
                });
              }
            } else if (!outOfBounds && !bakedBg && !mine && !interior) {
              const ch = tileAt(mp, x, y);
              if ((!mp.trees || !mp.trees.length) && ch === 'Y' && (biome === 'hotspring' || biome === 'forest' || biome === 'lake' || biome === 'canyon')) {
                const bx = biome === 'canyon' ? 32 : (biome === 'forest' && ((x + y) & 1)) ? 64 : 0;
                drawables.push({
                  sortY: (y + 1) * TS,
                  draw: () => ctx.drawImage(bImg, bx, 64, 32, 32, x * TS - camX - 8, (y + 1) * TS - camY - 28, 32, 32),
                });
              } else if (biome === 'beach' && ch === ';') {
                const isInnerSpot = y > 0 && x > 0 && x < mw - 1;
                if (isInnerSpot || ((y === 0 && (x & 1) === 0) || (y > 0 && (y & 1) === 0))) {
                  drawables.push({
                    sortY: (y + 1) * TS,
                    draw: () => ctx.drawImage(bImg, 0, 64, 32, 32, x * TS - camX - 8, (y + 1) * TS - camY - 28, 32, 32),
                  });
                }
              }
            }
          }
        }
        if (Array.isArray(mp.spots)) {
          for (const sp of mp.spots) {
            if (sp.kind === 'campfire') {
              drawables.push({
                sortY: (sp.y + 1) * TS,
                draw: () => ctx.drawImage(bImg, 96, 64, 32, 32, sp.x * TS - camX - 8, sp.y * TS - camY - 12, 32, 32),
              });
            }
          }
        }
      }

      for (const h of mp.houses || []) {
        const key = BLDG_KEY_MAP[h.look];
        const bImgH = key ? getImage(key) : null;
        if (bImgH) {
          const hw = (h.w || 4) * TS;
          const hh = (h.h || 4) * TS;
          const bx = Math.round(h.x * TS + (hw - bImgH.width) / 2) - camX;
          const by = h.y * TS + hh - bImgH.height - camY;
          drawables.push({
            sortY: (h.y + (h.h || 4) - 1) * TS + 6,
            draw: () => {
              ctx.drawImage(bImgH, bx, by);
              if (clock.isNightLit() && h.look !== 'locomotive') {
                ctx.fillStyle = 'rgba(255, 210, 110, 0.42)';
                ctx.fillRect(bx + 18, by + Math.floor(bImgH.height * 0.48), 10, 10);
                if (bImgH.width >= 96) ctx.fillRect(bx + bImgH.width - 28, by + Math.floor(bImgH.height * 0.48), 10, 10);
              }
            },
          });
        }
      }

      for (const a of refreshActors(mp)) {
        const dirInfo = DIRS[a.dir || 'down'] || DIRS.down;
        const col = a.moving ? dirInfo[3] + ((a.walkTicks >> 3) & 3) : dirInfo[2];
        drawables.push({
          sortY: a.py + 15,
          draw: () => {
            const sx = Math.round(a.px - camX);
            const sy = Math.round(a.py - camY);
            ctx.fillStyle = 'rgba(0, 0, 0, 0.25)';
            ctx.fillRect(sx + 3, sy + 13, 10, 3);
            ctx.drawImage(getDuckSprite(a.look, col), sx, sy - 16);
            if (a.bubble) {
              const by = sy - 30 + Math.round(Math.sin(f * 0.18) * 1.5);
              ctx.drawImage(getHudIcon(a.bubble.iconIdx), sx, by);
            }
          },
        });
      }

      const partnerId = homeState(g).partner;
      if (partnerId && TOWNSFOLK[partnerId] && partnerTrail.length) {
        const p = partnerTrail[0];
        const pDir = DIRS[p.dir || 'down'] || DIRS.down;
        const pCol = moving ? pDir[3] + ((stepTicks >> 2) & 3) : pDir[2];
        drawables.push({
          sortY: p.y * TS + 15,
          draw: () => {
            const sx = p.x * TS - camX;
            const sy = p.y * TS - camY;
            ctx.fillStyle = 'rgba(0, 0, 0, 0.22)';
            ctx.fillRect(sx + 3, sy + 13, 10, 3);
            ctx.drawImage(getDuckSprite(TOWNSFOLK[partnerId].look, pCol), sx, sy - 16);
          },
        });
      }

      const myDir = DIRS[g.dir || 'down'] || DIRS.down;
      const myCol = moving ? myDir[3] + ((stepTicks >> 2) & 3) : myDir[2];
      const heldGift = session.heldGiftItem(g);
      drawables.push({
        sortY: pyWorld + 15,
        draw: () => {
          const sx = Math.round(pxWorld - camX);
          const sy = Math.round(pyWorld - camY);
          ctx.fillStyle = 'rgba(0, 0, 0, 0.28)';
          ctx.fillRect(sx + 3, sy + 13, 10, 3);
          ctx.drawImage(getDuckSprite(0, myCol), sx, sy - 16);
          if (playerBubble) {
            const by = sy - 30 + Math.round(Math.sin(f * 0.18) * 1.5);
            ctx.drawImage(getHudIcon(playerBubble.iconIdx), sx, by);
          } else if (heldGift) {
            const bob = moving ? ((stepTicks >> 2) % 2) : 0;
            ctx.drawImage(getHudIcon(heldGift.iconIdx), sx, sy - 29 + bob);
          }
        },
      });

      drawables.sort((a, b) => a.sortY - b.sortY);
      for (const d of drawables) d.draw();

      // =====================================================================
      // LAYER 4: AlwaysFront (Walk-Behind alpha=0.42 Canopies, Mine Arches, Sunbeams)
      // =====================================================================
      if (mp.id === 'route1' && propsImg) {
        for (const [tx, ty] of ROUTE1_TREES) {
          const behind = Math.abs((pxWorld + 8) - (tx * TS + 8)) < 18 && (pyWorld - ty * TS) >= -36 && (pyWorld - ty * TS) <= 2;
          ctx.globalAlpha = behind ? 0.42 : 1;
          ctx.drawImage(propsImg, 0, 0, 32, 28, tx * TS - camX - 8, (ty + 1) * TS - camY - 44, 32, 28);
        }
        ctx.globalAlpha = 1;
      }

      if (hasCliff && Array.isArray(mp.trees)) {
        for (const tr of mp.trees) {
          const xOff = tr.kind === 'oak' ? 48 : tr.kind === 'cycad' ? 96 : 0;
          const behind = Math.abs((pxWorld + 8) - (tr.x * TS + 8)) < 22 && (pyWorld - tr.y * TS) >= -44 && (pyWorld - tr.y * TS) <= 4;
          ctx.globalAlpha = behind ? 0.42 : 1;
          ctx.drawImage(cliffImg, xOff, 96, 48, 44, tr.x * TS - camX - 16, (tr.y + 1) * TS - camY - 64, 48, 44);
        }
        ctx.globalAlpha = 1;
      }

      if (Array.isArray(mp.furnishings)) {
        for (const fu of mp.furnishings) {
          if (fu.kind === 'mine_arch' && hasCliff) {
            ctx.drawImage(cliffImg, 64, 64, 32, 16, fu.x * TS - camX, fu.y * TS - camY - 16, 32, 16);
          } else if (fu.kind === 'sunbeam' && hasInt && clock.hour() >= 6 && clock.hour() < 18) {
            ctx.globalAlpha = 0.65;
            ctx.drawImage(intImg, 128, 0, 32, 48, fu.x * TS - camX, fu.y * TS - camY, 32, 48);
            ctx.globalAlpha = 1;
          }
        }
      }

      // Rising white steam particles in hotspring biome
      for (const st of steamPuffs) {
        const a = Math.max(0.08, Math.min(0.45, st.life / 48 * 0.45));
        ctx.fillStyle = `rgba(244, 252, 255, ${a.toFixed(2)})`;
        ctx.fillRect(Math.round(st.x - camX), Math.round(st.y - camY), st.r, st.r);
      }

      // Harvest magnet parabolic bounces flying toward player
      for (const hb of harvestBounces) {
        const t = hb.t / hb.dur;
        const txP = pxWorld + 8;
        const tyP = pyWorld - 6;
        const cx = hb.sx + (txP - hb.sx) * t;
        const cy = hb.sy + (tyP - hb.sy) * t - Math.sin(t * Math.PI) * 18;
        ctx.drawImage(getHudIcon(hb.iconIdx), Math.round(cx - camX - 8), Math.round(cy - camY - 8));
      }

      // =====================================================================
      // LAYER 5: Ambient, Season Tint, Radial Warm Light Halos & Particles
      // =====================================================================
      season.drawTint(ctx, mp.bg, session.dailyActive());
      if (mine) {
        ctx.fillStyle = 'rgba(14, 10, 22, 0.24)';
        ctx.fillRect(0, 0, W, H);
      }

      // Radial warm light sources (torches, fireplaces, lanterns, amber crystals, campfires)
      if (Array.isArray(mp.lights)) {
        for (const lt of mp.lights) {
          const lx = lt.x * TS + 8 - camX;
          const ly = lt.y * TS + 8 - camY;
          const flick = (lt.kind === 'torch' || lt.kind === 'fireplace') ? (1 + Math.sin(f * 0.16 + lt.x * 3 + lt.y * 5) * 0.08) : 1;
          const rad = (lt.r || (lt.kind === 'fireplace' ? 42 : lt.kind === 'amber' ? 28 : 34)) * flick;
          if (lt.kind === 'torch' && hasCliff) {
            ctx.drawImage(cliffImg, 96 + ((f >> 3) & 1) * 16, 64, 16, 16, lt.x * TS - camX, lt.y * TS - camY - 4, 16, 16);
          }
          if (lt.kind === 'amber') {
            drawRadialGlow(ctx, lx, ly, rad, 'rgba(255, 198, 72, 0.28)', 'rgba(240, 148, 40, 0.12)');
          } else {
            drawRadialGlow(ctx, lx, ly, rad, 'rgba(255, 206, 110, 0.34)', 'rgba(248, 142, 52, 0.14)');
          }
        }
      }
      if (mp.id === 'route1' && clock.isNightLit()) {
        for (const [lx, ly] of ROUTE1_LAMPS) {
          drawRadialGlow(ctx, lx * TS - camX + 8, ly * TS - camY - 12, 26, 'rgba(255, 220, 120, 0.30)', 'rgba(248, 176, 72, 0.10)');
        }
      }
      if (Array.isArray(mp.spots) && clock.isNightLit()) {
        for (const sp of mp.spots) {
          if (sp.kind === 'campfire') {
            const flick = 1 + Math.sin(f * 0.18 + sp.x) * 0.09;
            drawRadialGlow(ctx, sp.x * TS - camX + 8, sp.y * TS - camY + 4, 38 * flick, 'rgba(255, 194, 92, 0.36)', 'rgba(242, 118, 40, 0.14)');
          }
        }
      }

      // Biome ambient particles (falling leaves, pollen/fireflies, cave dust motes)
      for (const ap of ambientParticles) {
        const ax = Math.round(ap.x - camX);
        const ay = Math.round(ap.y - camY);
        if (ap.kind === 'firefly') {
          const glow = 0.45 + 0.45 * Math.sin(f * 0.15 + ap.phase);
          ctx.fillStyle = `rgba(218, 255, 112, ${glow.toFixed(2)})`;
          ctx.fillRect(ax, ay, 2, 2);
        } else if (ap.kind === 'leaf') {
          ctx.fillStyle = ap.col;
          ctx.fillRect(ax, ay, 2, 1);
        } else {
          ctx.fillStyle = 'rgba(255, 222, 140, 0.48)';
          ctx.fillRect(ax, ay, 1, 1);
        }
      }

      season.drawWeatherOverlay(ctx, mp.bg, session.dailyActive());

      // 6. Stardew Valley HUD (SafeArea + Portrait Adaptive)
      // 6a. Top-Left Menu / Map Buttons
      drawWoodPanel(ctx, hud.bagBtn[0], hud.bagBtn[1], hud.bagBtn[2], hud.bagBtn[3]);
      if (hud.isCompact) {
        drawTextCenter(ctx, '行囊', hud.bagBtn[0] + hud.bagBtn[2] / 2, hud.bagBtn[1] + 3, '#fff8ea');
      } else {
        ctx.drawImage(getHudIcon(23), 0, 0, 16, 16, hud.bagBtn[0] + 4, hud.bagBtn[1] + 4, 12, 12);
        drawText(ctx, '行囊', hud.bagBtn[0] + 17, hud.bagBtn[1] + 4, '#fff8ea');
      }

      drawWoodPanel(ctx, hud.mapBtn[0], hud.mapBtn[1], hud.mapBtn[2], hud.mapBtn[3]);
      drawTextCenter(ctx, '地图', hud.mapBtn[0] + hud.mapBtn[2] / 2, hud.mapBtn[1] + (hud.isCompact ? 3 : 4), '#fff8ea');

      // 6b. Top-Right Stardew Clock / Weather / Gold Card
      const hi = clock.hudInfo();
      drawWoodPanel(ctx, hud.clkX, hud.clkY, hud.clkW, hud.clkH);
      drawPaperPanel(ctx, hud.clkX + 3, hud.clkY + 3, hud.clkW - 6, hud.clkH - 6);
      drawText(ctx, `${hi.seasonName}${hi.d}日 周${hi.wdName}`, hud.clkX + 6, hud.clkY + 5, COL.ink);
      const wxIcon = hi.wx === 'rain' ? 13 : hi.wx === 'wind' ? 14 : hi.wx === 'snow' ? 15 : 12;
      ctx.drawImage(getHudIcon(wxIcon), 0, 0, 16, 16, hud.clkX + hud.clkW - 17, hud.clkY + 4, 12, 12);
      drawText(ctx, `${hi.clockText} ${hi.slotName}`, hud.clkX + 6, hud.clkY + 17, '#8b4c24');
      ctx.drawImage(getHudIcon(18), 0, 0, 16, 16, hud.clkX + 6, hud.clkY + (hud.isCompact ? 28 : 30), 12, 12);
      drawTextRight(ctx, `${g.money | 0} G`, hud.clkX + hud.clkW - 6, hud.clkY + (hud.isCompact ? 29 : 31), '#8b4c24');

      // Map transition scroll banner
      if (bannerTimer > 0 && bannerText) {
        const bw = Math.min(W - 20, measureText(bannerText) + 28);
        const slideOffset = bannerTimer > 100 ? -(bannerTimer - 100) : bannerTimer < 15 ? -(15 - bannerTimer) : 0;
        const bx = Math.floor((W - bw) / 2);
        const by = hud.clkY + hud.clkH + 6 + slideOffset;
        drawWoodPanel(ctx, bx, by, bw, 26);
        drawPaperPanel(ctx, bx + 2, by + 2, bw - 4, 22);
        drawTextCenter(ctx, bannerText, W / 2, by + 6, COL.ink);
      }

      if (scenes.top() === this) {
        // 6c. Bottom-Right Vertical Energy Bar
        const curE = session.energy();
        const eRatio = Math.max(0, Math.min(1, curE / (NUM.energy.max || 20)));
        drawWoodPanel(ctx, hud.enX, hud.enY, 12, hud.enH);
        const fillH = Math.round((hud.enH - 8) * eRatio);
        ctx.fillStyle = '#3a2214';
        ctx.fillRect(hud.enX + 4, hud.enY + 4, 4, hud.enH - 8);
        if (fillH > 0) {
          ctx.fillStyle = eRatio > 0.5 ? '#58c85a' : eRatio > 0.25 ? '#f0b838' : '#e04838';
          ctx.fillRect(hud.enX + 4, hud.enY + hud.enH - 4 - fillH, 4, fillH);
        }
        drawTextCenter(ctx, '精', hud.enX + 6, hud.enY - 12, '#fde6a2', '#241811');

        // 6d. Bottom-Centered 8-Slot Wooden Hotbar (8x1 Landscape OR 4x2 Portrait)
        const slots = session.hotbarSlots(g);
        const slotBg = getImage('slot');
        drawWoodPanel(ctx, hud.hbX - 4, hud.hbY - 4, hud.totalW + 8, hud.totalH + 8);
        for (let i = 0; i < slots.length; i++) {
          const sl = slots[i];
          const col = i % hud.cols;
          const row = Math.floor(i / hud.cols);
          const sx = hud.hbX + col * (hud.slotSize + hud.gap);
          const sy = hud.hbY + row * (hud.slotSize + hud.gap);
          const active = i === (g.hotbarIdx | 0);
          if (slotBg) ctx.drawImage(slotBg, sx, sy);
          else {
            ctx.fillStyle = '#8b5e38';
            ctx.fillRect(sx, sy, hud.slotSize, hud.slotSize);
          }
          ctx.drawImage(getHudIcon(sl.iconIdx), sx + 3, sy + 3);
          if (sl.id === 'can') {
            const wr = Math.max(0, Math.min(1, (g.water | 0) / 20));
            ctx.fillStyle = '#243a5a';
            ctx.fillRect(sx + 3, sy + hud.slotSize - 4, 16, 2);
            ctx.fillStyle = '#48b8f8';
            ctx.fillRect(sx + 3, sy + hud.slotSize - 4, Math.round(16 * wr), 2);
          } else if (sl.count != null) {
            drawTextRight(ctx, String(sl.count), sx + hud.slotSize - 2, sy + hud.slotSize - 10, '#fff8ea', '#241811');
          }
          drawText(ctx, String(i + 1), sx + 2, sy + 1, '#e7d6be', '#241811');
          if (active) {
            ctx.strokeStyle = '#ffd242';
            ctx.lineWidth = 2;
            ctx.strokeRect(sx + 0.5, sy + 0.5, hud.slotSize - 1, hud.slotSize - 1);
            ctx.lineWidth = 1;
          }
        }

        // 6e. Pickup Cards + Toast Banner
        const pkBaseY = hud.hbY - 26;
        for (let i = 0; i < pickups.length; i++) {
          const pk = pickups[i];
          const py = pkBaseY - (pickups.length - 1 - i) * 22;
          drawWoodPanel(ctx, 6, py, 96, 20);
          ctx.drawImage(getHudIcon(pk.iconIdx), 10, py + 2);
          drawText(ctx, `+${pk.qty} ${pk.name}`, 28, py + 4, '#fff8ea');
        }

        if (toastTimer > 0 && toastText) {
          const tw = Math.min(W - 16, 210);
          const tx = Math.floor((W - tw) / 2);
          const ty = hud.st + (hud.isCompact ? 54 : 28);
          drawWoodPanel(ctx, tx, ty, tw, 18);
          drawTextCenter(ctx, toastText.slice(0, 20), W / 2, ty + 3, '#fde6a2');
        }
      }
    },

    async update() {
      if (!g) return;
      if (toastTimer > 0) toastTimer--;
      if (bannerTimer > 0) bannerTimer--;
      if (shakeTimer > 0) shakeTimer--;
      if (playerBubble && --playerBubble.timer <= 0) playerBubble = null;
      for (let i = harvestBounces.length - 1; i >= 0; i--) {
        harvestBounces[i].t++;
        if (harvestBounces[i].t >= harvestBounces[i].dur) harvestBounces.splice(i, 1);
      }
      for (let i = pickups.length - 1; i >= 0; i--) {
        if (--pickups[i].timer <= 0) pickups.splice(i, 1);
      }

      const mp = currentMap();
      if (mp.biome === 'hotspring') {
        if (getFrame() % 8 === 0 && steamPuffs.length < 20) {
          const rx = 11 + Math.floor(Math.random() * 14);
          const ry = 5 + Math.floor(Math.random() * 6);
          if (tileAt(mp, rx, ry) === '~') {
            steamPuffs.push({
              x: (rx + Math.random()) * TS,
              y: (ry + Math.random()) * TS,
              r: 2 + Math.floor(Math.random() * 2),
              life: 48,
            });
          }
        }
      }
      for (let i = steamPuffs.length - 1; i >= 0; i--) {
        steamPuffs[i].y -= 0.25;
        steamPuffs[i].x += Math.sin(steamPuffs[i].life * 0.2) * 0.15;
        if (--steamPuffs[i].life <= 0) steamPuffs.splice(i, 1);
      }

      for (const k of [...grassSway.keys()]) {
        const t = grassSway.get(k) - 1;
        if (t <= 0) grassSway.delete(k);
        else grassSway.set(k, t);
      }
      const pCh = tileAt(mp, g.x, g.y);
      if ((pCh === '"' || pCh === 'u') && moving && !grassSway.has(`${g.x},${g.y}`)) {
        grassSway.set(`${g.x},${g.y}`, 26);
      }
      for (const a of refreshActors(mp)) {
        if (a.moving && tileAt(mp, a.tx, a.ty) === '"') grassSway.set(`${a.tx},${a.ty}`, 20);
      }

      const rows = mp.rows || [];
      const mw = rows[0] ? rows[0].length : 24;
      const mh = rows.length || 20;
      if (!isInteriorMap(mp) && getFrame() % 12 === 0 && ambientParticles.length < 16) {
        const mine = isMineMap(mp);
        const kind = (mp.biome === 'lake' && clock.isNightLit()) ? 'firefly' : (mine ? 'mote' : 'leaf');
        ambientParticles.push({
          x: Math.random() * mw * TS,
          y: Math.random() * mh * TS,
          vx: kind === 'leaf' ? (0.18 + Math.random() * 0.2) : (Math.random() - 0.5) * 0.18,
          vy: kind === 'leaf' ? (0.15 + Math.random() * 0.2) : (Math.random() - 0.5) * 0.15,
          phase: Math.random() * 6,
          col: mp.biome === 'canyon' ? '#d88c48' : '#7cb854',
          kind,
          life: 160,
        });
      }
      for (let i = ambientParticles.length - 1; i >= 0; i--) {
        const ap = ambientParticles[i];
        ap.x += ap.vx;
        ap.y += ap.vy;
        if (--ap.life <= 0) ambientParticles.splice(i, 1);
      }

      const paused = busy || scenes.top() !== this;
      const tickRes = clock.tick(16.667, paused);
      if (tickRes === 'passout' && !busy) {
        busy = true;
        try { await sleepAndTally(true); } finally { busy = false; }
        return;
      }

      // Passive hot spring healing when standing on hotspring spots
      if (!paused && mp.biome === 'hotspring') {
        const curSpot = spotAt(mp, g.x, g.y);
        const nearPool = curSpot && curSpot.kind === 'hotspring';
        if (nearPool) {
          if (++springTick % 55 === 0) {
            session.healParty(5);
            session.gainEnergy(2);
            playerBubble = { iconIdx: 21, timer: 50 };
            if (!springNotified) {
              springNotified = true;
              audio.playSfx('heal');
              showToast('泉雾暖身，精力与恐龙体力缓缓恢复！');
            }
          }
        } else {
          springTick = 0;
        }
      }

      refreshActors(mp);
      life.stepActors(mp, g, (x, y) => isSolidForNpc(mp, x, y), { x: g.x, y: g.y }, paused);

      if (busy) return;

      if (moving) {
        const speed = (input.held('run') || input.held('b') || session.hasGear('scooter')) ? 3 : 2;
        moving.px += speed;
        stepTicks++;
        if (moving.px >= TS) {
          const vec = DIRS[moving.dir];
          partnerTrail = [{ x: g.x, y: g.y, dir: moving.dir }];
          g.x += vec[0];
          g.y += vec[1];
          g.steps = (g.steps | 0) + 1;
          moving = null;
          busy = true;
          try {
            await onStepLanded();
            if (pendingTarget && !playerPath.length && Math.abs(pendingTarget.tx - g.x) + Math.abs(pendingTarget.ty - g.y) <= 1) {
              const tgt = pendingTarget;
              pendingTarget = null;
              const dx = tgt.tx - g.x;
              const dy = tgt.ty - g.y;
              if (dx !== 0 || dy !== 0) {
                g.dir = Math.abs(dx) >= Math.abs(dy) ? (dx > 0 ? 'right' : 'left') : (dy > 0 ? 'down' : 'up');
              }
              await interactTile(tgt.tx, tgt.ty);
            }
          } finally {
            busy = false;
          }
        }
        return;
      }

      // Hotbar switching (1~8 keys or mouse wheel)
      const slotK = input.slotPressed();
      if (slotK >= 0) {
        session.selectSlot(slotK, g);
        audio.playSfx('tick');
      } else if (pointer.wheel) {
        const delta = pointer.wheel > 0 ? 1 : -1;
        pointer.consume();
        session.selectSlot((g.hotbarIdx | 0) + delta, g);
        audio.playSfx('tick');
      }

      if (input.pressed('start')) {
        audio.playSfx('tick');
        busy = true;
        try { await menu.open(g, 0); } finally { busy = false; }
        return;
      }

      if (input.pressed('a')) {
        playerPath = [];
        pendingTarget = null;
        busy = true;
        try { await interactFacing(); } finally { busy = false; }
        return;
      }

      if (pointer.clicked) {
        await handleWorldClick();
        if (busy) return;
      }

      const keyDir = input.dir();
      if (keyDir) {
        playerPath = [];
        pendingTarget = null;
      }
      const nextDir = keyDir || (playerPath.length ? playerPath.shift() : null);
      if (nextDir) {
        g.dir = nextDir;
        const vec = DIRS[nextDir];
        const nx = g.x + vec[0];
        const ny = g.y + vec[1];
        const rows = mp.rows || [];
        const mh = rows.length;
        const mw = rows[0] ? rows[0].length : 0;

        if (mp.edges) {
          if (nx < 0 && mp.edges.left) {
            busy = true;
            try { await warpTo(mp.edges.left.to, mp.edges.left.x, mp.edges.left.y, 'left'); }
            finally { busy = false; }
            return;
          }
          if (nx >= mw && mp.edges.right) {
            busy = true;
            try { await warpTo(mp.edges.right.to, mp.edges.right.x, mp.edges.right.y, 'right'); }
            finally { busy = false; }
            return;
          }
          if (ny < 0 && mp.edges.up) {
            busy = true;
            try { await warpTo(mp.edges.up.to, mp.edges.up.x, mp.edges.up.y, 'up'); }
            finally { busy = false; }
            return;
          }
          if (ny >= mh && mp.edges.down) {
            busy = true;
            try { await warpTo(mp.edges.down.to, mp.edges.down.x, mp.edges.down.y, 'down'); }
            finally { busy = false; }
            return;
          }
        }

        if (!isBlocked(mp, nx, ny)) {
          moving = { dir: nextDir, px: 0 };
        } else {
          playerPath = [];
          pendingTarget = null;
        }
      }
    },
  };
}
