import { clamp, pick, pickWeighted, createRng } from '../engine/util.js';
import { NUM, UI_TEXT } from '../data/config.js';
import { ITEMS } from '../data/items.js';
import {
  MOVE_TYPES,
  LINES,
  FIELDS,
  MARKS,
  VALUES,
  ARCH,
  SPIRITS,
  CARDS,
  FORMS,
  FORM_META,
  MAX_LEVEL,
  expForLevel,
  lineMult,
} from '../data/dinos/types.js';
import { MOVES, FIELD_NOTES, FIELD_NOTE_ORDER } from '../data/dinos/moves.js';
import { ALL_SPECIES, SPECIES_ORDER } from '../data/dinos/index.js';

export { ALL_SPECIES, SPECIES_ORDER, expForLevel, MAX_LEVEL };

const fl = Math.floor;
const B_NUM = NUM.battle;
const T = UI_TEXT.battle;

function fmt(tpl, vars) {
  if (!tpl) return '';
  return vars ? String(tpl).replace(/\{(\w+)\}/g, (m, k) => (vars[k] != null ? vars[k] : m)) : String(tpl);
}

let uidSeq = 1;
export function newUid() {
  return uidSeq++;
}
export function bumpUid(n) {
  if (n >= uidSeq) uidSeq = n + 1;
}

export function learnsetUpTo(spId, level) {
  const sp = ALL_SPECIES[spId];
  if (!sp) return ['claw_swipe'];
  const out = [];
  for (const [L, m] of sp.learn || []) {
    if (L <= level && MOVES[m] && !out.includes(m)) out.push(m);
  }
  return out.length ? out.slice(-4) : ['claw_swipe'];
}

export function formAt(level) {
  const levels = NUM.foe.formLevels || [0, 12, 32, 42];
  let f = 0;
  for (let i = 1; i < levels.length; i++) {
    if (level >= levels[i]) f = i;
  }
  return f;
}

export function branchOf(c) {
  if (!c || c.foe) return null;
  const sp = ALL_SPECIES[c.sp];
  const b = sp && (sp.branches || sp.branch);
  if (!b || (c.form || 0) < (b.at ?? 2)) return null;
  return b.options.find((o) => o.id === c.br) || b.options[0] || null;
}

export function learnOf(c) {
  const sp = ALL_SPECIES[c.sp];
  if (!sp) return [];
  const o = branchOf(c);
  return o && o.learn ? sp.learn.concat(o.learn) : sp.learn;
}

export function dexText(spId, form = 0, br = null) {
  const sp = ALL_SPECIES[spId];
  if (!sp) return '';
  const b = sp.branches || sp.branch;
  if (b && form >= (b.at ?? 2)) {
    const o = b.options.find((x) => x.id === br) || b.options[0];
    if (o && o.dexForms && o.dexForms[form]) return o.dexForms[form];
  }
  return (sp.dexForms && sp.dexForms[form]) || sp.dex || '';
}

export function statsOf(c) {
  const sp = ALL_SPECIES[c.sp];
  if (!sp) return { hp: 20, atk: 10, def: 10, spd: 10 };
  let b = sp.base;
  const formIdx = clamp(c.form | 0, 0, FORM_META.length - 1);
  let mult = FORM_META[formIdx].mult;
  const o = branchOf(c);
  if (o && o.bias) {
    b = {
      hp: b.hp * (o.bias.hp || 1),
      atk: b.atk * (o.bias.atk || 1),
      def: b.def * (o.bias.def || 1),
      spd: b.spd * (o.bias.spd || 1),
    };
  }
  if (c.foe) {
    mult *= c.level >= NUM.foe.lateAt ? NUM.foe.statMultLate : NUM.foe.statMult;
  }
  const L = clamp(c.level || 1, 1, MAX_LEVEL);
  const st = (v) => fl((2 * v * mult * L) / 100) + 5;
  const def = c.arch === 'paddock' ? fl(st(b.def) * B_NUM.traits.paddockDefMult) : st(b.def);
  return {
    hp: fl((2 * b.hp * mult * L) / 100) + L + 10,
    atk: st(b.atk),
    def,
    spd: st(b.spd),
  };
}

export function makeDino(speciesId, level = 5, opts = {}) {
  const sp = ALL_SPECIES[speciesId];
  if (!sp) throw new Error(`未知恐龙物种：${speciesId}`);
  const form = sp.legend ? 3 : clamp(opts.form != null ? opts.form : 0, 0, FORMS.length - 1);
  const lv = clamp(level | 0, 1, MAX_LEVEL);
  const d = {
    kind: 'dino',
    sp: speciesId,
    form,
    level: lv,
    exp: expForLevel(lv),
    uid: opts.uid || newUid(),
    status: null,
  };
  if (opts.br) d.br = opts.br;
  if (opts.arch && ARCH[opts.arch]) d.arch = opts.arch;
  const moveIds = (opts.moves && opts.moves.length ? opts.moves : learnsetUpTo(speciesId, lv))
    .filter((id) => MOVES[id])
    .slice(0, 4);
  d.moves = (moveIds.length ? moveIds : ['claw_swipe']).map((id) => ({ id }));
  d.hp = statsOf(d).hp;
  d.en = B_NUM.enMax;
  return d;
}

export function trimFoeMoves(c) {
  const N = NUM.foe.moves;
  const max = c.level >= N.moreAt ? N.max + 1 : N.max;
  const atk = c.moves.filter((m) => MOVES[m.id] && MOVES[m.id].pow > 0);
  const sup = c.moves.filter((m) => MOVES[m.id] && !(MOVES[m.id].pow > 0));
  const nSup = Math.min(sup.length, N.support);
  const nAtk = Math.min(atk.length, max - nSup);
  c.moves = atk.slice(Math.max(0, atk.length - nAtk)).concat(sup.slice(Math.max(0, sup.length - nSup)));
  if (!c.moves.length) c.moves = [{ id: 'claw_swipe' }];
}

export function makeFoe(speciesId, level, wild = true) {
  const sp = ALL_SPECIES[speciesId];
  if (!sp) throw new Error(`未知敌方恐龙：${speciesId}`);
  const d = makeDino(speciesId, level, { form: sp.legend ? 3 : formAt(level) });
  d.foe = true;
  const ids = learnsetUpTo(speciesId, level);
  if (!ids.some((id) => MOVES[id] && MOVES[id].pow > 0)) {
    const atk = (sp.learn || []).filter(([L, m]) => L <= level && MOVES[m] && MOVES[m].pow > 0).map(([, m]) => m).pop();
    if (atk) ids[0] = atk;
  }
  d.moves = ids.map((id) => ({ id }));
  if (!wild) trimFoeMoves(d);
  d.hp = statsOf(d).hp;
  return d;
}

export function foeExp(c) {
  const sp = ALL_SPECIES[c.sp];
  if (!sp) return NUM.foe.expDefault;
  return sp.exp || NUM.foe.exp[sp.line] || NUM.foe.expDefault;
}

export function foeCatch(c) {
  const sp = ALL_SPECIES[c.sp];
  if (!sp || sp.legend) return 0;
  return sp.catch || NUM.foe.catch[sp.line] || NUM.foe.catchDefault;
}

export function nameOf(c) {
  if (!c) return '';
  const sp = ALL_SPECIES[c.sp];
  if (!sp) return c.sp || '';
  if (sp.legend) return sp.name;
  const o = branchOf(c);
  if (o && o.name) return o.name;
  return fmt(T.nameOf, { form: FORMS[c.form || 0] || '', name: sp.name });
}

