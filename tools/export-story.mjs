#!/usr/bin/env node
// 把原版剧情脚本（port-src/data/story）编成 C 的指令表，写到 core/data/story.c 和 core/include/df_story_data.h。
// 编法：脚本树在这里摊平成一串指令，if/选项/问句/输赢都变成跳转，call 直接展开、$sp 当场换掉，
// 所以 C 那边只要一个指令位置就能接着跑（见 core/src/story.c）。
// 只导出 20 张图上的人（talk）、能点的东西（objects、spots）、踩上去的格子（triggers）用得到的脚本。
// 用法：node tools/export-story.mjs
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const { loadRewrite, DEL } = await import('./rewrite.mjs');
const RW = loadRewrite(ROOT, 'story');
// 离线版改过名的招式：台词里提到旧名字的一律换成新名字（见 tools/battle-words.json）
const MOVE_RENAME = Object.entries(JSON.parse(readFileSync(join(ROOT, 'tools/battle-words.json'), 'utf8'))['招式'])
  .sort((x, y) => y[0].length - x[0].length);
const imp = (p) => import(join(ROOT, 'port-src', p));
const { MAPS } = await imp('data/maps/index.js');
const { STORY } = await imp('data/story/index.js');
const { ITEMS } = await imp('data/items.js');
const { ALL_SPECIES } = await imp('data/dinos/index.js');
const tf = await imp('data/townsfolk/index.js');
const TOWNSFOLK = tf.TOWNSFOLK;

// 对战数据的编号照 df_dinos.h（tools/export-dinos.mjs 生成）
const DINOS_H = readFileSync(join(ROOT, 'core/include/df_dinos.h'), 'utf8');
function enumOf(prefix) {
  const out = {};
  for (const m of DINOS_H.matchAll(new RegExp(`DF_${prefix}_([A-Z0-9_]+) = (\\d+)`, 'g'))) out[m[1]] = +m[2];
  return out;
}
const SP = enumOf('SP'), MV = enumOf('MV'), ITEM = enumOf('ITEM'), TR = enumOf('TR'), BADGE = enumOf('BADGE');
const up = (id) => id.toUpperCase();
function need(table, kind, id) {
  if (!(up(id) in table)) throw new Error(`${kind} ${id} 在 df_dinos.h 里没有`);
  return `DF_${kind}_${up(id)}`;
}

// 有木牌头像的镇民（core/data/talk.c 的 DF_FOLK），说话时显示头像；其他人在句子前面加名字
const FOLK = ['xiaoman', 'atuo', 'maisui', 'jiutong', 'laojiang', 'chengtuo', 'mianshen'];
const NAME_TO_ID = Object.fromEntries(Object.entries(TOWNSFOLK).map(([id, p]) => [p.name, id]));
const DIR = { down: 0, left: 1, right: 2, up: 3 };
const EMOTE = { '♪': 19, '...': 20, '?': 20, '♥': 21, '!': 22 };

// 原版要农场、钓鱼、好感系统的那些，离线版换成一段话
const ACT_TEXT = {
  bundles: '镇公告栏上贴着几张修缮清单：驿道、垂钓台、谷仓屋顶，墨迹还没干透。',
  helpBoard: '木板上贴着一张旧通缉令：专偷龙蛋的贼，悬赏五百银元。纸都发黄了。',
  calendar: '墙上挂着手撕日历，有人用红笔圈了个日子，旁边写着「西线通车？」，又打了个问号。',
};
const ACT_SKIP = new Set(['saveNow', 'lostCheck', 'restChair', 'giveEgg']);
const ACT_KIND = { healParty: 'HEAL', trainMenu: 'TRAIN', shuttle: 'SHUTTLE', evolveCheck: 'EVOLVE', archTodo: 'ARCH', openShop: 'SHOP' };
// 能点的东西里，原版不走剧情脚本的
const RUN_TEXT = {
  'shop.window:ranch_barn': '谷仓的买卖窗口关着，棉婶在里头忙着给小龙添草料。',
  'shop.window:inn_stove': '大铜锅咕嘟咕嘟滚着热汤，麦穗在锅边忙着撇浮沫。',
  'shop.window:tea_stall': '茶摊上摆着一排粗陶碗，壶嘴还冒着热气。',
  'shop.window:hk_qbl': '铺子的门板上着，门缝里飘出一股海盐味。',
  'shop.window:sz_czf': '铺子的门板上着，柜台上落了一层红砂。',
};
const SHOP_OPEN = new Set(['mart', 'cart']); // 这两家卖对战道具
const NOOP = new Set(['shake', 'fade']);

