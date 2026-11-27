import { pick } from '../engine/util.js';
import { NUM } from '../data/config.js';
import { MOVES } from '../data/dinos/moves.js';
import { ALL_SPECIES } from '../data/dinos/index.js';
import {
  activeOf,
  statsOf,
  usableMoves,
  guardCooling,
  estimateDamage,
  typeMult,
  costOf,
} from './engine.js';

const GATHER = -1;

function inBossPhase2(b, foe) {
  const sp = ALL_SPECIES[foe.sp];
  if (!sp || !sp.phases || !b.phasesDone) return false;
  for (let i = 1; i < sp.phases.length; i++) {
    if (b.phasesDone.has(`${foe.uid}:${i}`)) return true;
  }
  return false;
}

function scoreMove(b, foe, me, moveId, phase2) {
  const mv = MOVES[moveId];
  if (!mv) return 0;
  const maxHp = statsOf(foe).hp;
  const eff = mv.eff || {};

  if (mv.pow > 0) {
    let s = estimateDamage(b, 'foe', moveId);
    const mult = typeMult(foe, me, mv);
    if (mult >= 2) s *= 1.15;
    if (s >= me.hp) s += 40;
    if (phase2 && mv.pow >= 80) s += 12;
    return Math.max(2, s);
  }

  let s = 4;
  if (eff.heal) {
    const r = foe.hp / Math.max(1, maxHp);
    if (r < 0.35) s = 38;
    else if (r < 0.55) s = 18;
    else if (r > 0.78) s = 0;
    else s = 6;
  }
  if (eff.status) {
    s = me.status ? 0 : 18;
  }
  if (eff.selfBoost) {
    const bo = b.vol.foe.boosts;
    let room = 0;
    for (const k in eff.selfBoost) {
      if (eff.selfBoost[k] > 0 && (bo[k] || 0) < 2) room++;
    }
    s = room ? 12 * room : 0;
  }
  if (eff.foeBoost) {
    const bo = b.vol.player.boosts;
    let room = 0;
    for (const k in eff.foeBoost) {
      if (eff.foeBoost[k] < 0 && (bo[k] || 0) > -2) room++;
    }
    s = room ? 10 * room : 0;
  }
  if (eff.clearFoeBoosts) {
    const bo = b.vol.player.boosts;
    const sum = Object.values(bo).reduce((a, v) => a + (v > 0 ? v : 0), 0);
    s = sum >= 2 ? 16 : 0;
  }
  if (eff.foeMark) {
    s = b.marks.player[eff.foeMark] > 0 ? 1 : 14;
  }
  if (eff.selfMark || (mv.appliesMark && mv.appliesMark.side !== 'foe')) {
    const mid = eff.selfMark || mv.appliesMark.id;
    s = b.marks.foe[mid] > 0 ? 1 : 13;
  }
  if (eff.lock) s = Math.max(s, 12);
  if (eff.drainPP) s = Math.max(s, (me.en | 0) >= 3 ? 13 : 2);
  return s;
}

export function chooseFoeAction(state, rng = (state && state._rng) || Math.random) {
  const b = state;
  const foe = activeOf(b, 'foe');
  const me = activeOf(b, 'player');
  const usable = usableMoves(b, 'foe');

  if (!usable.length) {
    return { type: 'move', idx: GATHER };
  }

  const aiCfg = NUM.battle.ai || { guardWild: 0.12, guardTrainer: 0.25 };
  const phase2 = inBossPhase2(b, foe);
  const guards = [];
  const others = [];

  for (const i of usable) {
    const id = foe.moves[i].id;
    if (MOVES[id] && MOVES[id].guard) guards.push(i);
    else others.push(i);
  }

  // 若对方处于嗜睡或零元气，没必要空防
  const playerThreat = (!me.status || me.status.id !== 'drowse') && usableMoves(b, 'player').some((i) => {
    const mv = MOVES[me.moves[i].id];
    return mv && mv.pow > 0;
  });

  if (guards.length && !guardCooling(b, 'foe') && playerThreat) {
    let gProb = b.kind === 'wild' ? aiCfg.guardWild : aiCfg.guardTrainer;
    if (phase2) gProb += 0.08;
    if (foe.hp < statsOf(foe).hp * 0.4) gProb += 0.08;
    if (rng() < gProb) {
      return { type: 'move', idx: pick(guards, rng) };
    }
  }

  const pool = others.length ? others : usable;
  let bestIdx = pool[0];
  let bestScore = -1;
  for (const i of pool) {
    const s = scoreMove(b, foe, me, foe.moves[i].id, phase2);
    if (s > bestScore) {
      bestScore = s;
      bestIdx = i;
    }
  }

  // 能量过低且只有低分变化招时，偶而喘气回元气
  const maxCostNeeded = foe.moves.reduce((m, x) => Math.max(m, costOf(b, 'foe', x.id)), 0);
  if (bestScore <= 4 && (foe.en | 0) < Math.min(NUM.battle.enMax, maxCostNeeded) && rng() < 0.45) {
    return { type: 'move', idx: GATHER };
  }

  const noise = b.kind === 'wild' ? 0.16 : 0.08;
  if (rng() < noise && pool.length > 1) {
    return { type: 'move', idx: pick(pool, rng) };
  }
  return { type: 'move', idx: bestIdx };
}