export function lineOf(c) {
  const sp = c && ALL_SPECIES[c.sp];
  return sp ? sp.line : null;
}

export function commsOf(c) {
  const sp = c && ALL_SPECIES[c.sp];
  return sp ? sp.comms || [] : [];
}

export function valueOf(c) {
  const sp = c && ALL_SPECIES[c.sp];
  return sp ? sp.value || null : null;
}

export function alive(c) {
  return !!c && c.hp > 0;
}

export function activeOf(b, side) {
  return b[side].party[b[side].active];
}

export function expRatio(c) {
  if (!c || c.level >= MAX_LEVEL) return 1;
  const a = expForLevel(c.level);
  const z = expForLevel(c.level + 1);
  return z > a ? clamp((c.exp - a) / (z - a), 0, 1) : 1;
}

function other(side) {
  return side === 'player' ? 'foe' : 'player';
}

function freshVol() {
  return { boosts: { atk: 0, def: 0, spd: 0, acc: 0, eva: 0 }, locks: {}, guardTurn: 0, guarding: false };
}

function stageMult(s) {
  return s >= 0 ? (2 + s) / 2 : 2 / (2 - s);
}

function accMult(s) {
  return s >= 0 ? (3 + s) / 3 : 3 / (3 - s);
}

function stageOf(b, side, key) {
  const card = side === 'player' && b.cardBoost ? b.cardBoost[key] || 0 : 0;
  return clamp(b.vol[side].boosts[key] + card, -6, 6);
}

function effStat(b, side, key) {
  const c = activeOf(b, side);
  return statsOf(c)[key] * stageMult(stageOf(b, side, key));
}

function hasValue(c, id) {
  return !!c && !c.foe && valueOf(c) === id;
}

function who(c) {
  return nameOf(c);
}

function sideName(side) {
  return side === 'player' ? T.sidePlayer : T.sideFoe;
}

function addEn(c, n) {
  const from = c.en | 0;
  c.en = clamp(from + n, 0, B_NUM.enMax);
  return c.en - from;
}

const GATHER = -1;
const BRACE = -2;

export function moveIdOf(b, side, idx) {
  if (idx === GATHER) return 'gather';
  if (idx === BRACE) return 'brace';
  const m = activeOf(b, side).moves[idx];
  return m && MOVES[m.id] ? m.id : null;
}

export function kindOfMove(move) {
  return move.pow > 0 ? 'atk' : move.guard ? 'def' : 'sta';
}

export function moveIcon(move) {
  if (!move) return 'atk';
  if (move.icon) return move.icon;
  if (move.pow > 0) return 'atk';
  if (move.guard) return 'def';
  if (move.id === 'gather') return 'clock';
  const e = move.eff || {};
  const any = (o, fn) => !!o && Object.values(o).some(fn);
  if (e.heal) return 'heal';
  if (any(e.selfBoost, (v) => v > 0)) return 'up';
  if (any(e.foeBoost, (v) => v < 0) || e.clearFoeBoosts) return 'down';
  if (e.status || e.lock || e.drainPP) return 'lock';
  if (e.selfMark || e.foeMark || e.clearMark || move.appliesMark) return 'flag';
  return 'up';
}

function actKind(b, side) {
  const a = b.acts && b.acts[side];
  return a && a.uid === activeOf(b, side).uid ? a.kind : null;
}

function setActs(b, cmds) {
  b.acts = { player: null, foe: null };
  for (const side of ['player', 'foe']) {
    const a = cmds[side];
    const id = a && a.type === 'move' ? moveIdOf(b, side, a.idx) : null;
    if (id) b.acts[side] = { kind: kindOfMove(MOVES[id]), uid: activeOf(b, side).uid };
  }
}

export function costOf(b, side, moveId) {
  let c = (MOVES[moveId] && MOVES[moveId].cost) || 0;
  if (c && side === 'foe') c += NUM.foeExtraCost;
  if (!c || !(b.marks[side].lowpower > 0)) return c;
  return Math.max(1, c - B_NUM.marks.lowpower);
}

export function guardCooling(b, side) {
  const t = b.vol[side].guardTurn;
  return t > 0 && t === b.turn - 1;
}

function whyNot(b, side, idx) {
  const id = moveIdOf(b, side, idx);
  if (!id) return 'none';
  if (idx >= 0 && b.vol[side].locks[idx] > 0) return 'lock';
  if (MOVES[id].guard && guardCooling(b, side)) return 'cooldown';
  if ((activeOf(b, side).en | 0) < costOf(b, side, id)) return 'en';
  return null;
}

export function usableMoves(b, side) {
  const out = [];
  activeOf(b, side).moves.forEach((_, i) => {
    if (!whyNot(b, side, i)) out.push(i);
  });
  return out;
}

export function movePreview(b, side, idx) {
  const id = moveIdOf(b, side, idx);
  if (!id) return null;
  const move = MOVES[id];
  const why = whyNot(b, side, idx);
  const mult = move.pow > 0 ? typeMult(activeOf(b, side), activeOf(b, other(side)), move) : 1;
  return { cost: costOf(b, side, id), kind: kindOfMove(move), mult, usable: !why, why };
}

export function firstMover(b) {
  const ps = effStat(b, 'player', 'spd');
  const fs = effStat(b, 'foe', 'spd');
  return ps > fs ? 'player' : fs > ps ? 'foe' : 'tie';
}

export function marksOf(b, side) {
  const m = b.marks[side];
  return Object.keys(m)
    .filter((id) => m[id] > 0 && MARKS[id])
    .map((id) => ({ id, name: MARKS[id].name, short: MARKS[id].short, color: MARKS[id].color, turns: m[id] }));
}

export function typeMult(attacker, defender, move) {
  if (!move || !move.pow || move.type === 'care' || move.type === 'strike') return 1;
  const line = lineOf(defender);
  return line ? lineMult(move.type, line) : 1;
}

export function estimateDamage(b, side, moveId) {
  const move = MOVES[moveId];
  if (!move || !move.pow) return 0;
  const att = activeOf(b, side);
  const def = activeOf(b, other(side));
  const A = effStat(b, side, 'atk');
  const D = effStat(b, other(side), 'def');
  const base = fl(fl((fl((2 * att.level) / 5 + 2) * move.pow * A) / D) / 50) + 2;
  let mult = typeMult(att, def, move);
  if (mult > 1 && side === 'foe') mult = NUM.foeSuperMult;
  return base * 0.925 * mult * ((move.acc || 100) / 100);
}

export function calcDamage(b, side, move, rng = Math.random, extra = 1) {
  if (typeof rng === 'number') {
    extra = rng;
    rng = b._rng || Math.random;
  }
  const att = activeOf(b, side);
  const def = activeOf(b, other(side));
  const L = att.level;
  const A = effStat(b, side, 'atk');
  const D = effStat(b, other(side), 'def');
  const base = fl(fl((fl((2 * L) / 5 + 2) * move.pow * A) / D) / 50) + 2;
  let mult = typeMult(att, def, move);
  if (mult > 1 && side === 'foe') mult = NUM.foeSuperMult;
  let bonus = extra || 1;
  let value = null;
  const tr = B_NUM.traits;
  if (hasValue(att, 'predator') && tr.predatorLines.includes(lineOf(def))) {
    bonus *= tr.predatorMult;
    value = 'predator';
  }
  if (att.arch === 'free_range' && tr.freeRangeTypes.includes(move.type)) {
    bonus *= tr.freeRangeMult;
  }
  const counter = actKind(b, other(side)) === 'sta';
  const guarded = b.vol[other(side)].guarding;
  if (counter) bonus *= B_NUM.atkVsSta;
  if (guarded) bonus *= B_NUM.guardTaken;
  const critP = (move.eff && move.eff.crit) || 1 / 16;
  const crit = rng() < critP;
  const roll = (85 + fl(rng() * 16)) / 100;
  let dmg = fl(base * (crit ? 1.5 : 1) * roll * mult * bonus);
  if (dmg < 1) dmg = 1;
  return { dmg, mult, crit, value, counter, guarded };
}

