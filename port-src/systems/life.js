import { pick, clamp } from '../engine/util.js';
import { TS } from '../engine/core.js';
import { audio } from '../engine/audio.js';
import { sayDialog, choiceMenu, registerSpeakerResolver } from '../engine/ui.js';
import { BADGES, NUM } from '../data/config.js';
import { ITEMS } from '../data/items.js';
import { TOWNSFOLK } from '../data/townsfolk/index.js';
import { getGame, homeState, onNewDay, session, showToast } from './session.js';
import { clock, season } from './clock.js';

export const LV_NAMES = ['面生', '熟脸', '熟人', '搭档'];

const PORTRAIT_ROW_FALLBACK = {
  maisui: 1, jiutong: 2, laojiang: 3, atuo: 4, xiaoman: 5,
  mianshen: 6, shitou: 7, laodeng: 8, chengtuo: 9,
  tiegui: 10, cangwei: 11, baiyan: 12,
};

export const DOORS = {
  route1: ['tower', 'b1', 'backhill', 'westwood', 'reedlake', 'wild1', 'hk_street', 'sz_street'],
  tower: ['route1'],
  b1: ['route1'],
  backhill: ['route1', 'mine1'],
  mine1: ['backhill'],
  westwood: ['route1'],
  reedlake: ['route1'],
  wild1: ['route1', 'gym1', 'route2'],
  gym1: ['wild1'],
  route2: ['wild1', 'gym2'],
  gym2: ['route2'],
  hk_street: ['route1', 'hk_beach', 'hk_hall'],
  hk_beach: ['hk_street', 'hk_gym'],
  hk_gym: ['hk_beach'],
  hk_hall: ['hk_street'],
  sz_street: ['route1', 'sz_market'],
  sz_market: ['sz_street', 'sz_mold', 'sz_lab', 'sz_hall'],
  sz_mold: ['sz_market'],
  sz_lab: ['sz_market'],
  sz_hall: ['sz_market'],
};

export function routeBetween(fromMap, toMap) {
  if (fromMap === toMap) return [fromMap];
  const q = [[fromMap]];
  const seen = new Set([fromMap]);
  while (q.length) {
    const path = q.shift();
    const cur = path[path.length - 1];
    for (const nxt of DOORS[cur] || []) {
      if (nxt === toMap) return [...path, nxt];
      if (!seen.has(nxt)) {
        seen.add(nxt);
        q.push([...path, nxt]);
      }
    }
  }
  return [];
}

export function lvOf(aff) {
  const th = NUM.bond || [2, 5, 9];
  if (aff >= th[2]) return 3;
  if (aff >= th[1]) return 2;
  if (aff >= th[0]) return 1;
  return 0;
}

export function affToHearts(aff) {
  return clamp(Math.round(((aff | 0) / 12) * 10), 0, 10);
}

export function affOf(g, id) {
  return (homeState(g).aff && homeState(g).aff[id]) | 0;
}

export function npcLv(g, id) {
  return lvOf(affOf(g, id));
}

export function addAff(g, id, delta) {
  const h = homeState(g);
  if (!h.aff) h.aff = {};
  const prev = h.aff[id] | 0;
  const next = clamp(prev + delta, 0, 12);
  h.aff[id] = next;
  const prevLv = lvOf(prev);
  const nextLv = lvOf(next);
  if (nextLv > prevLv) {
    const npc = TOWNSFOLK[id];
    if (npc) showToast(`与 ${npc.name} 的交情升到「${LV_NAMES[nextLv]}」`);
  }
  return next;
}

