import { clamp } from '../engine/util.js';
import { audio } from '../engine/audio.js';
import { sayDialog } from '../engine/ui.js';
import { storage } from '../engine/storage.js';
import { NUM, BADGES, UI_TEXT } from '../data/config.js';
import { ITEMS, GEAR, OUTFITS, SHOPS, STARTER_BAG, INITIAL_HOTBAR } from '../data/items.js';
import { FORMS, FORM_META, CARDS, ARCH, expForLevel } from '../data/dinos/types.js';
import { SPAWN } from '../data/maps/index.js';
import { ALL_SPECIES, makeDino } from '../battle/engine.js';
import { clock, season } from './clock.js';

export const SAVE_VERSION = 1;

export const START_SPOT = SPAWN || { map: 'route1', x: 6, y: 9, dir: 'down' };
export const HEAL_SPOT = { map: 'tower', x: 34, y: 18, dir: 'up' };

const { max: E_MAX, over: E_OVER, cost: E_COST, cups: E_CUPS, meal: E_MEAL } = NUM.energy;
const SHOP_KEEPERS = Object.values(SHOPS).map((s) => s.keeper);

const dayHooks = [];
export function onNewDay(fn) {
  dayHooks.push(fn);
}

let toastFn = null;
export function setToast(fn) {
  toastFn = fn;
}
export function showToast(msg) {
  if (toastFn) toastFn(msg);
}

let currentGame = null;

export function getGame() {
  return currentGame;
}

export function setGame(g) {
  currentGame = g;
  return g;
}

export function homeState(g = currentGame) {
  const t = clock.day();
  const h = (g.home = g.home || {});
  if (!h.j) h.j = t;
  if (!h.farm || !Array.isArray(h.farm.p)) h.farm = { p: [], w: 0, d: t, n: 6 };
  while (h.farm.p.length < 12) h.farm.p.push(null);
  h.farm.n = Math.max(6, Math.min(12, h.farm.n | 0));
  for (const k of ['ship', 'gear', 'seen', 'fest']) {
    if (!h[k] || typeof h[k] !== 'object') h[k] = {};
  }
  for (const k of ['mail', 'keep', 'bun']) {
    if (!Array.isArray(h[k])) h[k] = [];
  }
  if (!h.log) h.log = {};
  for (const k of ['fs', 'cs']) {
    if (!Array.isArray(h.log[k]) || h.log[k].length !== 4) h.log[k] = [[], [], [], []];
  }
  for (const k of ['gr', 'nn', 'fc']) h.log[k] = h.log[k] | 0;
  if (h.pot === undefined) h.pot = null;
  if (h.help === undefined) h.help = null;
  if (h.pal === undefined) h.pal = null;
  if (h.date === undefined) h.date = null;
  return h;
}

let pickupFn = null;
export function setPickupListener(fn) {
  pickupFn = fn;
}
export function pushPickup(itemId, qty = 1, wx = null, wy = null) {
  if (pickupFn) pickupFn(itemId, qty, wx, wy);
}

export function createNewGame(name = '旅人') {
  clock.dayOff = 0;
  clock.resetMorning();
  const g = {
    v: SAVE_VERSION,
    name,
    map: START_SPOT.map,
    x: START_SPOT.x,
    y: START_SPOT.y,
    dir: START_SPOT.dir,
    heal: Object.assign({}, HEAL_SPOT),
    party: [],
    box: [],
    badges: [],
    money: 500,
    bag: Object.assign({ coffee: 2, retro: 5 }, STARTER_BAG || {}),
    hotbarIdx: 0,
    water: (NUM.hotbar && NUM.hotbar.waterMax) || 20,
    flags: {},
    steps: 0,
    seen: {},
    pit: {},
    caught: {},
    bugMoves: {},
    innov: {},
    wardrobe: ['lanyard', 'tee'],
    outfit: 'lanyard',
    cards: [],
    egg: null,
    npc: {},
    home: null,
    expo: { cards: {}, booths: {} },
    day: null,
    yday: null,
    days: 0,
    stats: { battles: 0, wins: 0, caught: 0 },
    time: 0,
    startTime: Date.now(),
  };
  homeState(g);
  return g;
}