export function createBattle(cfg = {}) {
  const party = (cfg.party || []).map((d) => {
    const copy = d;
    delete copy._fainted;
    return copy;
  });
  const foes = (cfg.foes || []).map((f) => {
    if (typeof f === 'string') return makeFoe(f, cfg.level || 5, cfg.kind !== 'trainer');
    if (Array.isArray(f)) return makeFoe(f[0], f[1], cfg.kind !== 'trainer');
    delete f._fainted;
    return f;
  });
  const firstAlive = party.findIndex(alive);
  const b = {
    kind: cfg.kind || (cfg.trainer ? 'trainer' : 'wild'),
    trainer: cfg.trainer || null,
    field: cfg.field || (cfg.trainer && cfg.trainer.field) || null,
    fieldCleared: false,
    legendCap: cfg.legendCap == null ? null : cfg.legendCap,
    player: { party, active: firstAlive < 0 ? 0 : firstAlive },
    foe: { party: foes, active: 0 },
    bag: cfg.bag || {},
    turn: 0,
    runTries: 0,
    expMul: cfg.expMul || 1,
    vol: { player: freshVol(), foe: freshVol() },
    participants: new Set(),
    caught: null,
    moneyWon: 0,
    valueSaid: new Set(),
    log: { hits: 0, sharp: 0, types: {}, used: {} },
    spirit: new Set(),
    everOut: new Set(),
    innov: cfg.innov || null,
    cards: cfg.cards || [],
    cardsUsed: new Set(),
    cardBoost: {},
    guard: 0,
    marks: { player: {}, foe: {} },
    acts: { player: null, foe: null },
    remold: [],
    phasesDone: new Set(),
    done: false,
    outcome: null,
    _rng: cfg.rng || Math.random,
  };
  for (const c of party.concat(foes)) c.en = B_NUM.enMax;
  b.participants.add(b.player.active);
  b.everOut.add(b.player.active);
  return b;
}

// ---------------------------------------------------------------------------
// 内部事件生成核心（供 stepBattle 与 runBattle 共享完全一致的数学规则）
// ---------------------------------------------------------------------------

function pushText(ev, text) {
  ev.push({ kind: 'text', text });
}
function pushAnim(ev, anim, side, extra) {
  ev.push({ kind: 'anim', anim, side, extra });
}
function pushHp(ev, side, c, from, to) {
  ev.push({ kind: 'hp', side, c, from, to });
}
function pushRefresh(ev) {
  ev.push({ kind: 'refresh' });
}

function maybeValueSay(b, ev, c, id, text, once = true) {
  const key = c.uid + ':' + id;
  if (once && b.valueSaid.has(key)) return;
  b.valueSaid.add(key);
  pushText(ev, `「${VALUES[id].name}」${text}`);
}

function maybeSpiritSay(b, ev, id, text, side = 'player') {
  b.spirit.add(id);
  const sp = SPIRITS[id];
  pushAnim(ev, 'spirit', side, sp);
  pushText(ev, `「${sp.name}」${text || sp.line}`);
}

function applyBoostsSync(b, ev, side, boosts) {
  const c = activeOf(b, side);
  const bo = b.vol[side].boosts;
  for (const k in boosts) {
    const d = boosts[k];
    const before = bo[k];
    if (k === 'acc' && d < 0 && hasValue(c, 'endotherm')) {
      maybeValueSay(b, ev, c, 'endotherm', T.valueEndotherm);
      continue;
    }
    bo[k] = clamp(bo[k] + d, -6, 6);
    if (bo[k] === before) {
      pushText(ev, fmt(T.boostCap, { name: who(c), stat: T.statNames[k] || k }));
    } else {
      pushAnim(ev, 'stat', side, d > 0);
      pushText(ev, fmt(d > 0 ? T.boostUp : T.boostDown, { name: who(c), stat: T.statNames[k] || k }));
    }
  }
}

function inflictSync(b, ev, side, st, loud, rng) {
  const c = activeOf(b, side);
  if (c.status) {
    if (loud) pushText(ev, T.alreadyStatus);
    return;
  }
  if (side === 'player' && b.guard > 0) {
    pushText(ev, T.cardGuardBlock);
    return;
  }
  if (st === 'drowse' && hasValue(c, 'endotherm')) {
    maybeValueSay(b, ev, c, 'endotherm', T.valueEndotherm);
    return;
  }
  if (st === 'stun') {
    c.status = { id: 'stun', turns: 2 + fl(rng() * 3) };
    pushAnim(ev, 'status', side, 'stun');
    pushText(ev, fmt(T.stunInflict, { name: who(c) }));
  } else if (st === 'drowse') {
    c.status = { id: 'drowse', turns: 1 };
    pushAnim(ev, 'status', side, 'drowse');
    pushText(ev, fmt(T.drowseInflict, { name: who(c) }));
  }
  pushRefresh(ev);
}

function putMarkSync(b, ev, side, id) {
  if (!MARKS[id]) return;
  b.marks[side][id] = B_NUM.marks.turns[id] || 4;
  pushAnim(ev, 'mark', side, id);
  pushText(ev, fmt(T.markPut, { side: sideName(side), name: MARKS[id].name }));
  pushRefresh(ev);
}

function drainEnSync(b, ev, tgt, n) {
  const d = -addEn(tgt, -n);
  if (!d) {
    pushText(ev, T.drainZero);
    return;
  }
  pushRefresh(ev);
  pushText(ev, fmt(T.drainEn, { name: who(tgt), n: d }));
}

function lockRandomMoveSync(b, ev, side, turns, why, rng) {
  const c = activeOf(b, side);
  const v = b.vol[side];
  if (b.marks[side].stock > 0) {
    pushText(ev, T.stockProtect);
    return;
  }
  const cand = [];
  c.moves.forEach((_, i) => {
    if (!(v.locks[i] > 0)) cand.push(i);
  });
  if (!cand.length) return;
  const i = pick(cand, rng);
  if (c.arch === 'free_range') turns += 1;
  if (c.arch === 'paddock') turns = Math.max(1, turns - 1);
  v.locks[i] = turns + 1;
  pushText(ev, fmt(T.moveLocked, { why, name: who(c), move: MOVES[c.moves[i].id].name }));
}

function spiritBonusSync(b, ev, c, tgt, move, side) {
  let x = 1;
  const line = lineOf(tgt);
  if (b.innov && line && move.type !== 'strike' && move.type !== 'care' && side === 'player') {
    const hit = b.innov[line] || (b.innov[line] = []);
    if (!hit.includes(move.type)) {
      hit.push(move.type);
      if (!b.spirit.has('innov')) {
        maybeSpiritSay(
          b,
          ev,
          'innov',
          `头一回以「${MOVE_TYPES[move.type].name}」打中「${LINES[line].name}」，伤害提升两成！`,
          'player'
        );
        x *= 1.2;
      }
    }
  }
  if (!b.spirit.has('brave') && side === 'player' && b.player.party.filter(alive).length === 1 && c.hp < statsOf(c).hp / 4) {
    maybeSpiritSay(b, ev, 'brave', null, 'player');
    x *= 2;
  }
  return x;
}