export function resolveSpeaker(nameOrId, g = getGame()) {
  if (!nameOrId) return null;
  let npc = TOWNSFOLK[nameOrId];
  if (!npc) {
    for (const k in TOWNSFOLK) {
      if (TOWNSFOLK[k] && TOWNSFOLK[k].name === nameOrId) {
        npc = TOWNSFOLK[k];
        break;
      }
    }
  }
  if (!npc) return null;
  const aff = g ? affOf(g, npc.id) : 0;
  const row = npc.portraitRow != null ? npc.portraitRow : PORTRAIT_ROW_FALLBACK[npc.id];
  return {
    id: npc.id,
    name: npc.name,
    portraitRow: row != null ? row : null,
    hearts: g ? affToHearts(aff) : 0,
    expr: 0,
  };
}

registerSpeakerResolver((name) => resolveSpeaker(name, getGame()));

export function rosterIds() {
  return Object.keys(TOWNSFOLK).filter((id) => TOWNSFOLK[id] && TOWNSFOLK[id].life);
}

export function where(npc, g = getGame()) {
  if (!npc) return null;
  if (npc.life && typeof npc.life.sched === 'function') {
    const now = season.now();
    const ctx = {
      day: clock.weekday(),
      slot: clock.slot(),
      hour: clock.hour(),
      minute: clock.minute(),
      wx: now.wx,
      d: clock.day(),
      season: now.s,
      g,
    };
    const res = npc.life.sched(ctx);
    if (Array.isArray(res) && res.length >= 3) {
      return [res[0], res[1], res[2], res[3] || 'down', res[4] || 'work'];
    }
  }
  if (Array.isArray(npc.at)) {
    return [npc.at[0], npc.at[1], npc.at[2], npc.at[3] || 'down', 'work'];
  }
  return null;
}

export function atMap(mapId, g = getGame()) {
  const list = [];
  for (const id of Object.keys(TOWNSFOLK)) {
    const npc = TOWNSFOLK[id];
    if (!npc || npc.trainerOnly) continue;
    const pos = where(npc, g);
    if (pos && pos[0] === mapId) {
      list.push({ npc, map: pos[0], x: pos[1], y: pos[2], dir: pos[3], act: pos[4] });
    }
  }
  return list;
}

// =========================================================================
// 实时连续寻路与踱步 NPC 驱动（消灭木头人）
// =========================================================================

const DIRS_VEC = {
  down: [0, 1],
  left: [-1, 0],
  right: [1, 0],
  up: [0, -1],
};

let activeMapId = '';
let actorMap = new Map(); // id -> actor

function findTilePath(mp, sx, sy, gx, gy, isSolidFn, maxNodes = 450) {
  if (sx === gx && sy === gy) return [];
  const rows = mp.rows || [];
  const h = rows.length;
  const w = rows[0] ? rows[0].length : 0;
  const q = [[sx, sy]];
  const parent = new Map();
  const key = (x, y) => `${x},${y}`;
  parent.set(key(sx, sy), null);

  let found = false;
  let head = 0;
  while (head < q.length && parent.size < maxNodes) {
    const [cx, cy] = q[head++];
    for (const [dx, dy] of [[0, 1], [1, 0], [-1, 0], [0, -1]]) {
      const nx = cx + dx;
      const ny = cy + dy;
      if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
      const nk = key(nx, ny);
      if (parent.has(nk)) continue;
      if (!(nx === gx && ny === gy) && isSolidFn(nx, ny)) continue;
      parent.set(nk, [cx, cy]);
      if (nx === gx && ny === gy) {
        found = true;
        break;
      }
      q.push([nx, ny]);
    }
    if (found) break;
  }
  if (!found) return null;
  const path = [];
  let cur = [gx, gy];
  while (cur && !(cur[0] === sx && cur[1] === sy)) {
    path.push({ x: cur[0], y: cur[1] });
    cur = parent.get(key(cur[0], cur[1]));
  }
  path.reverse();
  return path;
}

export function resetActors(mapId = '') {
  activeMapId = mapId;
  actorMap.clear();
}

export function triggerBubble(npcId, iconIdx = 21, frames = 90) {
  const a = actorMap.get(npcId);
  if (a) a.bubble = { iconIdx, timer: frames };
}

