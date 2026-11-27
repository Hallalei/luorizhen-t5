#!/usr/bin/env node
// 对战规则的对照测试：同一批开局、同一个种子，JS 原文（port-src/battle/engine.js + ai.js）
// 和 C（core/src/battle.c）各打一遍，逐个事件比文字、动画、体力，最后比结局。
//
// 用法：node tools/battle-diff/run.mjs [每类开局几个种子，默认 40]
// 它会：生成 specs.txt → JS 打一遍写 js.log → 编译 C 版（cc）打一遍写 c.log → 逐场比。
// 产物都写在 tools/battle-diff/out/（不进仓库）。
//
// 三种打法：
//   1  engine.js runAutoBattle 那样：我方按估算伤害挑招，对方用 engine.js 的简单挑法，累趴自动换
//   2  对方用 ai.js（游戏里用的），我方混着换龙、喂药、甩套索、撤退、硬顶、亮口诀卡
//   3  同 2，但 C 版不自动换人，停下来等选人（选第一只能打的），结果应该和 2 一样
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = dirname(fileURLToPath(import.meta.url));
const ROOT = join(HERE, '../..');
const SRC = join(ROOT, 'port-src');
const OUT = join(HERE, 'out');
mkdirSync(OUT, { recursive: true });

const E = await import(join(SRC, 'battle/engine.js'));
const { chooseFoeAction } = await import(join(SRC, 'battle/ai.js'));
const { createRng } = await import(join(SRC, 'engine/util.js'));
const D = await import(join(SRC, 'data/dinos/index.js'));
const { ITEMS } = await import(join(SRC, 'data/items.js'));
const { TRAINERS } = await import(join(SRC, 'data/townsfolk/trainers.js'));
const { NUM } = await import(join(SRC, 'data/config.js'));

const PER = +(process.argv[2] || 40);
const SP = D.SPECIES_ORDER;
const MV = Object.keys(D.MOVES);
const IT = Object.keys(ITEMS).filter((id) => ITEMS[id].use);
const TR = Object.keys(TRAINERS);
const FD = Object.keys(D.FIELDS);
const AR = Object.keys(D.ARCH);
const CD = D.CARDS.map((c) => c.id);
const ST = Object.keys(D.STATUS);
const GYM = ['gym1boss', 'gym2boss', 'hkgboss', 'szmboss', 'szrboss', 'sz_l1', 'sz_l2'];
const FIELDS5 = ['storm_marsh', 'tar_pit', 'echo_canyon', 'gastrolith_flat', 'volcanic_rift'];