function checkBossPhaseSync(b, ev) {
  const foe = activeOf(b, 'foe');
  if (!alive(foe)) return;
  const sp = ALL_SPECIES[foe.sp];
  if (!sp || !sp.phases) return;
  const ratio = foe.hp / statsOf(foe).hp;
  sp.phases.forEach((ph, idx) => {
    const key = `${foe.uid}:${idx}`;
    if (idx > 0 && ratio <= ph.hpBelow && !b.phasesDone.has(key)) {
      b.phasesDone.add(key);
      if (ph.field && FIELDS[ph.field]) {
        b.field = ph.field;
        b.fieldCleared = false;
      }
      if (ph.boost) applyBoostsSync(b, ev, 'foe', ph.boost);
      if (ph.roar) pushText(ev, ph.roar);
    }
  });
}

function doGuardSync(b, ev, side, move) {
  const c = activeOf(b, side);
  const tgtSide = other(side);
  const tgt = activeOf(b, tgtSide);
  const v = b.vol[side];
  v.guarding = true;
  v.guardTurn = b.turn;
  const ok = actKind(b, tgtSide) === 'atk';
  pushAnim(ev, 'guard', side, { ok, move });
  if (!ok) {
    pushText(ev, fmt(T.guardFail, { name: who(c) }));
    return;
  }
  pushText(ev, fmt(T.guardOk, { name: who(c) }));
  const g = move.guardEffect || (typeof move.guard === 'object' ? move.guard : {});
  if (g.heal) {
    const max = statsOf(c).hp;
    if (c.hp < max) {
      const from = c.hp;
      c.hp = Math.min(max, c.hp + Math.max(1, fl(max * g.heal)));
      pushAnim(ev, 'heal', side);
      pushHp(ev, side, c, from, c.hp);
      pushText(ev, fmt(T.healOk, { name: who(c) }));
    }
  }
  if (g.hurt && alive(tgt)) {
    const from = tgt.hp;
    tgt.hp = Math.max(0, tgt.hp - Math.max(1, fl(statsOf(tgt).hp * g.hurt)));
    pushAnim(ev, 'hit', tgtSide, { dmg: from - tgt.hp, mult: 1, crit: false });
    pushHp(ev, tgtSide, tgt, from, tgt.hp);
    pushText(ev, fmt(T.guardHurt, { name: who(tgt) }));
  }
  if (g.en) {
    const n = addEn(c, g.en);
    if (n) {
      pushRefresh(ev);
      pushText(ev, fmt(T.guardEn, { name: who(c), n }));
    }
  }
  if (g.drain && alive(tgt)) drainEnSync(b, ev, tgt, g.drain);
  if (g.selfBoost) applyBoostsSync(b, ev, side, g.selfBoost);
  if (g.foeBoost && alive(tgt)) applyBoostsSync(b, ev, tgtSide, g.foeBoost);
}

function doMoveSync(b, ev, side, idx, rng) {
  const c = activeOf(b, side);
  const tgtSide = other(side);
  const tgt = activeOf(b, tgtSide);
  const name = who(c);

  if (c.status && c.status.id === 'drowse') {
    pushText(ev, fmt(T.drowseTurn, { name }));
    c.status.turns--;
    if (c.status.turns <= 0) {
      c.status = null;
      pushText(ev, fmt(T.drowseEnd, { name }));
      pushRefresh(ev);
    }
    return;
  }
  if (c.status && c.status.id === 'stun' && rng() < 0.3) {
    pushAnim(ev, 'status', side, 'stun');
    pushText(ev, fmt(T.stunTry, { name }));
    return;
  }
  if (idx === GATHER) {
    pushAnim(ev, 'gather', side);
    const n = addEn(c, B_NUM.gather);
    pushRefresh(ev);
    pushText(ev, n ? fmt(T.gatherOk, { name, n }) : fmt(T.gatherFull, { name }));
    return;
  }

  const moveId = moveIdOf(b, side, idx);
  const move = MOVES[moveId];
  if (!move) return;
  const cost = costOf(b, side, moveId);
  c.en = Math.max(0, (c.en | 0) - cost);
  pushRefresh(ev);
  pushText(ev, fmt(T.moveUse, { name, move: move.name }));
  if (side === 'player' && move.type && move.type !== 'strike' && move.type !== 'care') {
    b.log.types[move.type] = 1;
  }
  if (side === 'player') b.log.used[moveId] = 1;
  if (move.guard) {
    doGuardSync(b, ev, side, move);
    return;
  }

  // 变化撞守退气
  if (!move.pow && cost > 0 && actKind(b, tgtSide) === 'def') {
    addEn(c, cost);
    pushRefresh(ev);
    pushText(ev, fmt(T.refundSta, { name }));
  }

  // 雷暴泽：若这一招不带清除该场地的标签，有三成概率吓空
  const clears = move.clearsField || (move.eff && move.eff.clearField);
  if (side === 'player' && b.field === 'storm_marsh' && !b.fieldCleared && clears !== 'storm_marsh' && rng() < 0.3) {
    pushText(ev, fmt(T.frightMiss, { name }));
    return;
  }

  const sure = hasValue(c, 'cornered') && c.hp < statsOf(c).hp / 3;
  if (sure && move.acc != null) maybeValueSay(b, ev, c, 'cornered', T.valueCornered);
  if (move.acc != null && !sure) {
    const p = (move.acc / 100) * accMult(clamp(b.vol[side].boosts.acc - b.vol[tgtSide].boosts.eva, -6, 6));
    if (rng() >= p) {
      pushText(ev, fmt(side === 'player' ? T.moveMiss : T.foeMiss, { name }));
      return;
    }
  }

  const eff = move.eff || {};
  let dealt = 0;
  if (move.pow > 0) {
    const extra = side === 'player' ? spiritBonusSync(b, ev, c, tgt, move, side) : 1;
    const r = calcDamage(b, side, move, rng, extra);
    pushAnim(ev, 'attack', side, move);
    const from = tgt.hp;
    tgt.hp = Math.max(0, tgt.hp - r.dmg);
    dealt = from - tgt.hp;
    if (side === 'player') {
      b.log.hits++;
      if (r.mult >= 2) b.log.sharp++;
    } else {
      b.log.used[moveId] = 1;
    }
    pushAnim(ev, 'hit', tgtSide, r);
    pushHp(ev, tgtSide, tgt, from, tgt.hp);
    if (r.value) maybeValueSay(b, ev, c, r.value, T.valuePredator);
    if (r.counter) pushText(ev, T.counterSta);
    if (r.guarded) pushText(ev, T.counterGuard);
    if (r.crit) pushText(ev, T.crit);
    if (r.mult >= 2) pushText(ev, T.superHit);
    else if (r.mult <= 0.5) pushText(ev, T.resistHit);
    if (tgtSide === 'foe') checkBossPhaseSync(b, ev);
  } else {
    pushAnim(ev, 'buff', side, move);
  }

  if (eff.recoil && dealt > 0) {
    const from = c.hp;
    c.hp = Math.max(0, c.hp - Math.max(1, fl(dealt * eff.recoil)));
    pushHp(ev, side, c, from, c.hp);
    pushText(ev, fmt(T.recoil, { name }));
  }
  if (eff.selfDmg) {
    const from = c.hp;
    c.hp = Math.max(0, c.hp - Math.max(1, fl(statsOf(c).hp * eff.selfDmg)));
    pushHp(ev, side, c, from, c.hp);
  }
  if (eff.selfBoost) applyBoostsSync(b, ev, side, eff.selfBoost);
  if (eff.heal) {
    const max = statsOf(c).hp;
    if (c.hp >= max) {
      pushText(ev, T.healFull);
    } else if (side === 'player' && b.field === 'gastrolith_flat' && !b.fieldCleared) {
      b.remold.push({ uid: c.uid, amt: fl(max * eff.heal), turns: 2 });
      pushText(ev, fmt(T.remoldDelay, { name }));
    } else {
      const from = c.hp;
      c.hp = Math.min(max, c.hp + fl(max * eff.heal));
      pushAnim(ev, 'heal', side);
      pushHp(ev, side, c, from, c.hp);
      pushText(ev, fmt(T.healOk, { name }));
    }
  }
  if (eff.clearMark && b.marks[side][eff.clearMark] > 0) {
    delete b.marks[side][eff.clearMark];
    pushText(ev, fmt(T.markClear, { side: sideName(side), name: MARKS[eff.clearMark].name }));
    pushRefresh(ev);
  }
  const markApp = move.appliesMark || (eff.selfMark ? { side: 'self', id: eff.selfMark } : null);
  if (markApp) {
    const targetSide = markApp.side === 'foe' ? tgtSide : side;
    putMarkSync(b, ev, targetSide, markApp.id);
  }
  if (!alive(tgt)) return;

  if (b.field === 'echo_canyon' && !b.fieldCleared && side === 'foe' && dealt > 0 && !tgt.status && rng() < 0.3) {
    inflictSync(b, ev, tgtSide, 'stun', false, rng);
  }
  const procs = eff.chance == null || rng() < eff.chance;
  if (eff.foeBoost && procs) applyBoostsSync(b, ev, tgtSide, eff.foeBoost);
  if (eff.status && procs) inflictSync(b, ev, tgtSide, eff.status, move.pow === 0, rng);
  if (eff.foeMark && procs) putMarkSync(b, ev, tgtSide, eff.foeMark);
  if (clears && b.field === clears && !b.fieldCleared) {
    b.fieldCleared = true;
    pushText(ev, T.fieldCleared);
  }
  if (eff.clearFoeBoosts) {
    const bo = b.vol[tgtSide].boosts;
    if (Object.values(bo).some((v) => v > 0)) {
      for (const k in bo) if (bo[k] > 0) bo[k] = 0;
      pushText(ev, fmt(T.clearBoosts, { name: who(tgt) }));
    }
  }
  if (eff.drainPP) drainEnSync(b, ev, tgt, eff.drainPP);
  if (eff.lock && procs) lockRandomMoveSync(b, ev, tgtSide, eff.lock, eff.lockWhy || '被缠住了', rng);
}