export function faceActorToward(npcId, px, py) {
  const a = actorMap.get(npcId);
  if (!a) return;
  const dx = px - a.tx;
  const dy = py - a.ty;
  if (Math.abs(dx) >= Math.abs(dy)) a.dir = dx >= 0 ? 'right' : 'left';
  else a.dir = dy >= 0 ? 'down' : 'up';
}

export function syncActors(mp, g = getGame(), staticNpcs = []) {
  if (!mp) return [];
  if (activeMapId !== mp.id) {
    activeMapId = mp.id;
    actorMap.clear();
  }
  const desired = new Map();

  for (const n of staticNpcs) {
    if (!n.id) continue;
    desired.set(n.id, {
      id: n.id,
      name: n.name || (TOWNSFOLK[n.id]?.name) || n.id,
      look: n.look || (TOWNSFOLK[n.id]?.look) || 'duck:1',
      x: n.x,
      y: n.y,
      dir: n.dir || 'down',
      talk: n.talk || null,
      trainer: n.trainer || null,
      sight: n.sight || 0,
      patrol: n.patrol != null ? n.patrol : (TOWNSFOLK[n.id]?.patrol ?? (n.trainer ? 0 : 2)),
      act: 'stand',
    });
  }

  for (const s of atMap(mp.id, g)) {
    if (desired.has(s.npc.id)) {
      const ex = desired.get(s.npc.id);
      if (g && g.flags && g.flags.got_starter && !ex.trainer) {
        ex.x = s.x;
        ex.y = s.y;
        ex.dir = s.dir;
        ex.act = s.act;
      }
      continue;
    }
    desired.set(s.npc.id, {
      id: s.npc.id,
      name: s.npc.name,
      look: s.npc.look || 'duck:1',
      x: s.x,
      y: s.y,
      dir: s.dir || 'down',
      talk: `${mp.id}.${s.npc.id}`,
      trainer: null,
      sight: 0,
      patrol: s.npc.patrol != null ? s.npc.patrol : 2,
      act: s.act || 'work',
    });
  }

  for (const key of [...actorMap.keys()]) {
    if (!desired.has(key)) actorMap.delete(key);
  }

  for (const [id, d] of desired.entries()) {
    let a = actorMap.get(id);
    if (!a) {
      a = {
        id,
        name: d.name,
        look: d.look,
        tx: d.x,
        ty: d.y,
        px: d.x * TS,
        py: d.y * TS,
        anchorX: d.x,
        anchorY: d.y,
        anchorDir: d.dir,
        dir: d.dir,
        targetX: d.x,
        targetY: d.y,
        moving: false,
        walkTicks: 0,
        path: [],
        wanderTimer: 20 + ((id.charCodeAt(0) * 29) % 70),
        bubbleTimer: 40 + ((id.charCodeAt(0) * 41) % 110),
        bubble: null,
        talk: d.talk,
        trainer: d.trainer,
        sight: d.sight,
        patrol: d.patrol,
        act: d.act,
      };
      actorMap.set(id, a);
    } else {
      a.talk = d.talk;
      a.trainer = d.trainer;
      a.sight = d.sight;
      a.patrol = d.patrol;
      a.act = d.act;
      if (a.anchorX !== d.x || a.anchorY !== d.y) {
        a.anchorX = d.x;
        a.anchorY = d.y;
        a.anchorDir = d.dir;
        a.needRoute = true;
      }
    }
  }
  return [...actorMap.values()];
}

