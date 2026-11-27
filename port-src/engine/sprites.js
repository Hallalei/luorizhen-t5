import { createCanvas } from './gfx.js';

export const SPRITE_MANIFEST = {
  ducks_main: 'ducks/ducks_sheet.png',
  ducks_ext: 'ducks/townsfolk_ext.png',
  portraits: 'ducks/portraits.png',
  dinos_early: 'dinos/dinos_early.png',
  dinos_wild: 'dinos/dinos_wild.png',
  dinos_legends: 'dinos/dinos_legends.png',
  tiles: 'tiles/tiles_sheet.png',
  sunset_town_bg: 'tiles/sunset_town_bg.png',
  props_sheet: 'tiles/props_sheet.png',
  grounds_64: 'tiles/grounds_64.png',
  biome_sheet: 'tiles/biome_sheet.png',
  autotile_sheet: 'tiles/autotile_sheet.png',
  cliffs_cave_sheet: 'tiles/cliffs_cave_sheet.png',
  interior_sheet: 'tiles/interior_sheet.png',
  ground_sand: 'tiles/ground_sand_64.png',
  ground_grass: 'tiles/ground_grass_64.png',
  tile_grass: 'tiles/tile_grass.png',
  tile_sand: 'tiles/tile_sand.png',
  tile_road: 'tiles/tile_road.png',
  facades: 'buildings/facades_sheet.png',
  store_4x2: 'buildings/store_4x2.png',
  b_station: 'buildings/station.png',
  b_post_front: 'buildings/post_front.png',
  b_store_front: 'buildings/store_front.png',
  b_tavern: 'buildings/tavern.png',
  b_sheriff: 'buildings/sheriff.png',
  b_stable: 'buildings/stable.png',
  b_ranch_house: 'buildings/ranch_house.png',
  b_barn: 'buildings/barn.png',
  b_deng_hut: 'buildings/deng_hut.png',
  b_locomotive: 'buildings/locomotive.png',
  badges: 'ui/badges.png',
  rubbings: 'ui/rubbings_9.png',
  items: 'ui/items.png',
  frames: 'ui/frames.png',
  nine_wood: 'ui/nine_wood.png',
  nine_paper: 'ui/nine_paper.png',
  slot: 'ui/slot.png',
  hud_icons: 'ui/hud_icons.png',
};

const images = new Map();
const cells = new Map();
const blankCache = new Map();
const blobCache = new Map();

function blank(w = 16, h = 16) {
  const k = w + 'x' + h;
  if (!blankCache.has(k)) blankCache.set(k, createCanvas(w, h));
  return blankCache.get(k);
}

function loadOne(key, url) {
  return new Promise((resolve) => {
    if (typeof Image === 'undefined') {
      resolve(null);
      return;
    }
    const img = new Image();
    img.onload = () => {
      images.set(key, img);
      resolve(img);
    };
    img.onerror = () => resolve(null);
    img.src = url;
  });
}

export async function loadSprites(imgBase = './img/', extra = null) {
  const list = Object.assign({}, SPRITE_MANIFEST, extra || {});
  const jobs = Object.keys(list).map((k) => loadOne(k, imgBase + list[k]));
  await Promise.all(jobs);
}

export function getImage(key) {
  return images.get(key) || null;
}

export function getCell(key, col, row, cw = 16, ch = 16) {
  const img = images.get(key);
  if (!img || !img.width || !img.height) return blank(cw, ch);
  const ck = `${key}:${col},${row},${cw},${ch}`;
  if (cells.has(ck)) return cells.get(ck);
  const sx = col * cw;
  const sy = row * ch;
  if (sx + cw > img.width || sy + ch > img.height) return blank(cw, ch);
  const c = createCanvas(cw, ch);
  const g = c.getContext('2d');
  g.imageSmoothingEnabled = false;
  g.drawImage(img, sx, sy, cw, ch, 0, 0, cw, ch);
  cells.set(ck, c);
  return c;
}

const DINO_CELL_MAP = {
  parasaur: ['dinos_early', 0, 0],
  spino: ['dinos_early', 1, 0],
  tapejara: ['dinos_early', 2, 0],
  protoceratops: ['dinos_early', 3, 0],
  maiasaura: ['dinos_early', 0, 1],
  baryonyx: ['dinos_early', 1, 1],
  edaphosaurus: ['dinos_early', 2, 1],
  anurognathus: ['dinos_early', 3, 1],
  minmi: ['dinos_early', 0, 2],
  psittacosaurus: ['dinos_early', 1, 2],
  plateosaurus: ['dinos_early', 2, 2],
  velociraptor: ['dinos_early', 3, 2],
  micropachy: ['dinos_early', 0, 3],
  coelophysis: ['dinos_early', 3, 2],
  microraptor: ['dinos_wild', 2, 2],
  amargasaurus: ['dinos_wild', 1, 2],
  oryctodromeus: ['dinos_wild', 2, 1],
  pterodaustro: ['dinos_wild', 3, 0],
  borealopelta: ['dinos_wild', 1, 1],
  stegoceras: ['dinos_wild', 3, 2],
  pachycephalosaurus: ['dinos_wild', 3, 2],
  brachiosaurus: ['dinos_wild', 0, 2],
  euoplocephalus: ['dinos_wild', 0, 1],
  dimorphodon: ['dinos_wild', 2, 0],
  beipiaosaurus: ['dinos_wild', 3, 1],
  shantungosaurus: ['dinos_legends', 0, 0],
  yutyrannus: ['dinos_legends', 1, 0],
  tyrannosaurus: ['dinos_legends', 2, 0],
  deinocheirus: ['dinos_legends', 0, 1],
  supersaurus: ['dinos_legends', 1, 1],
  dreadnoughtus: ['dinos_legends', 2, 1],
};