function doSwitchSync(b, ev, idx, forced) {
  const cur = activeOf(b, 'player');
  if (!forced) {
    pushText(ev, fmt(T.switchOut, { name: who(cur) }));
    pushAnim(ev, 'recall', 'player');
  }
  b.player.active = idx;
  b.vol.player = freshVol();
  const c = activeOf(b, 'player');
  c._fainted = false;
  b.participants.add(idx);
  b.everOut.add(idx);
  pushText(ev, fmt(T.switchIn, { name: who(c) }));
  pushAnim(ev, 'send', 'player');
  if (!forced && hasValue(cur, 'herd') && alive(c) && c.hp < statsOf(c).hp) {
    const from = c.hp;
    c.hp = Math.min(statsOf(c).hp, c.hp + Math.max(1, fl(statsOf(c).hp * 0.1)));
    pushHp(ev, 'player', c, from, c.hp);
    maybeValueSay(b, ev, cur, 'herd', `${who(cur)}蹭了蹭${who(c)}，帮它缓回一口体力！`, false);
  }
}

function endOfTurnSync(b, ev, rng) {
  if (b.field === 'tar_pit' && !b.fieldCleared && alive(activeOf(b, 'player'))) {
    lockRandomMoveSync(b, ev, 'player', 2, '沥青泥潭缠爪', rng);
  }
  if (b.remold && b.remold.length) {
    for (const q of b.remold) q.turns--;
    for (const q of b.remold.filter((x) => x.turns <= 0)) {
      const c = b.player.party.find((x) => x.uid === q.uid);
      if (!c || !alive(c)) continue;
      const from = c.hp;
      c.hp = Math.min(statsOf(c).hp, c.hp + q.amt);
      if (c === activeOf(b, 'player')) {
        pushAnim(ev, 'heal', 'player');
        pushHp(ev, 'player', c, from, c.hp);
      }
      pushText(ev, fmt(T.remoldHeal, { name: who(c) }));
    }
    b.remold = b.remold.filter((x) => x.turns > 0);
  }
  if (b.field === 'volcanic_rift' && !b.fieldCleared && alive(activeOf(b, 'player'))) {
    const c = activeOf(b, 'player');
    const from = c.hp;
    c.hp = Math.max(0, c.hp - Math.max(1, fl(statsOf(c).hp / 16)));
    pushHp(ev, 'player', c, from, c.hp);
    pushText(ev, fmt(T.agingTick, { name: who(c) }));
  }
  if (b.guard > 0) {
    b.guard--;
    if (!b.guard) pushText(ev, '「巨岩不动」的护佑散去了。');
  }
  for (const side of ['player', 'foe']) {
    const v = b.vol[side];
    const c = activeOf(b, side);
    for (const k in v.locks) {
      v.locks[k]--;
      if (v.locks[k] <= 0) {
        delete v.locks[k];
        if (alive(c) && c.moves[k]) pushText(ev, fmt(T.moveUnlocked, { name: who(c), move: MOVES[c.moves[k].id].name }));
      }
    }
    if (c.status && c.status.id === 'stun' && alive(c)) {
      c.status.turns--;
      if (c.status.turns <= 0) {
        c.status = null;
        pushText(ev, fmt(T.stunEnd, { name: who(c) }));
        pushRefresh(ev);
      }
    }
    v.guarding = false;
  }
  b.acts = { player: null, foe: null };

  for (const side of ['player', 'foe']) {
    const m = b.marks[side];
    const c = activeOf(b, side);
    if (m.leak > 0 && alive(c)) {
      const from = c.hp;
      c.hp = Math.max(0, c.hp - Math.max(1, fl(statsOf(c).hp * B_NUM.marks.leak)));
      pushHp(ev, side, c, from, c.hp);
      pushText(ev, fmt(T.markLeakTick, { name: who(c) }));
    }
    if (m.heartbeat > 0 && alive(c)) addEn(c, B_NUM.marks.heartbeat);
    for (const id of Object.keys(m)) {
      if (--m[id] > 0) continue;
      delete m[id];
      pushText(ev, fmt(T.markEnd, { side: sideName(side), name: MARKS[id].name }));
    }
  }

  for (const side of ['player', 'foe']) {
    b[side].party.forEach((c, i) => {
      if (i !== b[side].active && alive(c)) addEn(c, B_NUM.bench);
    });
  }
  pushRefresh(ev);
}