export function stepActors(mp, g, isSolidFn, playerPos, paused = false) {
  if (!mp || paused) return;
  const rows = mp.rows || [];
  const mh = rows.length;
  const mw = rows[0] ? rows[0].length : 0;

  const occupiedByOther = (x, y, selfId) => {
    if (playerPos && playerPos.x === x && playerPos.y === y) return true;
    for (const [oid, oa] of actorMap.entries()) {
      if (oid === selfId) continue;
      if ((oa.tx === x && oa.ty === y) || (oa.targetX === x && oa.targetY === y)) return true;
    }
    return false;
  };

  for (const a of actorMap.values()) {
    if (a.bubble) {
      if (--a.bubble.timer <= 0) a.bubble = null;
    } else if (a.patrol > 0 && --a.bubbleTimer <= 0) {
      a.bubbleTimer = 260 + Math.floor(Math.random() * 320);
      const icons = [19, 20, 21];
      a.bubble = { iconIdx: icons[Math.floor(Math.random() * icons.length)], timer: 85 };
    }

    if (a.needRoute) {
      a.needRoute = false;
      const path = findTilePath(mp, a.tx, a.ty, a.anchorX, a.anchorY, isSolidFn, 500);
      a.path = path || [];
    }

    if (a.moving) {
      const speed = 0.65;
      const gx = a.targetX * TS;
      const gy = a.targetY * TS;
      const dx = gx - a.px;
      const dy = gy - a.py;
      const dist = Math.hypot(dx, dy);
      a.walkTicks++;
      if (dist <= speed) {
        a.px = gx;
        a.py = gy;
        a.tx = a.targetX;
        a.ty = a.targetY;
        a.moving = false;
      } else {
        a.px += (dx / dist) * speed;
        a.py += (dy / dist) * speed;
      }
      continue;
    }

    // Pause and face player if adjacent
    if (playerPos && Math.abs(playerPos.x - a.tx) + Math.abs(playerPos.y - a.ty) === 1 && !a.trainer) {
      faceActorToward(a.id, playerPos.x, playerPos.y);
      continue;
    }

    // Step along scheduled BFS route if any
    if (a.path && a.path.length) {
      const nxt = a.path[0];
      if (!isSolidFn(nxt.x, nxt.y) && !occupiedByOther(nxt.x, nxt.y, a.id)) {
        a.path.shift();
        a.targetX = nxt.x;
        a.targetY = nxt.y;
        const ddx = nxt.x - a.tx;
        const ddy = nxt.y - a.ty;
        a.dir = Math.abs(ddx) >= Math.abs(ddy) ? (ddx >= 0 ? 'right' : 'left') : (ddy >= 0 ? 'down' : 'up');
        a.moving = true;
      } else {
        a.wanderTimer = 30;
      }
      continue;
    }

    if (a.patrol <= 0) continue;

    if (--a.wanderTimer <= 0) {
      a.wanderTimer = 95 + Math.floor(Math.random() * 140);
      const dirs = ['down', 'left', 'right', 'up'];
      const pickDir = dirs[Math.floor(Math.random() * dirs.length)];
      const [vx, vy] = DIRS_VEC[pickDir];
      const nx = a.tx + vx;
      const ny = a.ty + vy;
      const withinPatrol = Math.abs(nx - a.anchorX) <= a.patrol && Math.abs(ny - a.anchorY) <= a.patrol;
      if (
        withinPatrol &&
        nx >= 1 && nx < mw - 1 && ny >= 1 && ny < mh - 1 &&
        !isSolidFn(nx, ny) &&
        !occupiedByOther(nx, ny, a.id)
      ) {
        a.dir = pickDir;
        a.targetX = nx;
        a.targetY = ny;
        a.moving = true;
      } else {
        a.dir = pickDir;
      }
    }
  }
}

export function getActors() {
  return [...actorMap.values()];
}

export function actorAt(x, y) {
  for (const a of actorMap.values()) {
    if ((a.tx === x && a.ty === y) || (a.moving && a.targetX === x && a.targetY === y)) return a;
  }
  return null;
}

// =========================================================================
// 叙事好感与对话系统
// =========================================================================

function fmtLine(str, g) {
  return String(str || '').replace(/\{me\}/g, (g && g.name) || '旅人');
}