const bad = [];
const cstr = (s) => (s == null ? 'NULL' : JSON.stringify(s));
function text(s, vars) {
  let t = String(s).replace(/\{me\}/g, '旅人');
  for (const k in vars || {}) {
    const v = vars[k];
    t = t.replaceAll('$' + k, k === 'sp' && ALL_SPECIES[v] ? ALL_SPECIES[v].name : String(v));
  }
  if (/\$[a-z]/.test(t)) throw new Error('没换掉的变量：' + t);
  t = RW.rw(t);
  for (const [o, n] of MOVE_RENAME) t = t.replaceAll(o, n);
  if (/涂鸦|tuya/i.test(t)) bad.push(t);
  return t;
}
const val = (v, vars) => (typeof v === 'string' && v.startsWith('$') ? vars[v.slice(1)] : v);

// ---------- 标记位 ----------
const FLAGS = [];
const flagIdx = (name) => {
  if (name.startsWith('tr_') || name.startsWith('badge_')) throw new Error('标记位不该是 ' + name);
  let i = FLAGS.indexOf(name);
  if (i < 0) { i = FLAGS.length; FLAGS.push(name); }
  return i;
};

// ---------- 条件：逆波兰，一个 int16 高 4 位是种类 ----------
const C = { FLAG: 1, BADGE: 2, BADGES: 3, TEST: 4, NOT: 5, AND: 6, OR: 7, TR: 8 };
const TESTS = ['hasEgg', 'bundle:fish', 'bundle:net', 'can:gym', 'archTodo'];
const conds = [];
function condCode(c, out) {
  const k = (kind, v = 0) => out.push((kind << 12) | v);
  if (typeof c === 'string') c = { flag: c };
  if (c.flag) {
    if (c.flag.startsWith('tr_')) k(C.TR, TR[need(TR, 'TR', c.flag.slice(3)) && up(c.flag.slice(3))]);
    else k(C.FLAG, flagIdx(c.flag));
  } else if (c.badge) k(C.BADGE, BADGE[up(c.badge)] ?? (() => { throw new Error('星章 ' + c.badge); })());
  else if (c.badges != null) k(C.BADGES, c.badges);
  else if (c.test) { const t = TESTS.indexOf(c.test); if (t < 0) throw new Error('test ' + c.test); k(C.TEST, t); }
  else if (c.not) { condCode(c.not, out); k(C.NOT); }
  else if (c.all) { c.all.forEach((x) => condCode(x, out)); k(C.AND, c.all.length); }
  else if (c.any) { c.any.forEach((x) => condCode(x, out)); k(C.OR, c.any.length); }
  else throw new Error('条件 ' + JSON.stringify(c));
}
function cond(c) {
  const out = [];
  condCode(c, out);
  out.push(0);
  const key = out.join(',');
  let i = conds.findIndex((x) => x.key === key);
  if (i < 0) { i = conds.length; conds.push({ key, out }); }
  return `C${i}`;
}

// ---------- 指令 ----------
// {op, a, b, n, j, s, who, c}；j 先是标签名，最后换成下标
const OPS = [];
let labelN = 0;
const labels = {};
const newLabel = () => `L${labelN++}`;
const mark = (l) => { labels[l] = OPS.length; };
const emit = (op, f = {}) => OPS.push({ op, ...f });
let maxLabel = '';

function say(who, msg, vars) {
  const all = text(msg, vars);
  if (all === DEL) return;
  const pages = all.split('｜').map((x) => x.trim()).filter(Boolean);
  for (const t of pages.slice(0, -1)) say1(who, t);
  return say1(who, pages[pages.length - 1]);
}
function say1(who, t) {
  if (!who) return emit('SAY', { s: t });
  if (who === 'me') return emit('SAY', { s: `旅人：${t}` });
  const id = NAME_TO_ID[who] || (TOWNSFOLK[who] ? who : null);
  if (id && FOLK.includes(id)) return emit('SAY', { who: id, s: t });
  return emit('SAY', { s: `${(id && TOWNSFOLK[id].name) || who}：${t}` });
}