export function getDinoSprite(spId) {
  const [sheet, col, row] = DINO_CELL_MAP[spId] || ['dinos_early', 0, 0];
  return getCell(sheet, col, row, 64, 64);
}

const EXT_DUCK_ROW = { tiegui: 0, cangwei: 1, baiyan: 2 };
const TRAINER_LOOK_ROW = {
  ranger_a: ['ducks_main', 4],
  ranger_b: ['ducks_main', 9],
  ranger_c: ['ducks_main', 5],
  acolyte_a: ['ducks_main', 8],
  acolyte_b: ['ducks_main', 3],
  miner_a: ['ducks_ext', 0],
  sailor_a: ['ducks_main', 2],
};

export function getDuckSprite(look, col = 0) {
  if (typeof look === 'string') {
    if (look.startsWith('duck_ext:')) {
      const r = parseInt(look.slice(9), 10) || 0;
      return getCell('ducks_ext', col, r, 16, 32);
    }
    if (look.startsWith('ext:')) {
      const r = parseInt(look.slice(4), 10) || 0;
      return getCell('ducks_ext', col, r, 16, 32);
    }
    if (look in EXT_DUCK_ROW) {
      return getCell('ducks_ext', col, EXT_DUCK_ROW[look], 16, 32);
    }
    if (look in TRAINER_LOOK_ROW) {
      const [sheet, row] = TRAINER_LOOK_ROW[look];
      return getCell(sheet, col, row, 16, 32);
    }
    if (look.startsWith('duck:')) {
      const r = parseInt(look.slice(5), 10) || 0;
      if (r >= 10) return getCell('ducks_ext', col, r - 10, 16, 32);
      return getCell('ducks_main', col, r, 16, 32);
    }
    // Any other custom look string deterministically maps to a town duck row (1..9)
    let h = 0;
    for (let i = 0; i < look.length; i++) h = (h * 31 + look.charCodeAt(i)) | 0;
    return getCell('ducks_main', col, 1 + (Math.abs(h) % 9), 16, 32);
  }
  const row = typeof look === 'number' ? look : 0;
  return getCell('ducks_main', col, row, 16, 32);
}

export function getPortraitSprite(portraitRow = 0, exprCol = 0) {
  const img = images.get('portraits');
  if (img && img.width && img.height) {
    return getCell('portraits', exprCol, portraitRow, 48, 48);
  }
  return getDuckSprite(portraitRow, 0);
}

export function getHudIcon(idx = 0) {
  return getCell('hud_icons', idx | 0, 0, 16, 16);
}

function blobCol(v, h, d) {
  if (!v && !h) return 1;
  if (!v && h) return 2;
  if (v && !h) return 3;
  return d ? 0 : 4;
}

export function calcBlobMask(sameFn, x, y) {
  let m = 0;
  if (sameFn(x, y - 1)) m |= 1;
  if (sameFn(x + 1, y)) m |= 2;
  if (sameFn(x, y + 1)) m |= 4;
  if (sameFn(x - 1, y)) m |= 8;
  if (sameFn(x - 1, y - 1)) m |= 16;
  if (sameFn(x + 1, y - 1)) m |= 32;
  if (sameFn(x - 1, y + 1)) m |= 64;
  if (sameFn(x + 1, y + 1)) m |= 128;
  return m;
}

export function getBlobTile(sheetKey, yOff, mask8) {
  const img = images.get(sheetKey);
  if (!img || !img.width || !img.height) return null;
  const ck = `${sheetKey}:${yOff}:${mask8}`;
  if (blobCache.has(ck)) return blobCache.get(ck);
  const c = createCanvas(16, 16);
  const g = c.getContext('2d');
  g.imageSmoothingEnabled = false;
  const N = mask8 & 1;
  const E = mask8 & 2;
  const S = mask8 & 4;
  const W = mask8 & 8;
  const NW = mask8 & 16;
  const NE = mask8 & 32;
  const SW = mask8 & 64;
  const SE = mask8 & 128;
  const q = [
    [0, 0, blobCol(N, W, NW)],
    [8, 0, blobCol(N, E, NE)],
    [0, 8, blobCol(S, W, SW)],
    [8, 8, blobCol(S, E, SE)],
  ];
  for (let i = 0; i < 4; i++) {
    const qx = q[i][0];
    const qy = q[i][1];
    const col = q[i][2];
    g.drawImage(img, col * 16 + qx, yOff + qy, 8, 8, qx, qy, 8, 8);
  }
  blobCache.set(ck, c);
  return c;
}

export function drawBlobTile(ctx, sheetKey, yOff, sx, sy, sameFn, x, y) {
  const tile = getBlobTile(sheetKey, yOff, calcBlobMask(sameFn, x, y));
  if (!tile) return false;
  ctx.drawImage(tile, sx, sy);
  return true;
}