function awardExpPlans(b, ev, foe) {
  const parts = [...b.participants].filter((i) => alive(b.player.party[i]));
  if (!parts.length) return [];
  const formIdx = clamp(foe.form | 0, 0, FORM_META.length - 1);
  const base = foeExp(foe) * FORM_META[formIdx].mult;
  const total = fl(((base * foe.level) / 5) * (b.kind === 'trainer' ? 1.5 : 1) * (b.expMul || 1));
  let each = Math.max(1, fl(total / parts.length));
  const party = b.player.party;
  if (!b.spirit.has('together') && party.length >= 2 && !b.foe.party.some(alive) && party.every((_, i) => b.everOut.has(i))) {
    maybeSpiritSay(b, ev, 'together', null, 'player');
    each = Math.max(each + 1, fl(each * 1.2));
  }
  const plans = [];
  for (const i of parts) {
    const c = b.player.party[i];
    const n = hasValue(c, 'glutton') ? Math.max(each + 1, fl(each * 1.1)) : each;
    if (ALL_SPECIES[c.sp].legend && b.legendCap != null && c.level >= b.legendCap) {
      pushText(ev, fmt(T.legendCapped, { name: who(c) }));
      continue;
    }
    pushText(ev, fmt(T.expGain, { name: who(c), n }));
    if (n > each) maybeValueSay(b, ev, c, 'glutton', T.valueGlutton);
    plans.push({ idx: i, dino: c, amount: n, isActive: i === b.player.active, cap: ALL_SPECIES[c.sp].legend ? b.legendCap : null });
  }
  return plans;
}

export async function gainExp(c, amount, io = null, isActive = false, cap = null) {
  let left = amount;
  const top = cap == null ? MAX_LEVEL : Math.min(MAX_LEVEL, cap);
  while (left > 0 && c.level < top) {
    const need = expForLevel(c.level + 1) - c.exp;
    const step = Math.min(left, need);
    const from = c.exp;
    c.exp += step;
    left -= step;
    if (isActive && io && io.exp) await io.exp(c, from, c.exp);
    if (c.exp >= expForLevel(c.level + 1)) {
      const old = statsOf(c);
      c.level++;
      const nw = statsOf(c);
      c.hp = Math.min(nw.hp, c.hp + (nw.hp - old.hp));
      if (io && io.levelUp) await io.levelUp(c, old, nw);
      if (io && io.text) await io.text(fmt(T.levelUp, { name: who(c), level: c.level }));
      for (const [L, m] of learnOf(c)) {
        if (L === c.level) await tryLearn(c, m, io);
      }
    }
  }
  if (c.level >= MAX_LEVEL) c.exp = expForLevel(MAX_LEVEL);
}

export async function tryLearn(c, moveId, io = null) {
  const mv = MOVES[moveId];
  if (!mv) return false;
  const name = who(c);
  if (c.moves.some((m) => m.id === moveId)) {
    if (io && io.text) await io.text(fmt(T.learnAlready, { name, move: mv.name }));
    return false;
  }
  if (c.moves.length < 4) {
    c.moves.push({ id: moveId });
    if (io && io.text) await io.text(fmt(T.learnNew, { name, move: mv.name }));
    return true;
  }
  if (!io || !io.learnMove) {
    c.moves.shift();
    c.moves.push({ id: moveId });
    return true;
  }
  await io.text(fmt(T.learnAsk, { name, move: mv.name }));
  const k = await io.learnMove(c, moveId);
  if (k < 0 || k >= 4) {
    await io.text(fmt(T.learnGiveUp, { name, move: mv.name }));
    return false;
  }
  const old = MOVES[c.moves[k].id].name;
  c.moves[k] = { id: moveId };
  await io.text(fmt(T.learnSwap, { name, old, move: mv.name }));
  return true;
}

function gainExpSync(c, amount, cap) {
  let left = amount;
  const top = cap == null ? MAX_LEVEL : Math.min(MAX_LEVEL, cap);
  while (left > 0 && c.level < top) {
    const need = expForLevel(c.level + 1) - c.exp;
    const step = Math.min(left, need);
    c.exp += step;
    left -= step;
    if (c.exp >= expForLevel(c.level + 1)) {
      const old = statsOf(c);
      c.level++;
      const nw = statsOf(c);
      c.hp = Math.min(nw.hp, c.hp + (nw.hp - old.hp));
      for (const [L, m] of learnOf(c)) {
        if (L === c.level && MOVES[m] && !c.moves.some((x) => x.id === m)) {
          if (c.moves.length < 4) c.moves.push({ id: m });
        }
      }
    }
  }
  if (c.level >= MAX_LEVEL) c.exp = expForLevel(MAX_LEVEL);
}

function defaultChooseFoe(b, rng) {
  const c = activeOf(b, 'foe');
  const usable = usableMoves(b, 'foe');
  if (!usable.length) return { type: 'move', idx: GATHER };
  let best = usable[0];
  let bs = -1;
  for (const i of usable) {
    const mv = MOVES[c.moves[i].id];
    const s = mv.pow > 0 ? estimateDamage(b, 'foe', mv.id) : 4;
    if (s > bs) {
      bs = s;
      best = i;
    }
  }
  if (rng() < 0.15 && usable.length > 1) return { type: 'move', idx: pick(usable, rng) };
  return { type: 'move', idx: best };
}

function useItemSync(b, ev, act, rng) {
  const it = ITEMS[act.id];
  if (!it || !(b.bag[act.id] > 0)) return 'cancel';
  if (it.use === 'catch') {
    if (b.kind !== 'wild') {
      pushText(ev, T.catchNoTrainer);
      return 'cancel';
    }
    const foe = activeOf(b, 'foe');
    const rate = foeCatch(foe);
    if (!rate) {
      pushText(ev, T.catchNoLegend);
      return 'cancel';
    }
    b.bag[act.id]--;
    pushText(ev, T.catchThrow);
    const max = statsOf(foe).hp;
    const a = (((3 * max - 2 * foe.hp) * rate * (it.ball || 1)) / (3 * max)) * (foe.status ? 1.5 : 1);
    let shakes = 0;
    let ok = false;
    if (a >= 255) {
      ok = true;
      shakes = 3;
    } else {
      const p = 65536 / Math.pow(255 / a, 0.1875);
      while (shakes < 3 && rng() * 65536 < p) shakes++;
      ok = shakes === 3 && rng() * 65536 < p;
    }
    pushAnim(ev, 'catch', 'foe', { shakes, ok });
    if (ok) {
      pushText(ev, fmt(T.catchSuccess, { name: who(foe) }));
      b.caught = foe;
      return 'caught';
    }
    pushText(ev, T.catchFail[Math.min(shakes, 2)]);
    return 'used';
  }
  const c = b.player.party[act.target == null ? b.player.active : act.target];
  if (!c) return 'cancel';
  if (it.use === 'heal') {
    const max = statsOf(c).hp;
    if (!alive(c) || c.hp >= max) {
      pushText(ev, T.noItem);
      return 'cancel';
    }
    b.bag[act.id]--;
    const from = c.hp;
    c.hp = Math.min(max, c.hp + it.amount);
    pushText(ev, fmt(T.healItemOk, { name: who(c), item: it.name }));
    if (c === activeOf(b, 'player')) {
      pushAnim(ev, 'heal', 'player');
      pushHp(ev, 'player', c, from, c.hp);
    }
    pushText(ev, fmt(T.healItemAmt, { name: who(c), n: c.hp - from }));
    return 'used';
  }
  if (it.use === 'cure') {
    if (!c.status) {
      pushText(ev, T.noItem);
      return 'cancel';
    }
    b.bag[act.id]--;
    c.status = null;
    pushRefresh(ev);
    pushText(ev, fmt(T.cureOk, { name: who(c) }));
    return 'used';
  }
  return 'cancel';
}