function list(steps, vars, depth) {
  for (const s of steps || []) one(s, vars, depth);
}
function one(s, vars, depth) {
  if (s.end) return emit('END');
  if (s.if) {
    const els = newLabel(), done = newLabel();
    emit('JNOT', { c: cond(s.if), j: els });
    list(s.then, vars, depth);
    if (s.else) emit('JMP', { j: done });
    mark(els);
    list(s.else, vars, depth);
    mark(done);
    return;
  }
  if (s.call) {
    if (depth > 6) throw new Error('call 套太深 ' + s.call);
    if (!STORY[s.call]) throw new Error('没有脚本 ' + s.call);
    return list(STORY[s.call], { ...vars, ...(s.with || {}) }, depth + 1);
  }
  if (s.choices) {
    /* 问句写在选项框的标题上（最多三行，约 50 字），这样挑的时候还看得见问的是什么；
       改写表把问句拆成几页的，前几页照常说，最后一页当标题 */
    let title = s.title ? text(s.title, vars) : null;
    if (s.prompt) {
      const pages = text(s.prompt, vars).split('｜').map((x) => x.trim()).filter(Boolean);
      const last = pages.pop();
      for (const pg of pages) say1(null, pg);
      if ([...last].length <= 48 && !title) title = last;
      else say1(null, last);
    }
    const labs = s.choices.map(() => newLabel()), done = newLabel();
    emit('MENU', { n: s.choices.length, s: title });
    s.choices.forEach((ch, i) => {
      const l = text(ch.label || ch.text || '…', vars);
      if ([...l].length > [...maxLabel].length) maxLabel = l;
      emit('CHOICE', { s: l, j: labs[i] });
    });
    s.choices.forEach((ch, i) => {
      mark(labs[i]);
      if (ch.flag) emit('SET', { n: flagIdx(ch.flag) });
      if (ch.set) emit('SET', { n: flagIdx(ch.set) });
      if (ch.give) give(ch.give, ch.n || 1, vars);
      list(ch.steps, vars, depth);
      emit('JMP', { j: done });
    });
    mark(done);
    return;
  }
  if (s.say) return say(s.who, s.say, vars);
  if (s.note) return say(null, s.note, vars);
  if (s.prompt) return say(null, s.prompt, vars);
  if (s.ask) {
    const no = newLabel(), done = newLabel();
    emit('ASK', { s: text(s.ask, vars), j: no });
    list(s.yes, vars, depth);
    emit('JMP', { j: done });
    mark(no);
    list(s.no, vars, depth);
    mark(done);
    return;
  }
  if (s.set) {
    if (s.to !== undefined) {
      if (s.set !== 'starter') throw new Error('set to 只认 starter');
      return emit('STARTER', { n: need(SP, 'SP', val(s.to, vars)) });
    }
    return emit('SET', { n: flagIdx(s.set) });
  }
  if (s.give) return give(val(s.give, vars), s.n || 1, vars);
  if (s.dino) return emit('DINO', { n: need(SP, 'SP', val(s.dino, vars)), a: s.level || 5 });
  if (s.teach) {
    const skip = newLabel();
    emit('TEACH', { n: need(MV, 'MV', s.teach), j: skip });
    list(s.ok, vars, depth);
    mark(skip);
    return;
  }
  if (s.wild) {
    const lose = newLabel(), done = newLabel();
    emit('WILD', { n: need(SP, 'SP', val(s.wild, vars)), a: s.level || 3, b: s.noLose ? 1 : 0, j: lose });
    emit('JMP', { j: done });
    mark(lose);
    list(s.lose, vars, depth);
    emit('END');
    mark(done);
    return;
  }
  if (s.fight) {
    const lose = newLabel(), done = newLabel();
    emit('FIGHT', { n: need(TR, 'TR', val(s.fight, vars)), a: s.gym ? 1 : 0, j: lose });
    emit('JMP', { j: done });
    mark(lose);
    list(s.lose, vars, depth);
    emit('END');
    mark(done);
    return;
  }
  if (s.badge) return emit('BADGE', { n: need(BADGE, 'BADGE', s.badge) });
  if (s.warp) {
    const [m, x, y, d] = s.warp;
    if (!MAPS[m]) throw new Error('warp 到没有的图 ' + m);
    return emit('WARP', { s: m, a: x, b: y, n: DIR[d || 'down'] });
  }
  if (s.walk) {
    if (s.walk !== 'me') throw new Error('walk 只认 me');
    for (const d of s.path || []) emit('WALK', { n: DIR[d] });
    return;
  }
  if (s.emote) {
    const icon = typeof s.icon === 'number' ? s.icon : EMOTE[s.icon] || 22;
    return emit('EMOTE', { who: s.emote === 'me' ? null : s.emote, n: icon });
  }
  if (s.act) {
    if (s.act === 'chapterCard') return say(null, [s.title, ...(s.lines || [])].join('　'), vars);
    if (ACT_TEXT[s.act]) return say(null, ACT_TEXT[s.act], vars);
    if (ACT_SKIP.has(s.act)) return;
    const k = ACT_KIND[s.act];
    if (!k) throw new Error('不认识的 act ' + s.act);
    if (k === 'SHOP') {
      const shop = val(s.shop, vars) || 'mart';
      if (!SHOP_OPEN.has(shop)) return say(null, RUN_TEXT['shop.window:' + shop] || '铺子今天没开张。', vars);
    }
    return emit('ACT', { n: `DF_ACT_${k}` });
  }
  for (const k of Object.keys(s)) if (NOOP.has(k)) return;
  throw new Error('不认识的一步 ' + JSON.stringify(s).slice(0, 120));
}
function give(id, n, vars) {
  const it = ITEMS[id];
  if (!it) throw new Error('没有道具 ' + id);
  const msg = text(`获得 ${it.name}×${n}`, vars);
  if (msg === DEL) return; /* 离线版没有的东西（种子这类），提示也不要了 */
  emit('GIVE', { n: up(id) in ITEM ? `DF_ITEM_${up(id)}` : 'DF_NONE', a: n, s: msg });
}