// ---------- 生成开局 ----------
function genSpecs() {
  const out = [];
  const nonLegend = SP.filter((s) => !D.ALL_SPECIES[s].legend);
  const legends = SP.filter((s) => D.ALL_SPECIES[s].legend);
  const evo = (lv) => (lv >= 22 ? 3 : lv >= 14 ? 2 : lv >= 8 ? 1 : 0);
  for (let fam = 0; fam < 8; fam++) {
    for (let k = 0; k < PER; k++) {
      const g = createRng(fam * 100003 + k * 7919 + 17);
      const ri = (a, b) => a + Math.floor(g() * (b - a + 1));
      const pk = (arr) => arr[Math.floor(g() * arr.length)];
      const mkP = (sp, lv) => {
        const s = D.ALL_SPECIES[sp];
        const form = s.legend ? 3 : evo(lv);
        const br = s.branches && g() < 0.8 ? ri(0, s.branches.options.length - 1) : 255;
        const arch = g() < 0.6 ? ri(0, AR.length - 1) : 255;
        return [SP.indexOf(sp), lv, form, br, arch];
      };
      const spec = {
        seed: (fam * 1000003 + k * 104729 + 12345) >>> 0,
        kind: 0, trainer: 255, field: 255, legendCap: -1,
        expMul: pk([1, 1, 1.5, 0.5]),
        cards: ri(0, 15) & ri(0, 15),
        innov: g() < 0.7 ? 1 : 0,
        bag: IT.map(() => (g() < 0.7 ? ri(0, 4) : 0)),
        party: [], foes: [],
      };
      if (fam === 0) {
        spec.party.push(mkP(pk(['parasaur', 'spino', 'tapejara']), ri(5, 8)));
        const r = pk(D.ENCOUNTERS.wild1.table);
        spec.foes.push([SP.indexOf(r[0]), ri(r[2], r[3])]);
      } else if (fam === 1) {
        for (let i = 0; i < 3; i++) spec.party.push(mkP(pk(nonLegend), ri(12, 22)));
        const r = pk(pk([D.ENCOUNTERS.route2, D.ENCOUNTERS.hk_beach, D.ENCOUNTERS.sz_market]).table);
        spec.foes.push([SP.indexOf(r[0]), ri(r[2], r[3])]);
      } else if (fam === 2 || fam === 5) {
        const pool = TR.filter((t) => !TRAINERS[t].boss);
        const t = pk(pool);
        const avg = Math.round(TRAINERS[t].party.reduce((a, [, l]) => a + l, 0) / TRAINERS[t].party.length);
        spec.kind = 1;
        spec.trainer = TR.indexOf(t);
        const n = ri(2, 4);
        for (let i = 0; i < n; i++) spec.party.push(mkP(pk(nonLegend), Math.min(50, avg + ri(0, 4))));
        if (fam === 5) spec.field = FD.indexOf(pk(FIELDS5));
      } else if (fam === 3) {
        const t = pk(GYM);
        const top = Math.max(...TRAINERS[t].party.map(([, l]) => l));
        spec.kind = 2;
        spec.trainer = TR.indexOf(t);
        for (let i = 0; i < 4; i++) spec.party.push(mkP(pk(nonLegend), Math.min(50, top + ri(-1, 3))));
      } else if (fam === 4) {
        const lv = ri(30, 45);
        spec.foes.push([SP.indexOf(pk(legends)), lv]);
        for (let i = 0; i < 6; i++) spec.party.push(mkP(g() < 0.2 ? pk(legends) : pk(nonLegend), Math.min(50, lv + ri(-4, 4))));
        spec.legendCap = pk([-1, 35, 45]);
      } else if (fam === 6) {
        const n = ri(2, 3);
        for (let i = 0; i < n; i++) {
          const r = pk(D.ENCOUNTERS.wild1.table);
          spec.foes.push([SP.indexOf(r[0]), ri(r[2], r[3] + 4)]);
        }
        for (let i = 0; i < ri(1, 3); i++) spec.party.push(mkP(pk(nonLegend), ri(6, 12)));
        if (g() < 0.5) spec.field = FD.indexOf(pk(FIELDS5));
      } else if (fam === 7) {
        // 前几类很少碰到的招：沥青缠爪（掘奔龙 26 级）、藤蔓缠绕（北票龙 33 级）、卡尼雷击（棘龙 30 级）
        const RARE = [['oryctodromeus', 28], ['beipiaosaurus', 34], ['spino', 32]];
        for (const [sp, lv] of RARE) spec.party.push(mkP(sp, lv + ri(0, 6)));
        const [sp, lv] = pk(RARE);
        spec.foes.push([SP.indexOf(sp), lv + ri(0, 4)]);
        if (g() < 0.5) spec.field = FD.indexOf(pk(FIELDS5));
      }
      out.push(spec);
    }
  }
  return out;
}

const specLine = (mode, s) =>
  [mode, s.seed, s.kind, s.trainer, s.field, s.legendCap, s.expMul, s.cards, s.innov, ...s.bag,
    s.party.length, ...s.party.flat(), s.foes.length, ...s.foes.flat()].join(' ');

// ---------- JS 一路 ----------
const KIND = ['wild', 'trainer', 'gym'];
function makeCfg(s, rng) {
  const party = s.party.map(([sp, lv, form, br, arch]) => {
    const spId = SP[sp];
    const brs = D.ALL_SPECIES[spId].branches;
    return E.makeDino(spId, lv, { form, br: br !== 255 && brs ? brs.options[br].id : undefined, arch: arch !== 255 ? AR[arch] : undefined });
  });
  const trainer = s.trainer !== 255 ? TRAINERS[TR[s.trainer]] : null;
  const foes = s.foes.length ? s.foes.map(([sp, lv]) => [SP[sp], lv]) : trainer.party;
  const bag = {};
  IT.forEach((id, i) => (bag[id] = s.bag[i]));
  return {
    kind: KIND[s.kind], trainer, field: s.field !== 255 ? FD[s.field] : null, party, foes, bag,
    legendCap: s.legendCap < 0 ? null : s.legendCap, expMul: s.expMul,
    cards: CD.filter((_, i) => s.cards >> i & 1), innov: s.innov ? {} : null, rng,
  };
}

// engine.js chooseAutoPlayerMove 的原样抄写（它没导出）
function chooseAutoPlayerMove(b, rng) {
  const usable = E.usableMoves(b, 'player');
  if (!usable.length) return { type: 'move', idx: -1 };
  const c = E.activeOf(b, 'player');
  let best = usable[0];
  let bs = -1;
  for (const i of usable) {
    const mv = D.MOVES[c.moves[i].id];
    let s = mv.pow > 0 ? E.estimateDamage(b, 'player', mv.id) : 3;
    if (mv.eff && mv.eff.heal && c.hp < E.statsOf(c).hp * 0.35) s = 32;
    if (mv.clearsField && b.field === mv.clearsField && !b.fieldCleared) s = 40;
    if (s > bs) { bs = s; best = i; }
  }
  if (rng() < 0.08 && usable.length > 1) return { type: 'move', idx: usable[Math.floor(rng() * usable.length)] };
  return { type: 'move', idx: best };
}