function useCardSync(b, ev, id) {
  const k = CARDS.find((x) => x.id === id);
  if (!k || b.cardsUsed.has(id) || !b.cards.includes(id)) return;
  b.cardsUsed.add(id);
  pushAnim(ev, 'card', 'player', k);
  pushText(ev, fmt(T.cardUsed, { name: k.name }));
  for (const s in k.boost || {}) {
    b.cardBoost[s] = (b.cardBoost[s] || 0) + k.boost[s];
    pushAnim(ev, 'stat', 'player', true);
    pushText(ev, fmt(T.cardBoost, { stat: T.statNames[s] || s }));
  }
  if (k.guard) {
    b.guard = k.guard;
    pushText(ev, fmt(T.cardGuard, { n: k.guard }));
  }
}

function finish(b, outcome) {
  for (const c of b.player.party) {
    c.status = null;
    delete c._fainted;
  }
  b.done = true;
  b.outcome = outcome;
  return { outcome, caught: b.caught, money: b.moneyWon, log: b.log };
}

// 纯函数步进单回合（用于 headless sim-battle 与单元测试）
export function stepBattle(state, playerChoice = { type: 'move', idx: 0 }, rng = state._rng || Math.random, foeChoice = null) {
  const b = state;
  const ev = [];
  if (b.done) return { state: b, events: ev, done: true, outcome: b.outcome };

  if (playerChoice.type === 'card') {
    useCardSync(b, ev, playerChoice.id);
    return { state: b, events: ev, done: false, outcome: null };
  }

  b.turn++;
  const fAct = foeChoice || defaultChooseFoe(b, rng);
  b.skipFoe = false;

  if (playerChoice.type === 'run') {
    if (b.kind !== 'wild') {
      pushText(ev, b.trainer && b.trainer.boss ? T.cantRunBoss : T.cantRunTrainer);
      b.turn--;
      return { state: b, events: ev, done: false, outcome: null };
    }
    b.runTries++;
    const ps = effStat(b, 'player', 'spd');
    const fs = effStat(b, 'foe', 'spd');
    if (ps >= fs || rng() < 0.4 + 0.15 * b.runTries) {
      pushText(ev, T.runOk);
      finish(b, 'run');
      return { state: b, events: ev, done: true, outcome: 'run' };
    }
    pushText(ev, T.runFail);
  } else if (playerChoice.type === 'item') {
    const r = useItemSync(b, ev, playerChoice, rng);
    if (r === 'caught') {
      finish(b, 'caught');
      return { state: b, events: ev, done: true, outcome: 'caught' };
    }
    if (r === 'cancel') {
      b.turn--;
      return { state: b, events: ev, done: false, outcome: null };
    }
  } else if (playerChoice.type === 'switch') {
    doSwitchSync(b, ev, playerChoice.idx, false);
  }

  setActs(b, { player: playerChoice, foe: fAct });
  const order = [];
  if (playerChoice.type === 'move') order.push(['player', playerChoice.idx, activeOf(b, 'player').uid]);
  order.push(['foe', fAct.idx, activeOf(b, 'foe').uid]);

  if (order.length === 2) {
    const pd = actKind(b, order[0][0]) === 'def';
    const fd = actKind(b, order[1][0]) === 'def';
    if (pd !== fd) {
      if (fd) order.reverse();
    } else {
      const me = activeOf(b, 'player');
      const ps = effStat(b, 'player', 'spd');
      const fs = effStat(b, 'foe', 'spd');
      const ambush = b.turn === 1 && ((b.trainer && b.trainer.boss) || ALL_SPECIES[activeOf(b, 'foe').sp]?.legend) && hasValue(me, 'ambush');
      if (ambush) {
        maybeValueSay(b, ev, me, 'ambush', T.valueAmbush);
      } else if (fs > ps || (fs === ps && rng() < 0.5)) {
        order.reverse();
      }
    }
  }

  const checkFaintsSync = () => {
    const foe = activeOf(b, 'foe');
    if (!alive(foe) && !foe._fainted) {
      foe._fainted = true;
      pushAnim(ev, 'faint', 'foe');
      pushText(ev, fmt(T.faintFoe, { name: who(foe) }));
      const expPlans = awardExpPlans(b, ev, foe);
      for (const p of expPlans) gainExpSync(p.dino, p.amount, p.cap);
      const next = b.foe.party.findIndex(alive);
      if (next < 0) {
        if (b.kind === 'trainer' && b.trainer) {
          pushText(ev, fmt(T.trainerWin, { title: b.trainer.title }));
          b.moneyWon = b.trainer.money || 0;
          if (b.moneyWon) pushText(ev, fmt(T.trainerMoney, { money: b.moneyWon }));
        }
        return 'win';
      }
      b.foe.active = next;
      b.vol.foe = freshVol();
      b.skipFoe = true;
      pushText(ev, fmt(T.trainerSendNext, { title: b.trainer ? b.trainer.title : '对方', name: who(activeOf(b, 'foe')) }));
      pushAnim(ev, 'send', 'foe');
      b.participants = new Set([b.player.active]);
    }
    const me = activeOf(b, 'player');
    if (!alive(me) && !me._fainted) {
      me._fainted = true;
      pushAnim(ev, 'faint', 'player');
      pushText(ev, fmt(T.faintPlayer, { name: who(me) }));
      const nxt = b.player.party.findIndex(alive);
      if (nxt < 0) {
        pushText(ev, T.allFaint);
        return 'lose';
      }
      doSwitchSync(b, ev, nxt, true);
      b.skipFoe = true;
    }
    return null;
  };

  for (const [side, idx, uid] of order) {
    if (activeOf(b, side).uid !== uid) continue;
    if (side === 'foe' && b.skipFoe) continue;
    if (!alive(activeOf(b, side)) || !alive(activeOf(b, other(side)))) continue;
    doMoveSync(b, ev, side, idx, rng);
    const res = checkFaintsSync();
    if (res) {
      finish(b, res);
      return { state: b, events: ev, done: true, outcome: res };
    }
  }

  endOfTurnSync(b, ev, rng);
  const res = checkFaintsSync();
  if (res) {
    finish(b, res);
    return { state: b, events: ev, done: true, outcome: res };
  }
  return { state: b, events: ev, done: false, outcome: null };
}

function chooseAutoPlayerMove(b, rng) {
  const usable = usableMoves(b, 'player');
  if (!usable.length) return { type: 'move', idx: GATHER };
  const c = activeOf(b, 'player');
  let best = usable[0];
  let bs = -1;
  for (const i of usable) {
    const mv = MOVES[c.moves[i].id];
    let s = mv.pow > 0 ? estimateDamage(b, 'player', mv.id) : 3;
    if (mv.eff && mv.eff.heal && c.hp < statsOf(c).hp * 0.35) s = 32;
    if (mv.clearsField && b.field === mv.clearsField && !b.fieldCleared) s = 40;
    if (s > bs) {
      bs = s;
      best = i;
    }
  }
  if (rng() < 0.08 && usable.length > 1) return { type: 'move', idx: pick(usable, rng) };
  return { type: 'move', idx: best };
}

export function runAutoBattle(cfg = {}, rng = createRng(20261117)) {
  const b = createBattle(Object.assign({}, cfg, { rng }));
  let guard = 0;
  while (!b.done && guard < 200) {
    guard++;
    const act = chooseAutoPlayerMove(b, rng);
    stepBattle(b, act, rng);
  }
  if (!b.done) finish(b, 'lose');
  return {
    outcome: b.outcome,
    winner: b.outcome === 'win' || b.outcome === 'caught' ? 'player' : 'foe',
    turns: b.turn,
    state: b,
  };
}