function saySpeaker(npc, item, g) {
  if (Array.isArray(item)) {
    const [who, text] = item;
    if (who === 'me' || who === '旁白') return sayDialog(fmtLine(text, g));
    const speaker = TOWNSFOLK[who] ? TOWNSFOLK[who].name : who;
    return sayDialog(`${speaker}：${fmtLine(text, g)}`);
  }
  return sayDialog(`${npc.name}：${fmtLine(item, g)}`);
}

async function runBeatSteps(npc, steps, g) {
  const h = homeState(g);
  for (const step of steps) {
    if (step && typeof step === 'object' && !Array.isArray(step) && step.q) {
      await sayDialog(`${npc.name}：${fmtLine(step.q, g)}`);
      const opts = step.a.map((opt) => opt[0]);
      const idx = await choiceMenu(opts, { cancellable: false });
      const chosen = step.a[Math.max(0, idx)];
      if (chosen) {
        const [, reply, pts, tag] = chosen;
        if (reply) await sayDialog(`${npc.name}：${fmtLine(reply, g)}`);
        if (pts) addAff(g, npc.id, pts);
        if (tag && step.key) h.seen[`c_${npc.id}_${step.key}`] = tag;
      }
    } else {
      await saySpeaker(npc, step, g);
    }
  }
}

export function checkScene(npc, mapId, g = getGame()) {
  if (!npc || !npc.life || !Array.isArray(npc.life.scenes)) return null;
  const h = homeState(g);
  const lv = npcLv(g, npc.id);
  const slot = clock.slot();
  const wx = season.weather(clock.day());
  for (const sc of npc.life.scenes) {
    if (h.seen[`sc_${sc.id}`]) continue;
    if (sc.lv != null && lv < sc.lv) continue;
    if (sc.map && sc.map !== mapId) continue;
    if (sc.slot && !sc.slot.includes(slot)) continue;
    if (sc.wx && !sc.wx.includes(wx)) continue;
    return sc;
  }
  return null;
}

export function helloLine(npc, g = getGame()) {
  const l = npc.life;
  const h = homeState(g);
  const lv = npcLv(g, npc.id);
  if (!l) {
    const t = npc.say && npc.say.talk;
    return fmtLine((t && (t[1] || t[2])) || '……', g);
  }
  if (l.react) {
    if (g._justLost && l.react.lost && !h.seen[`rl_${npc.id}_${clock.day()}`]) {
      h.seen[`rl_${npc.id}_${clock.day()}`] = true;
      return fmtLine(l.react.lost, g);
    }
    const badges = g.badges || [];
    if (badges.length && l.react.badge) {
      const lastId = badges[badges.length - 1];
      const rk = `rb_${npc.id}_${lastId}`;
      if (!h.seen[rk]) {
        h.seen[rk] = true;
        const b = BADGES.find((x) => x.id === lastId) || { id: lastId, name: lastId };
        return fmtLine(typeof l.react.badge === 'function' ? l.react.badge({ badge: b, g }) : l.react.badge, g);
      }
    }
    const lastDay = h.seen[`last_${npc.id}`] | 0;
    if (lastDay > 0 && clock.day() - lastDay >= 4 && l.react.absent) {
      return fmtLine(l.react.absent, g);
    }
  }
  if (clock.weekday() === 5 && clock.slot() === 'night' && l.hello && l.hello.fri) {
    return fmtLine(pick(l.hello.fri), g);
  }
  const pool = l.hello && (l.hello['lv' + lv] || l.hello.any);
  if (pool && pool.length) return fmtLine(pick(pool), g);
  const t = npc.say && npc.say.talk;
  return fmtLine((t && (t[1] || t[2])) || '今天风沙不大。', g);
}