// 打法 2 的我方：C 那边 battle_diff.c 的 policy() 照这个写
function policy(b, rng) {
  const r = rng();
  const me = E.activeOf(b, 'player');
  if (r < 0.05) {
    const id = CD.find((x) => b.cards.includes(x) && !b.cardsUsed.has(x));
    if (id) return { type: 'card', id };
  } else if (r < 0.12) {
    const i = b.player.party.findIndex((c, i) => i !== b.player.active && E.alive(c));
    if (i >= 0) return { type: 'switch', idx: i };
  } else if (r < 0.18) {
    if (me.hp < E.statsOf(me).hp) {
      const id = IT.find((x) => ITEMS[x].use === 'heal' && b.bag[x] > 0);
      if (id) return { type: 'item', id };
    }
  } else if (r < 0.22) {
    if (me.status && b.bag.reboot > 0) return { type: 'item', id: 'reboot' };
  } else if (r < 0.3) {
    const id = IT.find((x) => ITEMS[x].use === 'catch' && b.bag[x] > 0);
    if (id) return { type: 'item', id };
  } else if (r < 0.32) {
    return { type: 'run' };
  } else if (r < 0.37) {
    if (E.movePreview(b, 'player', -2).usable) return { type: 'move', idx: -2 };
  }
  return chooseAutoPlayerMove(b, rng);
}

// 离线版改过的说法（招式名、几句战斗文字）：JS 那边的字先换成新说法再比，见 tools/battle-words.json
const WORDS = JSON.parse(readFileSync(join(HERE, '../battle-words.json'), 'utf8'));
const RENAME = [...Object.entries(WORDS['战斗文字']), ...Object.entries(WORDS['招式'])].sort((x, y) => y[0].length - x[0].length);
const renamed = (t) => { t = t.replace(/嵴/g, '脊'); for (const [o, n] of RENAME) t = t.replaceAll(o, n); return t; };
const r2 = (x) => Math.round(x * 100);
function evLine(e) {
  if (e.kind === 'text') return 'T ' + renamed(e.text);
  if (e.kind === 'hp') return `H ${e.side} ${e.from} ${e.to}`;
  if (e.kind === 'refresh') return 'R';
  const x = e.extra;
  let ex = '';
  switch (e.anim) {
    case 'attack': case 'buff': ex = x.id; break;
    case 'hit': ex = `${x.dmg} ${r2(x.mult)} ${x.crit ? 1 : 0}`; break;
    case 'stat': ex = x ? 1 : 0; break;
    case 'status': case 'mark': ex = x; break;
    case 'guard': ex = `${x.ok ? 1 : 0} ${x.move.id}`; break;
    case 'spirit': ex = x.name; break;
    case 'card': ex = x.id; break;
    case 'catch': ex = `${x.shakes} ${x.ok ? 1 : 0}`; break;
  }
  return `A ${e.anim} ${e.side} ${ex}`.trimEnd();
}

function endLine(b) {
  const p = b.player.party.map((c) => `${c.hp}/${c.level}/${c.exp}/${c.en}/${c.moves.map((m) => m.id).join(',')}`).join(' ');
  const f = b.foe.party.map((c) => `${c.hp}/${c.en}`).join(' ');
  const bag = IT.map((id) => b.bag[id] | 0).join(',');
  const innov = b.innov ? Object.keys(b.innov).sort().map((k) => `${k}:${[...b.innov[k]].sort().join('+')}`).join(';') : '-';
  const caught = b.caught ? b.caught.sp : '-';
  return `E ${b.outcome} turn=${b.turn} money=${b.moneyWon} caught=${caught} hits=${b.log.hits} sharp=${b.log.sharp} bag=${bag} innov=${innov} | ${p} | ${f}`;
}