// ---------- 入口 ----------
const ENTRIES = []; // {key, pc}
const entryOf = {};
function entry(key, build) {
  if (key in entryOf) return entryOf[key];
  const pc = OPS.length;
  build();
  emit('END');
  entryOf[key] = pc;
  ENTRIES.push({ key, pc });
  return pc;
}
const runScript = (name, vars = {}) => () => list(STORY[name], vars, 0);

// 地图上能点的东西（objects 和 spots）：{map, x, y, pc, bed}
const OBJS = [];
for (const [mid, m] of Object.entries(MAPS)) {
  for (const o of m.objects || []) {
    let pc;
    if (o.run === 'shop.window') {
      const shop = o.args.shop, key = `shop.window:${shop}`;
      pc = SHOP_OPEN.has(shop)
        ? entry(key, () => emit('ACT', { n: 'DF_ACT_SHOP' }))
        : entry(key, () => say(null, RUN_TEXT[key] || '铺子今天没开张。'));
    } else if ((o.run || o.talk) && STORY[o.run || o.talk]) pc = entry(o.run || o.talk, runScript(o.run || o.talk, o.args || {}));
    else if (o.text) pc = entry(`${mid}:${o.x},${o.y}`, () => say(null, o.text));
    else throw new Error(`${mid} (${o.x},${o.y}) ${o.run} 没有脚本也没有字`);
    OBJS.push({ map: mid, x: o.x, y: o.y, pc, bed: o.kind === 'bed' ? 1 : 0 });
  }
  for (const s of m.spots || []) {
    if (OBJS.some((o) => o.map === mid && o.x === s.x && o.y === s.y)) continue;
    const sk = s.talk || s.run;
    let pc;
    if (sk && STORY[sk]) pc = entry(sk, runScript(sk));
    else if (s.heal) pc = entry('spot.heal', () => {
      emit('ACT', { n: 'DF_ACT_HEAL' });
      say(null, '在七彩热泉边好好泡了一阵……浑身暖洋洋的，伙伴们的体力都回满了！');
    });
    else if (s.text) pc = entry(`${mid}:${s.x},${s.y}`, () => say(null, s.text));
    else continue;
    OBJS.push({ map: mid, x: s.x, y: s.y, pc, bed: 0 });
  }
}
// 新开局下火车的开场（town.c 开局时按名字找）
entry('prologue', runScript('prologue'));
// 踩上去就跑的格子
const TRIGS = [];
for (const [mid, m] of Object.entries(MAPS))
  for (const t of m.triggers || []) TRIGS.push({ map: mid, x: t.x, y: t.y, pc: entry(t.run, runScript(t.run)) });