export function dinoMaxHp(d) {
  if (!d || !ALL_SPECIES[d.sp]) return 20;
  const fresh = makeDino(d.sp, d.level || 1, { form: d.form || 0, br: d.br, arch: d.arch });
  return fresh.hp;
}

export function dinoName(d) {
  if (!d) return '';
  const sp = ALL_SPECIES[d.sp];
  if (!sp) return d.sp;
  if (sp.legend) return sp.name;
  let baseName = sp.name;
  if (sp.branches && d.form >= (sp.branches.at || 2)) {
    const opt = sp.branches.options.find((o) => o.id === d.br) || sp.branches.options[0];
    if (opt && opt.name) baseName = opt.name;
  }
  return baseName + (FORMS[d.form] || '');
}

export function packDino(c) {
  const row = [
    c.sp,
    c.form | 0,
    c.level | 0,
    c.exp | 0,
    c.hp | 0,
    (c.moves || []).map((m) => m.id),
  ];
  if (c.br) row.push(c.br);
  if (c.arch) row.push(c.br ? c.arch : [null, c.arch]);
  return row;
}

export function unpackDino(row) {
  if (!Array.isArray(row) || !ALL_SPECIES[row[0]]) return null;
  const sp = row[0];
  const form = clamp(row[1] | 0, 0, FORMS.length - 1);
  const level = clamp(row[2] | 0, 1, 50);
  let br = null;
  let arch = null;
  if (typeof row[6] === 'string') br = row[6];
  if (typeof row[7] === 'string') arch = row[7];
  else if (Array.isArray(row[6])) arch = row[6][1];
  const d = makeDino(sp, level, {
    form,
    br: br || undefined,
    arch: arch && ARCH[arch] ? arch : undefined,
    moves: Array.isArray(row[5]) ? row[5] : undefined,
  });
  d.exp = Math.max(expForLevel(level), row[3] | 0);
  d.hp = clamp(row[4] | 0, 0, d.hp);
  return d;
}

export function packSave(g = currentGame) {
  return {
    v: SAVE_VERSION,
    m: g.map,
    x: g.x | 0,
    y: g.y | 0,
    d: g.dir || 'down',
    h: g.heal,
    p: (g.party || []).map(packDino),
    x2: (g.box || []).map(packDino),
    b: g.badges || [],
    $: g.money | 0,
    B: g.bag || {},
    f: g.flags || {},
    s: g.steps | 0,
    sn: g.seen || {},
    pt: g.pit || {},
    c: g.caught || {},
    q: g.bugMoves || {},
    iv: g.innov || {},
    o: g.wardrobe || ['lanyard', 'tee'],
    e: g.outfit || 'lanyard',
    cd: g.cards || [],
    u: g.egg || null,
    L: g.npc || {},
    H: g.home || null,
    X: g.expo || { cards: {}, booths: {} },
    dy: g.day || null,
    yd: g.yday || null,
    ds: g.days | 0,
    st: g.stats || { battles: 0, wins: 0, caught: 0 },
    t: g.time | 0,
    T: g.startTime || Date.now(),
    hb: g.hotbarIdx | 0,
    wt: g.water != null ? g.water : 20,
    doff: clock.dayOff | 0,
    cmin: clock.min | 0,
    nm: g.name || '旅人',
  };
}

