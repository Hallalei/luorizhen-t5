#!/usr/bin/env node
// 把 port-src 里的地图数据导出成 C，写到 core/data/map_<id>.c。
// 一次性的翻译工具：导出后 C 文件进仓库、以后直接改 C，不再从 JS 重导。
// 用法：node tools/export-maps.mjs route1
import { writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const { MAPS, isSolidTile, SOLID_TILES } = await import(join(ROOT, 'port-src/data/maps/index.js'));
const { validateMaps } = await import(join(ROOT, 'port-src/data/maps/schema.js'));
const tf = await import(join(ROOT, 'port-src/data/townsfolk/index.js'));
const TOWNSFOLK = tf.TOWNSFOLK || tf.default;

// overworld.js 的 BLDG_KEY_MAP + sprites.js 的 SPRITE_MANIFEST，合起来就是 look → 图
const HOUSE_IMG = {
  station: 'img_buildings_station', post_front: 'img_buildings_post_front',
  store_front: 'img_buildings_store_front', tavern: 'img_buildings_tavern',
  sheriff: 'img_buildings_sheriff', stable: 'img_buildings_stable',
  ranch_house: 'img_buildings_ranch_house', barn: 'img_buildings_barn',
  deng_hut: 'img_buildings_deng_hut', locomotive: 'img_buildings_locomotive',
};
const BG_IMG = { sunset_town_bg: 'img_tiles_sunset_town_bg' };
const TREE_KIND = { pine: 0, oak: 1, cycad: 2 };
const DIR = { down: 0, left: 1, right: 2, up: 3 };
// overworld.js 里写死给 route1 的两样（ROUTE1_TREES、ROUTE1_LAMPS）
const EXTRA = {
  route1: {
    propTrees: [[1, 16], [17, 23], [22, 23], [39, 14], [39, 17]],
    lamps: [[8, 8], [17, 8], [21, 8], [32, 8], [18, 15], [31, 15]],
  },
  // 酒窖原版的出口去镇公所合院（tower），合院还没搬：改成直接回主街酒馆门廊前。
  // 出口也从墙上的 (2,1) 挪到画着门的 (3,1)。
  b1: {
    portals: [{ x: 3, y: 1, to: 'route1', tx: 27, ty: 8, dir: 'down' }],
    solidExtra: 'tvyJ', // 吧台、柜台、牌桌凳：原版能穿过去，这里挡路
  },
};
// overworld.js 的 FURNISHING_INT / WALL_DECOR_INT：interior_sheet 上的位置 [x, y, w, h]
const FURNISHING_INT = {
  bar: [96, 48, 48, 32], bottle_shelf: [144, 48, 48, 32], card_table: [0, 96, 32, 32],
  fireplace: [32, 96, 32, 40], specimen: [64, 96, 32, 32], bookshelf: [96, 96, 32, 32],
  shelf: [128, 96, 32, 32], desk: [160, 96, 32, 28], plant: [0, 136, 16, 24],
  stool: [16, 136, 16, 24], barrels: [32, 136, 24, 24], lab_bench: [64, 136, 32, 24], screen: [96, 136, 32, 24],
};
const WALL_DECOR_INT = { window: [96, 0, 32, 32], painting: [160, 0, 16, 16], wanted: [176, 0, 16, 16], fossil_wall: [160, 16, 32, 16] };
const LIGHT_KIND = { lamp: 0, torch: 1, fireplace: 2, amber: 3 };
// overworld.js 里室内地板、北墙在 interior_sheet 的哪一列
const FLOOR_X = { wood: 0, stone: 32, lab: 64 };
const WALL_X = { tavern: 32, lab: 64, stone: 64 };

const { DOORS } = await import(join(ROOT, 'port-src/systems/life.js')).catch(() => ({ DOORS: null }));
const cstr = (s) => JSON.stringify(s);
const SLOT = (h) => (h < 9 ? 'early' : h < 12 ? 'am' : h < 14 ? 'lunch' : h < 17 ? 'pm' : h < 19 ? 'dusk' : 'night');
// 预设的一天：周一、晴天。06 点到 25 点每个整点问一次镇民在哪
const HOURS = 20, H0 = 6;
function whereAt(npc, h) {
  if (npc.life && typeof npc.life.sched === 'function') {
    const r = npc.life.sched({ day: 1, slot: SLOT(h), hour: h, minute: 0, wx: 'sun', d: 1, season: 0, g: { flags: {}, badges: [] } });
    if (Array.isArray(r)) return r;
  }
  return Array.isArray(npc.at) ? npc.at : null;
}
// 从 from 去 to，第一步该走哪个出入口通往的地图
function firstHop(from, to) {
  const q = [[from]], seen = new Set([from]);
  while (q.length) {
    const path = q.shift();
    for (const nx of DOORS[path[path.length - 1]] || []) {
      if (nx === to) return [...path, nx][1];
      if (!seen.has(nx)) { seen.add(nx); q.push([...path, nx]); }
    }
  }
  return null;
} // 中文照原样写进 UTF-8 源文件

// 照 engine/sprites.js 的 getDuckSprite：0–9 是 ducks_sheet 的行，10 起是 townsfolk_ext 的行
const LOOK_ROW = { ranger_a: 4, ranger_b: 9, ranger_c: 5, acolyte_a: 8, acolyte_b: 3, miner_a: 10, sailor_a: 2, tiegui: 10, cangwei: 11, baiyan: 12 };
function duckRow(look) {
  let m;
  if ((m = /^(?:duck_ext|ext):(\d+)$/.exec(look))) return 10 + Number(m[1]);
  if (look in LOOK_ROW) return LOOK_ROW[look];
  if ((m = /^duck:(\d+)$/.exec(look))) return Number(m[1]);
  if (typeof look !== 'string') throw new Error(`还不认得造型 ${look}`);
  let h = 0; // 别的造型名按字符串哈希落到 1–9 行
  for (let i = 0; i < look.length; i++) h = (h * 31 + look.charCodeAt(i)) | 0;
  return 1 + (Math.abs(h) % 9);
}

// 地形、地边、背景色板：照 overworld.js 的 isInteriorMap / isMineMap / BIOME_PRESETS
const BIOME = ['town', 'courtyard', 'cellar', 'hotspring', 'mine', 'forest', 'lake', 'canyon', 'gym_thunder',
  'gym_redrock', 'harbor', 'beach', 'hall', 'gym_wind', 'rift', 'lava', 'crater', 'echo'];
const BORDER = ['forest', 'canyon', 'ocean', 'rift', 'interior'];
const BGPAL = ['lawn', 'office', 'gym1', 'gym2', 'beach', 'stage', 'factory', 'lab', 'expo'];
const SPOT_KIND = { ore: 0, fossil: 1, tablet: 2, shrine: 3, clue: 4, campfire: 5, hotspring: 6, bridge: 7, pier: 8 };
const C = (name) => `DF_${name.toUpperCase()}`;
const hex = (c) => { const m = /^#(..)(..)(..)$/.exec(c); return `DF_RGB(0x${m[1]}, 0x${m[2]}, 0x${m[3]})`; };

function exportMap(id) {
  const mp = MAPS[id];
  if (!mp) throw new Error(`没有地图 ${id}`);
  const h = mp.rows.length, w = mp.rows[0].length;
  const ex = EXTRA[id] || {};
  const L = [];
  L.push(`/* 地图 ${id}「${mp.name}」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */`);
  L.push('#include "df_map.h"', '#include "assets.h"', '');
  L.push(`static const char ROWS[${h}][${w + 1}] = {`);
  for (const r of mp.rows) L.push(`    ${cstr(r)},`);
  L.push('};', '');
  // 挡路表：照 overworld.js 的 isBlocked（% 菜地和 u 能走）
  L.push(`static const uint8_t SOLID[${h}][${w}] = {`);
  for (const r of mp.rows) {
    const extra = ex.solidExtra || '';
    L.push('    {' + [...r].map((c) => (c === '%' || c === 'u' ? 0 : isSolidTile(c) || c === 'X' || extra.includes(c) ? 1 : 0)).join(',') + '},');
  }
  L.push('};', '');

  const arr = (name, type, items, fmt) => {
    if (!items.length) return `#define ${name} NULL\n`;
    return `static const ${type} ${name}[] = {\n${items.map((it) => '    ' + fmt(it) + ',').join('\n')}\n};\n`;
  };
  // 原版 BLDG_KEY_MAP 里没有的造型（qbl、czf）不画，这里也跳过
  const houses = (mp.houses || []).filter((hs) => HOUSE_IMG[hs.look]);
  L.push(arr('HOUSES', 'df_house', houses, (hs) => `{${hs.x}, ${hs.y}, ${hs.w || 4}, ${hs.h || 4}, &${HOUSE_IMG[hs.look]}}`));
  L.push(arr('TREES', 'df_tree', mp.trees || [], (t) => `{${t.x}, ${t.y}, ${TREE_KIND[t.kind]}}`));
  L.push(arr('PROP_TREES', 'df_xy', ex.propTrees || [], ([x, y]) => `{${x}, ${y}}`));
  L.push(arr('LAMPS', 'df_xy', ex.lamps || [], ([x, y]) => `{${x}, ${y}}`));
  // 镇民：地图上写死的，加上钟点表里会来这张图的
  const ids = [];
  for (const n of mp.npcs || []) ids.push(n.id);
  for (const id of Object.keys(TOWNSFOLK)) {
    const tf = TOWNSFOLK[id];
    if (tf.trainerOnly || ids.includes(id)) continue;
    for (let h = H0; h < H0 + HOURS; h++) { const r = whereAt(tf, h); if (r && r[0] === mp.id) { ids.push(id); break; } }
  }
  const portals = ex.portals || [...(mp.warps || []), ...(mp.doors || [])];
  const dests = [...new Set(portals.map((p) => p.to))];
  const npcs = ids.map((id) => {
    const tf = TOWNSFOLK[id];
    const st = (mp.npcs || []).find((n) => n.id === id);
    const plan = [];
    for (let h = H0; h < H0 + HOURS; h++) {
      const r = tf ? whereAt(tf, h) : null;
      if (r && r[0] === mp.id) plan.push(`{${r[1]}, ${r[2]}, ${DIR[r[3] || 'down']}, NULL}`);
      else if (!r && st) plan.push(`{${st.x}, ${st.y}, ${DIR[st.dir || 'down']}, NULL}`);
      else {
        let hop = r ? firstHop(mp.id, r[0]) : null;
        if (hop && !dests.includes(hop) && dests.length === 1) hop = dests[0]; /* 出口改过线的图 */
        if (!hop) throw new Error(`${id} ${h} 点去 ${r && r[0]}，找不到从 ${mp.id} 出去的路`);
        plan.push(`{0, 0, 0, ${cstr(hop)}}`);
      }
    }
    const look = tf ? tf.look : st.look;
    if (!tf && !st.look) throw new Error(`${mp.id} 的 ${id} 没有造型`);
    const patrol = tf ? (tf.patrol != null ? tf.patrol : 2) : 0;
    // 出现条件只有「某标记位没立 / 某星章没拿」两种；星章记成标记位 badge_<id>
    const nf = st && st.showIf && st.showIf.not;
    const hide = nf ? (nf.flag || (nf.badge && 'badge_' + nf.badge)) : null;
    if (st && st.showIf && !hide) throw new Error(`${id} 的 showIf 只认 {not:{flag|badge}}`);
    const name = tf ? tf.name : st.name || null;
    const s = (v) => (v ? cstr(v) : 'NULL');
    return `{${cstr(id)}, ${duckRow(look)}, ${patrol}, {\n        ${plan.join(', ')}},\n        ${s(tf ? null : name)}, ${s(st && st.talk)}, ${s(st && st.trainer)}, ${(st && st.sight) || 0}, ${s(hide)}}`;
  });
  L.push(`/* 镇民一天的去处：${H0} 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */`);
  L.push(arr('NPCS', 'df_npc', npcs, (x) => x));
  L.push(arr('PORTALS', 'df_portal', portals, (p) => `{${p.x}, ${p.y}, ${cstr(p.to)}, ${p.tx}, ${p.ty}, ${DIR[p.dir || 'down']}}`));
  const zones = mp.zones || [];
  L.push(arr('ZONES', 'df_zone', zones, (z) => `{${z.x0}, ${z.y0}, ${z.x1}, ${z.y1}, ${cstr(z.name)}}`));

  // 摆设：室内家具、挂墙上的、窗口的光，野外的帐篷、空心木、矿洞拱门
  const furn = [];
  for (const fu of mp.furnishings || []) {
    if (fu.kind === 'sunbeam') furn.push(`{${fu.x}, ${fu.y}, 2, 128, 0, 32, 48}`);
    else if (WALL_DECOR_INT[fu.kind]) furn.push(`{${fu.x}, ${fu.y}, 1, ${WALL_DECOR_INT[fu.kind].join(', ')}}`);
    else if (FURNISHING_INT[fu.kind]) furn.push(`{${fu.x}, ${fu.y}, 0, ${FURNISHING_INT[fu.kind].join(', ')}}`);
    else if (fu.kind === 'tent') furn.push(`{${fu.x}, ${fu.y}, 3, 144, 96, 48, 36}`);
    else if (fu.kind === 'hollow_log') furn.push(`{${fu.x}, ${fu.y}, 4, 144, 132, 48, 28}`);
    else if (fu.kind === 'mine_arch') furn.push(`{${fu.x}, ${fu.y}, 5, 64, 80, 32, 16}`);
    else throw new Error(`家具 ${fu.kind} 没对上图`);
  }
  L.push(arr('FURN', 'df_furn', furn, (x) => x));
  const lights = (mp.lights || []).map((lt) => {
    if (!(lt.kind in LIGHT_KIND)) throw new Error(`光源 ${lt.kind} 不认得`);
    const r = lt.r || (lt.kind === 'fireplace' ? 42 : lt.kind === 'amber' ? 28 : 34);
    return `{${lt.x}, ${lt.y}, ${LIGHT_KIND[lt.kind]}, ${r}}`;
  });
  L.push(arr('LIGHTS', 'df_light', lights, (x) => x));
  const cliffs = (mp.cliffs || []).map((c) => `{${c.x}, ${c.y}, ${c.w || 1}, ${c.kind === 'canyon' ? 1 : 0}, ${c.stairX != null ? c.stairX : 255}}`);
  L.push(arr('CLIFFS', 'df_cliff', cliffs, (x) => x));
  const bridges = (mp.bridges || []).map((b) => `{${b.x}, ${b.y}, ${b.w || 2}, ${b.h || 2}, ${b.dir === 'v' ? 1 : 0}}`);
  L.push(arr('BRIDGES', 'df_bridge', bridges, (x) => x));
  const spots = (mp.spots || []).map((s) => {
    if (!(s.kind in SPOT_KIND)) throw new Error(`地点 ${s.kind} 不认得`);
    return `{${s.x}, ${s.y}, ${SPOT_KIND[s.kind]}}`;
  });
  L.push(arr('SPOTS', 'df_spot', spots, (x) => x));

  const interior = mp.borderBiome === 'interior' || ['b1', 'gym1', 'hk_hall', 'sz_lab'].includes(id);
  const mine = mp.biome === 'mine' || id === 'mine1' || id === 'sz_mold';
  // 室内地板、北墙：照 overworld.js draw() 里 floorType / wallType 的算法
  const floorX = mp.floorStyle === 'lab' ? 64 : mp.floorStyle === 'stone' ? 32 : mp.floorStyle === 'wood' ? 0
    : id === 'sz_lab' ? 64 : ['gym1', 'hk_hall', 'hk_gym', 'sz_hall'].includes(id) ? 32 : 0;
  const wallX = mp.northWall === 'tavern' ? 32 : (mp.northWall === 'lab' || mp.northWall === 'stone') ? 64
    : id === 'b1' ? 32 : ['sz_lab', 'gym1', 'hk_hall', 'hk_gym', 'sz_hall'].includes(id) ? 64 : 0;
  if (!BIOME.includes(mp.biome) || !BORDER.includes(mp.borderBiome) || !BGPAL.includes(mp.bg)) throw new Error(`${id} 地形 ${mp.biome}/${mp.borderBiome}/${mp.bg} 不认得`);
  const enc = !!mp.encounters;
  const bg = mp.bgImage ? `&${BG_IMG[mp.bgImage]}` : 'NULL';
  if (mp.bgImage && !BG_IMG[mp.bgImage]) throw new Error(`底图 ${mp.bgImage} 没对上图`);
  const n = (a) => a.length;
  L.push(`const df_map MAP_${id.toUpperCase()} = {`);
  L.push(`    ${cstr(id)}, ${cstr(mp.name)}, ${w}, ${h},`);
  L.push(`    &ROWS[0][0], &SOLID[0][0], ${bg},`);
  L.push(`    HOUSES, ${n(houses)}, TREES, ${n(mp.trees || [])}, PROP_TREES, ${n(ex.propTrees || [])},`);
  L.push(`    LAMPS, ${n(ex.lamps || [])}, NPCS, ${npcs.length}, PORTALS, ${n(portals)}, ZONES, ${n(zones)},`);
  L.push(`    ${interior ? 1 : 0}, ${floorX}, ${wallX}, FURN, ${furn.length}, LIGHTS, ${lights.length},`);
  L.push(`    ${C('bio_' + mp.biome)}, ${C('border_' + mp.borderBiome)}, ${C('pal_' + mp.bg)}, ${mine ? 1 : 0}, ${hex(mp.void)}, ${enc ? 1 : 0},`);
  L.push(`    CLIFFS, ${cliffs.length}, BRIDGES, ${bridges.length}, SPOTS, ${spots.length}, ${mp.mineGate ? `{${mp.mineGate.x}, ${mp.mineGate.y}}` : '{255, 255}'},`);
  L.push('};');
  const out = join(ROOT, 'core/data', `map_${id}.c`);
  writeFileSync(out, L.join('\n') + '\n');
  console.log(`写出 ${out}（${w}×${h}，镇民 ${npcs.length}，出入口 ${n(portals)}，遇敌 ${enc ? '有' : '无'}）`);
}

const v = validateMaps(MAPS, SOLID_TILES);
if (!v.ok) console.warn('原版地图校验有问题：\n  ' + v.errors.join('\n  '));
let ids = process.argv.slice(2);
const force = ids.includes('--force');
ids = ids.filter((x) => x !== '--force');
if (ids[0] === '--all') ids = Object.keys(MAPS).filter((x) => x !== 'route1' && x !== 'b1');
if (!ids.length) { console.error('用法：node tools/export-maps.mjs <地图 id>… | --all（不含手改过的 route1、b1）'); process.exit(2); }
for (const id of ids) {
  if ((id === 'route1' || id === 'b1') && !force) { console.error(`${id} 的 C 文件手改过，重导会冲掉；真要重导加 --force`); process.exit(2); }
  exportMap(id);
}