// 人：talk 脚本按名字查
for (const m of Object.values(MAPS))
  for (const n of m.npcs || []) if (n.talk && STORY[n.talk]) entry(n.talk, runScript(n.talk));
// 地图里人的出现条件用到的标记位也登记上
for (const m of Object.values(MAPS))
  for (const n of m.npcs || []) {
    const f = n.showIf && n.showIf.not && n.showIf.not.flag;
    if (f && !f.startsWith('tr_')) flagIdx(f);
  }
// 剧情外面要用的标记位（town.c 直接查）
for (const f of ['got_starter', 'got_retro', 'egg_given']) flagIdx(f);

for (const o of OPS) if (typeof o.j === 'string') {
  if (!(o.j in labels)) throw new Error('标签 ' + o.j);
  o.j = labels[o.j];
}
RW.done();
for (const o of OPS) if (o.op !== 'SAY' && o.s && (o.s.includes('｜') || o.s === DEL)) throw new Error('只有对白能拆页、能删：' + o.s);
if (bad.length) { console.error('有不能对外的字：\n' + bad.join('\n')); process.exit(1); }
if (FLAGS.length > 256) throw new Error('标记位超过 256 个');

// ---------- 写 C ----------
const H = [];
H.push('/* tools/export-story.mjs 生成，别手改。剧情指令的格式在 df_story.h */');
H.push('#pragma once', '');
H.push(`#define DF_NFLAGS ${FLAGS.length}`);
H.push(`enum { ${FLAGS.map((f, i) => `DF_FLAG_${up(f)} = ${i}`).join(', ')} };`);
writeFileSync(join(ROOT, 'core/include/df_story_data.h'), H.join('\n') + '\n');

const fld = (o) => {
  const v = (x) => (x == null ? 0 : x);
  return `{OP_${o.op}, ${v(o.a)}, ${v(o.b)}, ${v(o.n)}, ${o.j == null ? -1 : o.j}, ${cstr(o.s)}, ${cstr(o.who)}, ${o.c || 'NULL'}}`;
};
const L = [];
L.push('/* 剧情指令表：由 tools/export-story.mjs 从 duck-frontier 8d91b70 的 port-src/data/story 编出来。别手改，改了重新导出。 */');
L.push('#include "df_story.h"', '#include "df_dinos.h"', '#include <stddef.h>', '');
conds.forEach((c, i) => L.push(`static const uint16_t C${i}[] = {${c.out.join(', ')}};`));
L.push('', `const df_op DF_OPS[] = {`);
OPS.forEach((o, i) => L.push(`    /* ${i} */ ${fld(o)},`));
L.push('};', `const int DF_NOPS = ${OPS.length};`, '');
L.push(`const df_entry DF_ENTRIES[] = {\n    ${ENTRIES.map((e) => `{${cstr(e.key)}, ${e.pc}}`).join(',\n    ')},\n};`);
L.push(`const int DF_NENTRIES = ${ENTRIES.length};`, '');
L.push(`const df_obj DF_OBJS[] = {\n    ${OBJS.map((o) => `{${cstr(o.map)}, ${o.x}, ${o.y}, ${o.pc}, ${o.bed}}`).join(',\n    ')},\n};`);
L.push(`const int DF_NOBJS = ${OBJS.length};`, '');
L.push(`const df_obj DF_TRIGS[] = {\n    ${TRIGS.map((o) => `{${cstr(o.map)}, ${o.x}, ${o.y}, ${o.pc}, 0}`).join(',\n    ')},\n};`);
L.push(`const int DF_NTRIGS = ${TRIGS.length};`, '');
L.push(`const char *const DF_FLAG_NAMES[DF_NFLAGS] = {\n    ${FLAGS.map(cstr).join(', ')},\n};`);
writeFileSync(join(ROOT, 'core/data/story.c'), L.join('\n') + '\n');
console.log(`写出 story.c：指令 ${OPS.length}，入口 ${ENTRIES.length}，能点的 ${OBJS.length}，触发格 ${TRIGS.length}，标记位 ${FLAGS.length}，条件 ${conds.length}`);
console.log(`最长的选项（${[...maxLabel].length} 字）：${maxLabel}`);