export async function talkLife(npc, mapId, g = getGame()) {
  const h = homeState(g);
  const lv = npcLv(g, npc.id);
  const aff = affOf(g, npc.id);
  const l = npc.life;

  const firstEver = !h.seen[`met_${npc.id}`];
  h.seen[`met_${npc.id}`] = true;
  h.seen[`last_${npc.id}`] = clock.day();
  const talkKey = `talkd_${npc.id}`;
  const firstToday = h.seen[talkKey] !== clock.day();
  h.seen[talkKey] = clock.day();

  if (firstEver) addAff(g, npc.id, 1);
  session.noteTodo('talk', npc.id);

  const sc = checkScene(npc, mapId, g);
  if (sc) {
    h.seen[`sc_${sc.id}`] = true;
    audio.playSfx('jingle');
    for (const line of sc.say) await saySpeaker(npc, line, g);
    addAff(g, npc.id, 1);
    return;
  }

  if (l && Array.isArray(l.beats)) {
    const bk = `beat_${npc.id}`;
    const idx = h.seen[bk] | 0;
    if (idx < l.beats.length) {
      const b = l.beats[idx];
      if (Array.isArray(b)) {
        h.seen[bk] = idx + 1;
        await runBeatSteps(npc, b, g);
        await grantTierGift(npc, g);
        return;
      }
      if (b && typeof b === 'object' && (!b.need || b.need({ lv, aff, g }))) {
        h.seen[bk] = idx + 1;
        await runBeatSteps(npc, b.steps || [], g);
        await grantTierGift(npc, g);
        return;
      }
    }
  }

  await grantTierGift(npc, g);

  if (firstToday && l && Array.isArray(l.days)) {
    const dk = `dayi_${npc.id}`;
    const di = h.seen[dk] | 0;
    if (di < l.days.length) {
      h.seen[dk] = di + 1;
      for (const line of l.days[di]) await saySpeaker(npc, line, g);
      return;
    }
  }

  await sayDialog(`${npc.name}：${helloLine(npc, g)}`);
  if (l && Array.isArray(l.chat) && l.chat.length && firstToday) {
    await sayDialog(`${npc.name}：${fmtLine(pick(l.chat), g)}`);
  } else if (l && l.tease && lv < 2 && ((h.seen[`beat_${npc.id}`] | 0) < (l.beats ? l.beats.length : 0))) {
    if (Math.random() < 0.35) await sayDialog(`${npc.name}：${fmtLine(l.tease, g)}`);
  }
}

async function grantTierGift(npc, g) {
  const l = npc.life;
  if (!l || !l.gift) return;
  const h = homeState(g);
  const gk = `tg_${npc.id}`;
  if (h.seen[gk] || npcLv(g, npc.id) < 2) return;
  h.seen[gk] = true;
  const [itemId, qty] = l.gift;
  const n = qty || 1;
  g.bag[itemId] = (g.bag[itemId] | 0) + n;
  const name = ITEMS[itemId] ? ITEMS[itemId].name : itemId;
  audio.playSfx('jingle');
  await sayDialog(`${npc.name}把手里多出的 ${name}×${n} 塞给你：「自家留着吃用，别老省着。」`);
}

export function gossipLines(g = getGame()) {
  const h = homeState(g);
  const out = [];
  for (const id of rosterIds()) {
    if (!h.seen[`met_${id}`]) continue;
    const npc = TOWNSFOLK[id];
    const about = npc.life && npc.life.about;
    if (!about) continue;
    for (const target of Object.keys(about)) {
      const lines = about[target];
      if (lines && lines.length) out.push(`${npc.name}聊起${TOWNSFOLK[target]?.name || target}：${lines[0]}`);
    }
  }
  return out;
}

export function reactionNote(npc) {
  if (!npc || !npc.life) return '';
  return npc.life.perk || npc.life.duty || '';
}

onNewDay((g) => {
  if (g) g._justLost = false;
});

export const life = {
  LV_NAMES,
  DOORS,
  routeBetween,
  lvOf,
  affToHearts,
  affOf,
  npcLv,
  addAff,
  resolveSpeaker,
  rosterIds,
  where,
  atMap,
  syncActors,
  stepActors,
  getActors,
  actorAt,
  resetActors,
  triggerBubble,
  faceActorToward,
  checkScene,
  helloLine,
  talkLife,
  gossipLines,
  reactionNote,
};