let maxEv = 0;
function runJs(mode, s) {
  let draws = 0;
  // 查询函数对照：画面在 runBattle 里是先 turn++ 再查，所以这里也先加一
  const query = (b) => {
    const out = ['Q'];
    b.turn++;
    for (const side of ['player', 'foe']) {
      const n = E.activeOf(b, side).moves.length;
      for (let i = -2; i < n; i++) {
        const p = E.movePreview(b, side, i);
        out.push(p ? `${p.cost}/${p.kind}/${p.why || 'ok'}/${Math.round(p.mult * 1000)}` : 'null');
      }
    }
    out.push(E.firstMover(b));
    b.turn--;
    return out.join(' ');
  };
  const base = createRng(s.seed);
  const rng = () => (draws++, base());
  const b = E.createBattle(makeCfg(s, rng));
  const L = [];
  let guard = 0;
  while (!b.done && guard < 200) {
    guard++;
    let act, res;
    if (mode === 1) {
      act = chooseAutoPlayerMove(b, rng);
      res = E.stepBattle(b, act, rng);
    } else {
      L.push(query(b));
      act = policy(b, rng);
      b.turn++;
      const f = chooseFoeAction(b, rng);
      b.turn--;
      res = E.stepBattle(b, act, rng, f);
    }
    L.push(`S ${b.turn} ${draws}`);
    maxEv = Math.max(maxEv, res.events.length);
    for (const e of res.events) L.push(evLine(e));
  }
  if (!b.done) b.outcome = 'lose', b.done = true;
  L.push(endLine(b));
  // 自己的循环和 runAutoBattle 本尊比一次，防止抄错
  if (mode === 1) {
    const re = makeCfg(s, null);
    const a = E.runAutoBattle(re, createRng(s.seed));
    if (a.outcome !== b.outcome || a.turns !== b.turn) throw new Error(`runAutoBattle 对不上 seed=${s.seed}`);
  }
  return L;
}

// ---------- 跑 ----------
const specs = genSpecs();
const lines = [];
for (const mode of [1, 2, 3]) for (const s of specs) lines.push(specLine(mode, s));
writeFileSync(join(OUT, 'specs.txt'), lines.join('\n') + '\n');

const jsOut = [];
// 导出时把「嵴」换成了「脊」（像素字库没有这个字），比之前 JS 这边也换掉
for (const mode of [1, 2, 3]) for (const s of specs) jsOut.push(runJs(mode === 3 ? 2 : mode, s).map((l) => l.replace(/嵴/g, '脊')));

const exe = join(OUT, 'battle_diff');
execFileSync('cc', ['-std=c99', '-O2', '-Wall', '-Wextra', '-ffp-contract=off', `-I${join(ROOT, 'core/include')}`,
  join(HERE, 'battle_diff.c'), join(ROOT, 'core/src/battle.c'), join(ROOT, 'core/data/dinos.c'), '-lm', '-o', exe], { stdio: 'inherit' });
const cText = execFileSync(exe, [join(OUT, 'specs.txt')], { maxBuffer: 1 << 30 }).toString();
const cOut = cText.split('\n@@\n').map((x) => x.split('\n').filter((l) => l.length));
const meta = cOut.pop();

let ok = 0;
const fails = [];
const byMode = { 1: [0, 0], 2: [0, 0], 3: [0, 0] };
const outcomes = {};
jsOut.forEach((js, i) => {
  const mode = Math.floor(i / specs.length) + 1;
  const c = cOut[i] || [];
  // 打法 3 的 C 会多出「停下等换人」的步：把步号行去掉再比
  const norm = (arr) => (mode === 3 ? arr.filter((l) => !l.startsWith('S ')) : arr);
  const a = norm(js), bb = norm(c);
  let k = 0;
  while (k < a.length && k < bb.length && a[k] === bb[k]) k++;
  byMode[mode][1]++;
  const end = js[js.length - 1].split(' ')[1];
  outcomes[`${mode}:${end}`] = (outcomes[`${mode}:${end}`] || 0) + 1;
  if (k === a.length && k === bb.length) {
    ok++;
    byMode[mode][0]++;
  } else {
    fails.push({ i, mode, seed: specs[i % specs.length].seed, k, js: a.slice(Math.max(0, k - 3), k + 3), c: bb.slice(Math.max(0, k - 3), k + 3) });
  }
});
writeFileSync(join(OUT, 'js.log'), jsOut.map((x) => x.join('\n')).join('\n@@\n'));
writeFileSync(join(OUT, 'c.log'), cText);
console.log(`对上 ${ok}/${jsOut.length} 场（每类开局 ${PER} 个种子 × 8 类 × 3 种打法）`);
for (const m of [1, 2, 3]) console.log(`  打法 ${m}：${byMode[m][0]}/${byMode[m][1]}`);
console.log('  结局分布：' + Object.entries(outcomes).map(([k, v]) => `${k}=${v}`).join(' '));
console.log(`  JS 一步最多 ${maxEv} 个事件；${meta.join('；')}`);
for (const f of fails.slice(0, 5)) {
  console.log(`\n不一样：第 ${f.i} 场 打法 ${f.mode} seed=${f.seed} 第 ${f.k} 行`);
  console.log('  JS: ' + f.js.join('\n      '));
  console.log('  C : ' + f.c.join('\n      '));
}
process.exit(fails.length ? 1 : 0);