// ---------------------------------------------------------------------------
// 带画面协程入口（由 src/battle/scene.js 注入 io 驱动动画与异步选择）
// ---------------------------------------------------------------------------
async function playEvents(ev, io) {
  for (const e of ev) {
    if (e.kind === 'text') await io.text(e.text);
    else if (e.kind === 'anim') await io.anim(e.anim, e.side, e.extra);
    else if (e.kind === 'hp') await io.hp(e.side, e.c, e.from, e.to);
    else if (e.kind === 'refresh') io.refresh();
  }
}

export async function runBattle(b, io, chooseFoeFn) {
  const rng = b._rng || Math.random;
  const foe0 = activeOf(b, 'foe');
  await io.anim('intro');
  if (b.kind === 'wild') {
    await io.text(fmt(T.wildAppear, { name: who(foe0) }));
  } else {
    await io.text(fmt(T.trainerChallenge, { title: b.trainer ? b.trainer.title : '对手' }));
    await io.text(fmt(T.trainerSend, { title: b.trainer ? b.trainer.title : '对手', name: who(foe0) }));
  }
  await io.anim('send', 'foe');
  if (b.field && FIELDS[b.field]) {
    await io.text(fmt(T.fieldIntro, { name: FIELDS[b.field].name, desc: FIELDS[b.field].desc }));
  }
  await io.text(fmt(T.playerSend, { name: who(activeOf(b, 'player')) }));
  await io.anim('send', 'player');

  for (;;) {
    b.turn++;
    const act = await io.chooseAction(b);
    const fAct = chooseFoeFn ? chooseFoeFn(b, rng) : defaultChooseFoe(b, rng);
    b.skipFoe = false;

    if (act.type === 'card') {
      const ev = [];
      useCardSync(b, ev, act.id);
      await playEvents(ev, io);
      b.turn--;
      continue;
    }

    if (act.type === 'run') {
      if (b.kind !== 'wild') {
        await io.text(b.trainer && b.trainer.boss ? T.cantRunBoss : T.cantRunTrainer);
        b.turn--;
        continue;
      }
      b.runTries++;
      const ps = effStat(b, 'player', 'spd');
      const fs = effStat(b, 'foe', 'spd');
      if (ps >= fs || rng() < 0.4 + 0.15 * b.runTries) {
        await io.text(T.runOk);
        return finish(b, 'run');
      }
      await io.text(T.runFail);
    } else if (act.type === 'item') {
      const ev = [];
      const r = useItemSync(b, ev, act, rng);
      await playEvents(ev, io);
      if (r === 'caught') return finish(b, 'caught');
      if (r === 'cancel') {
        b.turn--;
        continue;
      }
    } else if (act.type === 'switch') {
      const ev = [];
      doSwitchSync(b, ev, act.idx, false);
      await playEvents(ev, io);
    }

    setActs(b, { player: act, foe: fAct });
    const order = [];
    if (act.type === 'move') order.push(['player', act.idx, activeOf(b, 'player').uid]);
    order.push(['foe', fAct.idx, activeOf(b, 'foe').uid]);

    if (order.length === 2) {
      const pd = actKind(b, order[0][0]) === 'def';
      const fd = actKind(b, order[1][0]) === 'def';
      if (pd !== fd) {
        if (fd) order.reverse();
      } else {
        const me = activeOf(b, 'player');
        const ps = effStat(b, 'player', 'spd');
        const fs = effStat(b, 'foe', 'spd');
        const ambush = b.turn === 1 && ((b.trainer && b.trainer.boss) || ALL_SPECIES[activeOf(b, 'foe').sp]?.legend) && hasValue(me, 'ambush');
        if (ambush) {
          const ev = [];
          maybeValueSay(b, ev, me, 'ambush', T.valueAmbush);
          await playEvents(ev, io);
        } else if (fs > ps || (fs === ps && rng() < 0.5)) {
          order.reverse();
        }
      }
    }

    const handleFaints = async () => {
      const foe = activeOf(b, 'foe');
      if (!alive(foe) && !foe._fainted) {
        foe._fainted = true;
        await io.anim('faint', 'foe');
        await io.text(fmt(T.faintFoe, { name: who(foe) }));
        const ev = [];
        const plans = awardExpPlans(b, ev, foe);
        await playEvents(ev, io);
        for (const p of plans) {
          await gainExp(p.dino, p.amount, io, p.isActive, p.cap);
        }
        const next = b.foe.party.findIndex(alive);
        if (next < 0) {
          if (b.kind === 'trainer' && b.trainer) {
            await io.text(fmt(T.trainerWin, { title: b.trainer.title }));
            b.moneyWon = b.trainer.money || 0;
            if (b.moneyWon) await io.text(fmt(T.trainerMoney, { money: b.moneyWon }));
          }
          return 'win';
        }
        b.foe.active = next;
        b.vol.foe = freshVol();
        b.skipFoe = true;
        await io.text(fmt(T.trainerSendNext, { title: b.trainer ? b.trainer.title : '对方', name: who(activeOf(b, 'foe')) }));
        await io.anim('send', 'foe');
        b.participants = new Set([b.player.active]);
      }
      const me = activeOf(b, 'player');
      if (!alive(me) && !me._fainted) {
        me._fainted = true;
        await io.anim('faint', 'player');
        await io.text(fmt(T.faintPlayer, { name: who(me) }));
        if (!b.player.party.some(alive)) {
          await io.text(T.allFaint);
          return 'lose';
        }
        const idx = await io.chooseSwitch(b, true);
        const ev = [];
        doSwitchSync(b, ev, idx, true);
        await playEvents(ev, io);
        b.skipFoe = true;
      }
      return null;
    };

    for (const [side, idx, uid] of order) {
      if (activeOf(b, side).uid !== uid) continue;
      if (side === 'foe' && b.skipFoe) continue;
      if (!alive(activeOf(b, side)) || !alive(activeOf(b, other(side)))) continue;
      const ev = [];
      doMoveSync(b, ev, side, idx, rng);
      await playEvents(ev, io);
      const r = await handleFaints();
      if (r) return finish(b, r);
    }

    const eotEv = [];
    endOfTurnSync(b, eotEv, rng);
    await playEvents(eotEv, io);
    const r = await handleFaints();
    if (r) return finish(b, r);
  }
}

// 点亮《裂隙博物手札》词条（每个招式一生只点亮一条）
const noteOriginMap = new Map();
export function noteOrigin(moveId) {
  if (!noteOriginMap.size) {
    for (const id of FIELD_NOTE_ORDER) {
      const n = FIELD_NOTES[id];
      noteOriginMap.set(id, n.type);
    }
  }
  const mv = MOVES[moveId];
  return mv ? mv.type : 'strike';
}

export function lightFieldNotes(lit = {}, spent = {}, moveIds = []) {
  const out = [];
  for (const m of moveIds) {
    const mv = MOVES[m];
    if (!mv || spent[m]) continue;
    const ty = mv.type === 'care' ? 'strike' : mv.type;
    let id = FIELD_NOTE_ORDER.find((x) => !lit[x] && FIELD_NOTES[x].type === ty);
    if (!id) id = FIELD_NOTE_ORDER.find((x) => !lit[x]);
    if (!id) continue;
    lit[id] = true;
    spent[m] = id;
    out.push(id);
  }
  return out;
}