export function unpackSave(raw, maps = null) {
  if (!raw || typeof raw !== 'object' || !Array.isArray(raw.p)) return null;
  const g = createNewGame(raw.nm || '旅人');
  g.map = raw.m || START_SPOT.map;
  g.x = raw.x | 0;
  g.y = raw.y | 0;
  g.dir = raw.d || 'down';
  g.heal = raw.h && raw.h.map ? raw.h : Object.assign({}, HEAL_SPOT);
  if (maps && !maps[g.map]) {
    g.map = START_SPOT.map;
    g.x = START_SPOT.x;
    g.y = START_SPOT.y;
    g.dir = START_SPOT.dir;
  }
  g.party = (raw.p || []).map(unpackDino).filter(Boolean);
  g.box = (raw.x2 || []).map(unpackDino).filter(Boolean);
  g.badges = (raw.b || []).filter((id) => BADGES.some((x) => x.id === id));
  g.money = Math.max(0, raw.$ | 0);
  g.bag = {};
  for (const k in raw.B || {}) {
    if (ITEMS[k] && (raw.B[k] | 0) > 0) g.bag[k] = raw.B[k] | 0;
  }
  g.flags = Object.assign({}, raw.f || {});
  g.steps = raw.s | 0;
  g.seen = Object.assign({}, raw.sn || {});
  g.pit = Object.assign({}, raw.pt || {});
  g.caught = Object.assign({}, raw.c || {});
  g.bugMoves = Object.assign({}, raw.q || {});
  g.innov = Object.assign({}, raw.iv || {});
  g.wardrobe = (raw.o || ['lanyard', 'tee']).filter((id) => OUTFITS.some((x) => x.id === id));
  if (!g.wardrobe.length) g.wardrobe = ['lanyard', 'tee'];
  g.outfit = g.wardrobe.includes(raw.e) ? raw.e : g.wardrobe[0];
  g.cards = Array.isArray(raw.cd) ? raw.cd : [];
  g.egg = raw.u || null;
  g.npc = raw.L || {};
  g.home = raw.H || null;
  homeState(g);
  g.expo = raw.X && typeof raw.X === 'object' ? raw.X : { cards: {}, booths: {} };
  g.day = raw.dy || null;
  g.yday = raw.yd || null;
  g.days = raw.ds | 0;
  g.stats = Object.assign({ battles: 0, wins: 0, caught: 0 }, raw.st || {});
  g.time = raw.t | 0;
  g.startTime = raw.T || Date.now();
  g.hotbarIdx = clamp(raw.hb | 0, 0, 7);
  g.water = raw.wt != null ? clamp(raw.wt | 0, 0, 20) : 20;
  if (raw.doff != null) clock.dayOff = raw.doff | 0;
  if (raw.cmin != null) clock.min = clamp(raw.cmin | 0, 360, 1560);
  if (raw.nm) g.name = raw.nm;
  return g;
}

export const session = {
  get g() { return currentGame; },
  createNewGame,
  packSave,
  unpackSave,
  homeState,
  dinoMaxHp,
  dinoName,

  dailyActive() {
    return !!(currentGame && currentGame.flags.got_starter);
  },

  metered() {
    return session.dailyActive() && currentGame.badges.length > 0;
  },

  legendCap() {
    return Math.max(1, (currentGame ? currentGame.badges.length : 0) * NUM.legendCap);
  },

  playerName() {
    return storage.getName() || '小鸭';
  },

  hasGear(id) {
    const h = currentGame && currentGame.home;
    return !!(h && h.gear && h.gear[id]);
  },

  async giveGear(id) {
    const h = homeState();
    const it = GEAR[id];
    if (!it || h.gear[id]) return;
    h.gear[id] = 1;
    audio.playSfx('item');
    await sayDialog(`拿到了「${it.name}」！（${it.desc}）`);
  },

  addKeep(id) {
    const h = homeState();
    if (!h.keep.includes(id)) h.keep.push(id);
  },

  countItem(id) {
    return (currentGame && currentGame.bag && currentGame.bag[id]) | 0;
  },

  addItem(id, n = 1, wx = null, wy = null) {
    if (!currentGame || !ITEMS[id]) return;
    currentGame.bag[id] = session.countItem(id) + n;
    if (n > 0) pushPickup(id, n, wx, wy);
  },

  hotbarSlots(g = currentGame) {
    const slots = (NUM.hotbar && NUM.hotbar.slots) || INITIAL_HOTBAR || [];
    return slots.map((s, idx) => {
      const it = s.kind === 'item' ? ITEMS[s.id] : null;
      return {
        idx,
        kind: s.kind,
        id: s.id,
        iconIdx: s.iconIdx != null ? s.iconIdx : (it && it.iconIdx != null ? it.iconIdx : idx),
        name: s.name || (it && it.name) || s.id,
        count: s.kind === 'item' && g ? ((g.bag && g.bag[s.id]) | 0) : null,
        giftable: !!(it && it.giftable),
      };
    });
  },

  activeSlot(g = currentGame) {
    if (!g) return null;
    const list = session.hotbarSlots(g);
    return list[clamp(g.hotbarIdx | 0, 0, Math.max(0, list.length - 1))] || null;
  },

  selectSlot(idx, g = currentGame) {
    if (!g) return;
    g.hotbarIdx = ((idx % 8) + 8) % 8;
  },

  heldGiftItem(g = currentGame) {
    const slot = session.activeSlot(g);
    if (!slot || slot.kind !== 'item' || !slot.giftable || (slot.count | 0) <= 0) return null;
    return { id: slot.id, item: ITEMS[slot.id], iconIdx: slot.iconIdx };
  },

  shippingBreakdown(g = currentGame) {
    const h = homeState(g);
    const cats = { crop: 0, fish: 0, find: 0, other: 0 };
    const items = [];
    let total = 0;
    for (const id in h.ship || {}) {
      const cnt = h.ship[id] | 0;
      if (cnt <= 0) continue;
      const it = ITEMS[id];
      const unit = it ? (it.sell | 0) : 0;
      const sub = cnt * unit;
      total += sub;
      const k = it ? it.k : 'other';
      if (k === 'crop') cats.crop += sub;
      else if (k === 'fish') cats.fish += sub;
      else if (k === 'find') cats.find += sub;
      else cats.other += sub;
      items.push({ id, name: it ? it.name : id, count: cnt, unit, total: sub, iconIdx: it?.iconIdx ?? 8 });
    }
    return { cats, items, total };
  },

  async sleepNight(passedOut = false, g = currentGame) {
    const breakdown = session.shippingBreakdown(g);
    const h = homeState(g);
    if (breakdown.total > 0) {
      g.money = (g.money | 0) + breakdown.total;
      h.ship = {};
    }
    const nextD = clock.nextDay(1);
    const late = passedOut || (g.day && g.day.e < 0);
    session.healParty();
    const d = session.rollDay();
    if (d && late) {
      d.e = Math.max(4, E_MAX - (session.hasGear('bed') ? 3 : E_OVER));
    }
    await storage.saveNow();
    return {
      day: nextD,
      daysCount: (g.days | 0) + 1,
      passedOut: !!passedOut,
      breakdown,
      moneyAfter: g.money | 0,
    };
  },

  takeItem(id, n = 1) {
    if (session.countItem(id) < n) return false;
    currentGame.bag[id] -= n;
    if (currentGame.bag[id] <= 0) delete currentGame.bag[id];
    return true;
  },

  bagIds(fn) {
    return Object.keys(ITEMS).filter((id) => session.countItem(id) > 0 && (!fn || fn(ITEMS[id], id)));
  },

  pitKinds() {
    return Object.keys(currentGame ? currentGame.pit || {} : {}).filter((k) => currentGame.pit[k] > 0).length;
  },

  healParty() {
    if (!currentGame) return;
    for (const c of currentGame.party) {
      c.hp = dinoMaxHp(c);
      c.status = null;
    }
  },

  async addDino(spId, level, showNew = true) {
    const g = currentGame;
    const d = makeDino(spId, level);
    const fresh = !g.pit[spId];
    g.seen[spId] = true;
    g.pit[spId] = (g.pit[spId] || 0) + 1;
    g.stats.caught = (g.stats.caught | 0) + 1;
    if (g.party.length < 6) {
      g.party.push(d);
    } else {
      g.box.push(d);
      if (showNew) await sayDialog(UI_TEXT.partyFull);
    }
    return { dino: d, fresh };
  },

  outfitReady(o) {
    const g = currentGame;
    const n = o.need;
    if (n.start) return true;
    if (n.badge) return g.badges.includes(n.badge);
    if (n.flag) return !!g.flags[n.flag];
    if (n.pit) return session.pitKinds() >= n.pit;
    return false;
  },

  checkOutfits() {
    const g = currentGame;
    const unlocked = [];
    for (const o of OUTFITS) {
      if (!g.wardrobe.includes(o.id) && session.outfitReady(o)) {
        g.wardrobe.push(o.id);
        unlocked.push(o);
      }
    }
    return unlocked;
  },

  checkCards() {
    const g = currentGame;
    const unlocked = [];
    for (const c of CARDS) {
      if (g.badges.length >= c.badges && !g.cards.includes(c.id)) {
        g.cards.push(c.id);
        unlocked.push(c);
      }
    }
    return unlocked;
  },

  freshDay(day, start, late) {
    return {
      d: day, e: start, c: 0, cf: 0, m: 0, k: 0, x: 0, late: late ? 1 : 0,
      f: 0, n: 0, h: 0, b: 0, t: [], p: {}, q: [], qd: [], all: 0, v: 0,
      sv: 0, g: 0, fi: 0, fd: 0, cr: 0, ml: {}, nn: 0,
    };
  },

  rollDay() {
    const g = currentGame;
    if (!session.dailyActive()) return null;
    const t = clock.day();
    if (g.day && !(Array.isArray(g.day.t) && Array.isArray(g.day.q) && Array.isArray(g.day.qd) && g.day.p)) {
      g.day = null;
    }
    if (g.day && t < g.day.d) g.day.d = t;
    if (!g.day || g.day.d !== t) {
      const old = g.day;
      const h = homeState(g);
      if (old) {
        let shipVal = 0;
        for (const id in h.ship || {}) shipVal += h.ship[id] * (ITEMS[id] ? ITEMS[id].sell | 0 : 0);
        if (shipVal > 0) {
          g.money += shipVal;
          h.ship = {};
          old.sv = (old.sv | 0) + shipVal;
        }
        g.yday = {
          d: old.d, f: old.f, n: old.n, h: old.h, b: old.b, t: old.t.length, x: old.x,
          w: Math.max(0, -old.e), q: old.q.length, qd: old.qd.length, k: old.k,
          sv: old.sv | 0, g: old.g | 0, fi: old.fi | 0, fd: old.fd | 0, cr: old.cr | 0,
          wx: season.weather(old.d), seen: 0,
        };
      }
      const late = !!(old && old.d === t - 1 && old.e < 0);
      g.day = session.freshDay(t, late ? E_MAX - (session.hasGear('bed') ? 3 : E_OVER) : E_MAX, late);
      g.days = (g.days | 0) + 1;
      season.flush();
      for (const hook of dayHooks) hook(old, t, g);
    }
    return g.day;
  },

  energy() {
    const d = session.rollDay();
    return d ? d.e : E_MAX;
  },

  canEnergy(kind) {
    if (!session.metered()) return true;
    const cost = E_COST[kind] || 0;
    return session.rollDay().e - cost >= -E_OVER;
  },

  gainEnergy(n) {
    if (!session.metered()) return 0;
    const d = session.rollDay();
    const before = d.e;
    d.e = Math.min(E_MAX, d.e + n);
    return d.e - before;
  },

  spendEnergy(n) {
    if (!session.metered()) return true;
    const d = session.rollDay();
    if (d.e - n < -E_OVER) return false;
    const was = d.e;
    d.e -= n;
    d.x += n;
    if (was > 0 && d.e <= 0) showToast('精力见底了！早点歇脚或喝碗热汤。');
    return true;
  },

  beginBattleEnergy(kind) {
    return { kind, mul: session.metered() && session.rollDay().e <= 0 ? 0.5 : 1 };
  },

  endBattleEnergy(tk, outcome, info) {
    const d = session.rollDay();
    if (!d || outcome === 'run') return;
    const won = outcome === 'win' || outcome === 'caught';
    if (tk.kind === 'wild' && won) d.f++;
    if (outcome === 'caught') d.h++;
    if (info && info.fresh) d.n++;
    if (!session.metered()) return;
    const cost = E_COST[tk.kind] || 0;
    const was = d.e;
    d.e = Math.max(-E_OVER, d.e - cost);
    d.x += cost;
    if (was > 0 && d.e <= 0) showToast('精力透支了！记得喝口热汤或睡一觉。');
  },

  drink(plus = 0) {
    const d = session.rollDay();
    if (!d) return '';
    d.cf = 1;
    if (!session.metered()) return '';
    if (d.e >= E_MAX) return '这会儿精神头正足，不用再硬灌了。';
    const h = homeState();
    const cupBonus = d.c === 0 && h.gear.cup ? 2 : 0;
    const got = session.gainEnergy(E_CUPS[Math.min(d.c, E_CUPS.length - 1)] + cupBonus + (plus | 0));
    d.c++;
    return `喝下一杯热饮，恢复了 ${got} 格精力${cupBonus ? '（铜皮保温壶多暖 2 格）' : ''}。`;
  },

  meal(shop, plus = 0) {
    const d = session.rollDay();
    if (!d) return '';
    const h = homeState();
    const hour = clock.now().getHours();
    if (shop === 'inn_stove' && hour >= 2 && hour < 5 && !d.nn) {
      d.nn = 1;
      h.log.nn++;
      const got = session.metered() ? session.gainEnergy(3) : 0;
      return `麦穗在深夜灶台边留了一碗清汤（第 ${h.log.nn} 回）${got ? `，暖回 ${got} 格精力` : ''}。`;
    }
    const slot = clock.slot();
    const onTime = slot === 'lunch' || slot === 'dusk';
    if (!onTime) return session.metered() ? '还没到午饭或晚饭正点，垫了垫肚子。' : '';
    d.ml = d.ml || {};
    const had = h.gear.card ? d.ml[slot] : d.m;
    if (had) {
      return session.metered() ? (h.gear.card ? '这一顿已经吃过啦。' : '今天正经饭点已经吃饱一顿啦。') : '';
    }
    d.m = 1;
    d.ml[slot] = 1;
    const stewBonus = shop === 'inn_stove' && h.bun.includes('pal') ? 2 : 0;
    if (!session.metered()) return '';
    const got = session.gainEnergy(E_MEAL + stewBonus + (plus | 0));
    return `正经吃了一顿热饭${stewBonus ? '（麦穗大锅炖加料）' : ''}${got ? `，恢复 ${got} 格精力` : ''}！`;
  },

  noteTodo(kind, val) {
    const d = session.rollDay();
    if (!d) return;
    if (kind === 'talk' && val && !d.t.includes(val)) d.t.push(val);
    else if (kind === 'beat') d.b++;
    else if (kind === 'gift') d.g++;
    else if (kind === 'fish') d.fi++;
    else if (kind === 'find') d.fd++;
    else if (kind === 'crop') d.cr++;
    else if (kind === 'place' && val) d.p[val] = 1;
  },

  goalText() {
    const g = currentGame;
    if (!g) return null;
    if (!g.flags.intro_done) return '顺着月台进镇公所与棉婶牧场';
    if (!g.flags.got_starter) return '在棉婶牧场挑一只幼龙伙伴';
    if (!g.flags.got_retro) return '出牧场门跟棉婶拿麻绳套索';
    if (!g.badges.includes('net')) return '往东去红砂牧道 · 断塔惊雷谷赢下惊雷星章';
    if (!g.badges.includes('short')) return '穿过白骨旱溪，去红岩套龙坪挑战套索星章';
    if (!g.flags.od_done) return '回镇公所中庭参加秋收驯龙祭，集齐印章换白盐湾车票';
    if (!g.badges.includes('signal')) return '乘支线火车去白盐湾，过呼啸风洞湾赢海风星章';
    if (!g.flags.trip_rift) return '去巨骨帆布大帐集齐六信物，拿装甲矿车通行令';
    if (!g.badges.includes('mold') || !g.badges.includes('rel')) return '深入千层峡，拿齐熔岩星章与陨坑星章';
    if (!g.flags.ch3_done) return '踏入时空回音谷完成双坛试炼，收束三派之约';
    return '在落日镇种地交友、补全《边疆龙谱》';
  },
};

export { SHOP_KEEPERS };
