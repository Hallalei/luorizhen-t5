#!/usr/bin/env node
// 把恐龙、招式、对战用的道具、野外遭遇表、驯龙客名单和对战文字导出成 C：
// core/include/df_dinos.h + core/data/dinos.c。
// 跟 export-talk.mjs 一样是一次性的翻译工具：导出后直接改 C。
// 用法：node tools/export-dinos.mjs
//
// 规矩：
// - 字符串 id 换成从 0 数的下标，顺序就是 JS 里 Object.keys 的顺序；「没有」一律写 DF_NONE（0xFF）。
// - 小数照 JS 的写法原样输出（String(x) 能精确还原成同一个 double），对战数学才能跟 JS 一模一样。
// - 增减能力的 { atk: 1, def: -1 } 保留 JS 的键顺序，因为对战文字按这个顺序一条条出。
// - 玩家看得到的字里出现「涂鸦」「tuya」就报错退出。
import { writeFileSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const SRC = join(ROOT, 'port-src');
const D = await import(join(SRC, 'data/dinos/index.js'));
const { NUM, UI_TEXT, BADGES } = await import(join(SRC, 'data/config.js'));
const { ITEMS } = await import(join(SRC, 'data/items.js'));
const { TRAINERS } = await import(join(SRC, 'data/townsfolk/trainers.js'));
const { STORY } = await import(join(SRC, 'data/story/index.js'));
const ENGINE_SRC = readFileSync(join(SRC, 'battle/engine.js'), 'utf8');
const SPRITES_SRC = readFileSync(join(SRC, 'engine/sprites.js'), 'utf8');

const NONE = 'DF_NONE';
const bad = [];
const jargon = []; // 给人过目的名字表
// 玩家看得到的字：查红线，转成 C 字面量
const S = (s) => {
  if (s == null) return 'NULL';
  // 像素字库没有「嵴」，统一换成「脊」
  const t = String(s).replace(/嵴/g, '脊');
  if (/涂鸦|tuya/i.test(t)) bad.push(t);
  return JSON.stringify(t);
};
// 只给程序看的 id
const ID = (s) => JSON.stringify(String(s));
const num = (x) => {
  const s = String(x);
  return /[.e]/.test(s) ? s : s + '.0';
};
const up = (s) => String(s).replace(/([a-z0-9])([A-Z])/g, '$1_$2').toUpperCase().replace(/[^A-Z0-9_]/g, '_');
const keys = (o) => Object.keys(o);
function index(list, pre) {
  const m = {};
  list.forEach((id, i) => (m[id] = i));
  return { list, m, e: (id) => (id == null ? NONE : `${pre}${up(id)}`), i: (id) => m[id] };
}
function need(cond, msg) {
  if (!cond) {
    console.error('导出失败：' + msg);
    process.exit(1);
  }
}

// ---------- 各张表的下标 ----------
const SP = index(D.SPECIES_ORDER, 'DF_SP_');
const MV = index(keys(D.MOVES), 'DF_MV_');
const TY = index(keys(D.MOVE_TYPES), 'DF_TYPE_');
const LN = index(keys(D.LINES), 'DF_LINE_');
const FD = index(keys(D.FIELDS), 'DF_FIELD_');
const MK = index(keys(D.MARKS), 'DF_MARK_');
const VL = index(keys(D.VALUES), 'DF_VALUE_');
const AR = index(keys(D.ARCH), 'DF_ARCH_');
const SPI = index(keys(D.SPIRITS), 'DF_SPIRIT_');
const CD = index(D.CARDS.map((c) => c.id), 'DF_CARD_');
const STT = index(keys(D.STATUS), 'DF_STATUS_');
const BITEMS = keys(ITEMS).filter((id) => ITEMS[id].use);
const IT = index(BITEMS, 'DF_ITEM_');
const TR = index(keys(TRAINERS), 'DF_TR_');
const BD = index(BADGES.map((b) => b.id), 'DF_BADGE_');
const EN = index(keys(D.ENCOUNTERS), 'DF_ENC_');
const STATS = ['atk', 'def', 'spd', 'acc', 'eva'];
const STAT_E = (k) => {
  need(STATS.includes(k), '未知能力 ' + k);
  return 'DF_STAT_' + k.toUpperCase();
};
const SHEETS = ['dinos_early', 'dinos_wild', 'dinos_legends'];

need(D.SPECIES_ORDER.length === keys(D.ALL_SPECIES).length, '物种顺序和物种表对不上');
need(SP.list.length < 255 && MV.list.length < 255, '物种或招式超过 254 个，uint8 装不下');

// 能力增减：保留键顺序
function boosts(o, what) {
  if (!o) return '{0, {{0, 0}}}';
  const ks = keys(o);
  need(ks.length > 0 && ks.length <= 3, `${what} 的能力增减是空的或超过 3 项`);
  return `{${ks.length}, {${ks.map((k) => `{${STAT_E(k)}, ${o[k]}}`).join(', ')}}}`;
}

const H = []; // 头文件
const C = []; // 数据文件
const enumBlock = (name, idx, count) => {
  H.push(`enum { ${idx.list.map((id, i) => `${idx.e(id)} = ${i}`).join(', ')}, ${count} = ${idx.list.length} };`);
};

H.push('/* 恐龙、招式、道具、遭遇表、驯龙客、对战文字的格式。');
H.push(' * 由 tools/export-dinos.mjs 从 duck-frontier 的 JS 原文导出，之后直接改 C（改了这里也要改 core/data/dinos.c）。');
H.push(' * 所有 id 都是从 0 数的下标；「没有」写 DF_NONE。 */');
H.push('#pragma once', '#include <stdint.h>', '', '#define DF_NONE 0xFF', '');
H.push('/* ---------- 下标 ---------- */');
enumBlock('species', SP, 'DF_NSPECIES');
enumBlock('moves', MV, 'DF_NMOVES');
enumBlock('types', TY, 'DF_NTYPES');
enumBlock('lines', LN, 'DF_NLINES');
enumBlock('fields', FD, 'DF_NFIELDS');
enumBlock('marks', MK, 'DF_NMARKS');
enumBlock('values', VL, 'DF_NVALUES');
enumBlock('arch', AR, 'DF_NARCH');
enumBlock('spirits', SPI, 'DF_NSPIRITS');
enumBlock('cards', CD, 'DF_NCARDS');
enumBlock('status', STT, 'DF_NSTATUS');
enumBlock('items', IT, 'DF_NITEMS');
enumBlock('trainers', TR, 'DF_NTRAINERS');
enumBlock('badges', BD, 'DF_NBADGES');
enumBlock('enc', EN, 'DF_NENC');
H.push('enum { DF_STAT_ATK, DF_STAT_DEF, DF_STAT_SPD, DF_STAT_ACC, DF_STAT_EVA, DF_NSTAT };');
H.push('/* 恐龙图：64×64 一格，sheet 是 dinos_early / dinos_wild / dinos_legends 三张图 */');
H.push('enum { DF_SHEET_DINOS_EARLY, DF_SHEET_DINOS_WILD, DF_SHEET_DINOS_LEGENDS };');
H.push('#define DF_DINO_CELL 64');
H.push('');

// ---------- 数值（NUM.battle、NUM.foe 等） ----------
const B = NUM.battle;
const F = NUM.foe;
need(F.formLevels.length === 4 && D.FORM_META.length === 4, '形态不是 4 档');
H.push('/* ---------- 数值：data/config.js 的 NUM ---------- */');
H.push(`#define DF_EN_MAX ${B.enMax}          /* 元气上限 */`);
H.push(`#define DF_GATHER_EN ${B.gather}       /* 喘口气回多少元气 */`);
H.push(`#define DF_BENCH_EN ${B.bench}        /* 场下伙伴每回合回多少元气 */`);
H.push(`#define DF_ATK_VS_STA ${num(B.atkVsSta)}  /* 打中正在调息的对手 */`);
H.push(`#define DF_GUARD_TAKEN ${num(B.guardTaken)} /* 打中正在守御的对手 */`);
H.push(`#define DF_FOE_SUPER_MULT ${num(NUM.foeSuperMult)} /* 对方打出克制时的倍率 */`);
H.push(`#define DF_FOE_EXTRA_COST ${NUM.foeExtraCost} /* 对方出招多耗的元气 */`);
H.push(`#define DF_MARKV_LEAK_FRAC ${num(B.marks.leak)}`);
H.push(`#define DF_MARKV_LOWPOWER ${B.marks.lowpower}`);
H.push(`#define DF_MARKV_HEARTBEAT ${B.marks.heartbeat}`);
H.push(`#define DF_AI_GUARD_WILD ${num(B.ai.guardWild)}`);
H.push(`#define DF_AI_GUARD_TRAINER ${num(B.ai.guardTrainer)}`);
H.push(`#define DF_PREDATOR_MULT ${num(B.traits.predatorMult)}`);
H.push(`#define DF_FREE_RANGE_MULT ${num(B.traits.freeRangeMult)}`);
H.push(`#define DF_PADDOCK_DEF_MULT ${num(B.traits.paddockDefMult)}`);
H.push(`#define DF_FOE_STAT_MULT ${num(F.statMult)}`);
H.push(`#define DF_FOE_STAT_MULT_LATE ${num(F.statMultLate)}`);
H.push(`#define DF_FOE_LATE_AT ${F.lateAt}`);
H.push(`#define DF_FOE_MOVES_MAX ${F.moves.max}`);
H.push(`#define DF_FOE_MOVES_MORE_AT ${F.moves.moreAt}`);
H.push(`#define DF_FOE_MOVES_SUPPORT ${F.moves.support}`);
H.push(`#define DF_FOE_EXP_DEFAULT ${F.expDefault}`);
H.push(`#define DF_FOE_CATCH_DEFAULT ${F.catchDefault}`);
H.push(`#define DF_MAX_LEVEL ${D.MAX_LEVEL}`);
H.push('');

// ---------- 结构 ----------
H.push(`/* ---------- 结构 ---------- */
/* 一项能力增减：stat 是 DF_STAT_*，d 是升降几级 */
typedef struct { uint8_t stat; int8_t d; } df_boost;
/* 几项能力增减，按原文的先后顺序 */
typedef struct { uint8_t n; df_boost b[3]; } df_boosts;
/* 学招：到 level 级学 move */
typedef struct { uint8_t level, move; } df_learn;

/* 分化形态：成体以后二选一。bias 是体力、扑击、护甲、脚程的倍率 */
typedef struct {
    const char *id, *name, *pitch;
    double bias[4];
    const df_learn *learn; uint8_t nlearn;
} df_branch;

/* 荒野首领的阶段：体力比例掉到 hp_below 以下时换场地、加能力、吼一句 */
typedef struct { double hp_below; uint8_t field; df_boosts boost; const char *roar; } df_phase;

typedef struct {
    const char *id, *name;
    uint8_t line, value;      /* DF_LINE_*，DF_VALUE_* 或 DF_NONE */
    uint8_t base[4];          /* 体力、扑击、护甲、脚程 */
    uint8_t legend;
    uint16_t exp, catch_rate; /* 0 表示按龙族查表 */
    const df_learn *learn; uint8_t nlearn;
    uint8_t br_at, nbr; const df_branch *br; /* 第几形态起分化；没有分化 nbr 为 0 */
    const df_phase *phases; uint8_t nphases;
    uint8_t sheet, col, row;  /* 图在哪张、第几列第几行（64×64 一格） */
} df_species;

/* 守御招挡住强攻以后的追加效果 */
typedef struct {
    double heal, hurt;        /* 回自己最大体力的几成；反震对手最大体力的几成 */
    uint8_t en, drain;        /* 回自己元气；磨对手元气 */
    df_boosts self, foe;
} df_guard_eff;

typedef struct {
    const char *id, *name, *desc;
    uint8_t type, pow;
    int16_t acc;              /* -1 表示必中（原文 acc: null） */
    uint8_t cost;
    uint8_t guard;            /* 守御招 */
    df_guard_eff g;
    /* 追加效果（原文 eff） */
    double recoil, self_dmg, heal, chance, crit; /* chance -1 表示必定触发；crit 0 表示默认 1/16 */
    df_boosts self_boost, foe_boost;
    uint8_t clear_mark, self_mark, foe_mark, status; /* DF_MARK_* / DF_STATUS_* 或 DF_NONE */
    uint8_t lock, drain_pp, clear_foe_boosts;
    const char *lock_why;     /* 缠住招式时的说法，NULL 用默认 */
    uint8_t clear_field;      /* eff.clearField */
    uint8_t clears_field;     /* move.clearsField */
    uint8_t mark_side, mark_id; /* move.appliesMark：side 0 没有，1 自己，2 对方 */
    const char *icon;         /* 原文 move.icon，没有是 NULL */
} df_move;

typedef struct { const char *id, *name, *short_name, *desc; uint8_t turns; } df_mark;
typedef struct { const char *id, *name, *line, *desc; } df_value;
typedef struct { const char *id, *name, *line; } df_spirit;
typedef struct { const char *id, *name, *short_name, *desc; uint8_t badges; df_boosts boost; uint8_t guard; } df_card;
typedef struct { const char *id, *name, *desc; uint8_t reserved; } df_field;
typedef struct { const char *id, *name, *desc; } df_arch;
typedef struct { const char *id, *name; } df_named;
typedef struct { const char *name, *stage; double mult; uint8_t badges, level; } df_form_meta;

/* 对战里能用的道具：use 是 DF_USE_* */
enum { DF_USE_HEAL, DF_USE_CURE, DF_USE_CATCH };
typedef struct { const char *id, *name, *desc; uint8_t use; uint16_t amount; double ball; uint16_t price; } df_item;

/* 驯龙客：gym 是剧情里按擂台打（kind 'gym'），badge 是打赢后剧情发的星章 */
typedef struct { uint8_t sp, level; } df_foe_slot;
typedef struct {
    const char *id, *title, *look, *before, *after;
    df_foe_slot party[6]; uint8_t nparty;
    uint16_t money;
    uint8_t field, boss, gym, badge;
} df_trainer;

typedef struct { const char *id, *name, *gym, *desc; } df_badge;

/* 野外遭遇：table 每行 [物种, 权重, 最低级, 最高级]；season、rain 只有物种和权重 */
typedef struct { uint8_t sp, weight, lmin, lmax; } df_enc_row;
typedef struct {
    const char *id;
    double rate;
    const df_enc_row *table; uint8_t ntable;
    const df_enc_row *season; uint8_t nseason;
    df_enc_row rain; uint8_t has_rain;
} df_enc;
`);

H.push(`extern const df_species DF_SPECIES[DF_NSPECIES];
extern const df_move DF_MOVES[DF_NMOVES];
extern const df_named DF_TYPES[DF_NTYPES];
extern const df_named DF_LINES[DF_NLINES];
extern const double DF_TYPE_CHART[DF_NTYPES][DF_NLINES]; /* 系打族的倍率，搏击、调息恒为 1 */
extern const df_field DF_FIELDS[DF_NFIELDS];
extern const df_mark DF_MARKS[DF_NMARKS];
extern const df_value DF_VALUES[DF_NVALUES];
extern const df_arch DF_ARCHS[DF_NARCH];
extern const df_spirit DF_SPIRITS[DF_NSPIRITS];
extern const df_card DF_CARDS[DF_NCARDS];
extern const df_named DF_STATUS_NAMES[DF_NSTATUS];
extern const df_form_meta DF_FORMS[4];
extern const uint8_t DF_FOE_FORM_LEVELS[4];     /* 野生、对手恐龙几级长到第几形态 */
extern const uint8_t DF_FOE_EXP[DF_NLINES];     /* 打倒对方按龙族给的基础经验 */
extern const uint8_t DF_FOE_CATCH[DF_NLINES];   /* 按龙族的套索难度 */
extern const uint8_t DF_PREDATOR_LINES[DF_NLINES]; /* 「捕猎本能」对哪些族加伤害 */
extern const uint8_t DF_FREE_RANGE_TYPES[DF_NTYPES]; /* 「荒野散牧」加伤害的系 */
extern const uint32_t DF_EXP_FOR_LEVEL[DF_MAX_LEVEL + 2]; /* 到第 n 级要的总经验，[0] [1] 都是 0 */
extern const df_item DF_ITEMS[DF_NITEMS];
extern const df_trainer DF_TRAINERS[DF_NTRAINERS];
extern const df_badge DF_BADGES[DF_NBADGES];
extern const df_enc DF_ENCS[DF_NENC];
`);

C.push('/* 恐龙、招式、道具、遭遇表、驯龙客、对战文字：由 tools/export-dinos.mjs 从 duck-frontier 导出，之后直接改这里。 */');
C.push('#include "df_dinos.h"', '#include <stddef.h>', '');

// ---------- 图的位置：从 sprites.js 的 DINO_CELL_MAP 里抠 ----------
const cellSrc = SPRITES_SRC.match(/const DINO_CELL_MAP = \{([\s\S]*?)\n\};/);
need(cellSrc, 'sprites.js 里找不到 DINO_CELL_MAP');
const CELL = {};
for (const m of cellSrc[1].matchAll(/(\w+):\s*\['(\w+)',\s*(\d+),\s*(\d+)\]/g)) CELL[m[1]] = [SHEETS.indexOf(m[2]), +m[3], +m[4]];
for (const id of SP.list) need(CELL[id] && CELL[id][0] >= 0, `物种 ${id} 在 DINO_CELL_MAP 里没有图`);

// ---------- 物种 ----------
const learnArr = (name, list) => {
  for (const [L, m] of list) need(MV.i(m) != null, `${name} 学的招 ${m} 不存在`);
  C.push(`static const df_learn ${name}[] = {${list.map(([L, m]) => `{${L}, ${MV.e(m)}}`).join(', ')}};`);
  return `${name}, ${list.length}`;
};
const spRows = [];
for (const id of SP.list) {
  const s = D.ALL_SPECIES[id];
  const U = up(id);
  need(LN.i(s.line) != null, `${id} 的龙族 ${s.line} 不存在`);
  for (const k of ['hp', 'atk', 'def', 'spd']) need(Number.isInteger(s.base[k]) && s.base[k] < 256, `${id} 基础值不是小整数`);
  const learn = learnArr(`LEARN_${U}`, s.learn || []);
  let br = '2, 0, NULL';
  const b = s.branches || s.branch;
  if (b) {
    const rows = b.options.map((o, i) => {
      const bi = o.bias || {};
      const l = learnArr(`LEARN_${U}_BR${i}`, o.learn || []);
      return `{${ID(o.id)}, ${S(o.name)}, ${S(o.pitch)}, {${['hp', 'atk', 'def', 'spd'].map((k) => num(bi[k] || 1)).join(', ')}}, ${l}}`;
    });
    C.push(`static const df_branch BR_${U}[] = {\n    ${rows.join(',\n    ')},\n};`);
    br = `${b.at ?? 2}, ${b.options.length}, BR_${U}`;
  }
  let ph = 'NULL, 0';
  if (s.phases) {
    const rows = s.phases.map((p) => {
      need(p.field == null || FD.i(p.field) != null, `${id} 阶段场地 ${p.field} 不存在`);
      return `{${num(p.hpBelow)}, ${FD.e(p.field)}, ${boosts(p.boost, id + ' 阶段')}, ${S(p.roar)}}`;
    });
    C.push(`static const df_phase PH_${U}[] = {\n    ${rows.join(',\n    ')},\n};`);
    ph = `PH_${U}, ${s.phases.length}`;
  }
  need(s.value == null || VL.i(s.value) != null, `${id} 的天性 ${s.value} 不存在`);
  const [sh, col, row] = CELL[id];
  spRows.push(
    `[${SP.e(id)}] = {${ID(id)}, ${S(s.name)}, ${LN.e(s.line)}, ${VL.e(s.value)}, {${s.base.hp}, ${s.base.atk}, ${s.base.def}, ${s.base.spd}}, ${s.legend ? 1 : 0}, ${s.exp || 0}, ${s.catch || 0}, ${learn}, ${br}, ${ph}, ${sh}, ${col}, ${row}}`
  );
}
C.push(`const df_species DF_SPECIES[DF_NSPECIES] = {\n    ${spRows.join(',\n    ')},\n};`, '');

// ---------- 招式 ----------
const mvRows = [];
for (const id of MV.list) {
  const m = D.MOVES[id];
  const e = m.eff || {};
  for (const k of keys(e)) {
    need(
      ['recoil', 'selfBoost', 'selfDmg', 'heal', 'clearMark', 'selfMark', 'status', 'chance', 'foeBoost', 'lock', 'lockWhy', 'clearField', 'foeMark', 'crit', 'drainPP', 'clearFoeBoosts'].includes(k),
      `招式 ${id} 有没见过的效果 ${k}`
    );
  }
  need(typeof m.guard !== 'object', `招式 ${id} 的 guard 是对象，C 里没做`);
  const g = m.guardEffect || {};
  for (const k of keys(g)) need(['heal', 'hurt', 'en', 'drain', 'selfBoost', 'foeBoost'].includes(k), `招式 ${id} 守御效果 ${k} 没见过`);
  need(TY.i(m.type) != null, `招式 ${id} 的系 ${m.type} 不存在`);
  for (const k of ['clearMark', 'selfMark', 'foeMark']) need(e[k] == null || MK.i(e[k]) != null, `招式 ${id} 的 ${k}`);
  need(e.status == null || STT.i(e.status) != null, `招式 ${id} 的状态 ${e.status}`);
  const am = m.appliesMark;
  need(!am || MK.i(am.id) != null, `招式 ${id} 的 appliesMark`);
  mvRows.push(
    `[${MV.e(id)}] = {${ID(id)}, ${S(m.name)}, ${S(m.desc)}, ${TY.e(m.type)}, ${m.pow || 0}, ${m.acc == null ? -1 : m.acc}, ${m.cost || 0}, ${m.guard ? 1 : 0}, ` +
      `{${num(g.heal || 0)}, ${num(g.hurt || 0)}, ${g.en || 0}, ${g.drain || 0}, ${boosts(g.selfBoost, id)}, ${boosts(g.foeBoost, id)}}, ` +
      `${num(e.recoil || 0)}, ${num(e.selfDmg || 0)}, ${num(e.heal || 0)}, ${e.chance == null ? '-1.0' : num(e.chance)}, ${num(e.crit || 0)}, ` +
      `${boosts(e.selfBoost, id)}, ${boosts(e.foeBoost, id)}, ${MK.e(e.clearMark)}, ${MK.e(e.selfMark)}, ${MK.e(e.foeMark)}, ${STT.e(e.status)}, ` +
      `${e.lock || 0}, ${e.drainPP || 0}, ${e.clearFoeBoosts ? 1 : 0}, ${e.lockWhy ? S(e.lockWhy) : 'NULL'}, ${FD.e(e.clearField)}, ${FD.e(m.clearsField)}, ` +
      `${am ? (am.side === 'foe' ? 2 : 1) : 0}, ${am ? MK.e(am.id) : NONE}, ${m.icon ? ID(m.icon) : 'NULL'}}`
  );
}
C.push(`const df_move DF_MOVES[DF_NMOVES] = {\n    ${mvRows.join(',\n    ')},\n};`, '');

// ---------- 系、族、克制表 ----------
C.push(`const df_named DF_TYPES[DF_NTYPES] = {${TY.list.map((t) => `{${ID(t)}, ${S(D.MOVE_TYPES[t].name)}}`).join(', ')}};`);
C.push(`const df_named DF_LINES[DF_NLINES] = {${LN.list.map((t) => `{${ID(t)}, ${S(D.LINES[t].name)}}`).join(', ')}};`);
C.push(
  `const double DF_TYPE_CHART[DF_NTYPES][DF_NLINES] = {\n${TY.list.map((t) => `    {${LN.list.map((l) => num(D.lineMult(t, l))).join(', ')}}`).join(',\n')},\n};`
);
C.push(`const df_named DF_STATUS_NAMES[DF_NSTATUS] = {${STT.list.map((t) => `{${ID(t)}, ${S(D.STATUS[t].name)}}`).join(', ')}};`);
C.push(
  `const df_field DF_FIELDS[DF_NFIELDS] = {\n${FD.list.map((f) => `    {${ID(f)}, ${S(D.FIELDS[f].name)}, ${S(D.FIELDS[f].desc)}, ${D.FIELDS[f].reserved ? 1 : 0}}`).join(',\n')},\n};`
);
C.push(
  `const df_mark DF_MARKS[DF_NMARKS] = {\n${MK.list.map((k) => { const x = D.MARKS[k]; return `    {${ID(k)}, ${S(x.name)}, ${S(x.short)}, ${S(x.desc)}, ${B.marks.turns[k] || 4}}`; }).join(',\n')},\n};`
);
C.push(
  `const df_value DF_VALUES[DF_NVALUES] = {\n${VL.list.map((k) => { const x = D.VALUES[k]; return `    {${ID(k)}, ${S(x.name)}, ${S(x.line)}, ${S(x.desc)}}`; }).join(',\n')},\n};`
);
C.push(`const df_arch DF_ARCHS[DF_NARCH] = {\n${AR.list.map((k) => `    {${ID(k)}, ${S(D.ARCH[k].name)}, ${S(D.ARCH[k].desc)}}`).join(',\n')},\n};`);
C.push(`const df_spirit DF_SPIRITS[DF_NSPIRITS] = {\n${SPI.list.map((k) => `    {${ID(k)}, ${S(D.SPIRITS[k].name)}, ${S(D.SPIRITS[k].line)}}`).join(',\n')},\n};`);
C.push(
  `const df_card DF_CARDS[DF_NCARDS] = {\n${D.CARDS.map((k) => `    {${ID(k.id)}, ${S(k.name)}, ${S(k.short)}, ${S(k.desc)}, ${k.badges}, ${boosts(k.boost, k.id)}, ${k.guard || 0}}`).join(',\n')},\n};`
);
C.push(
  `const df_form_meta DF_FORMS[4] = {${D.FORM_META.map((f) => `{${S(f.name)}, ${S(f.stage)}, ${num(f.mult)}, ${f.badges}, ${f.level}}`).join(', ')}};`
);
need(D.FORMS.every((n, i) => n === D.FORM_META[i].name), 'FORMS 和 FORM_META 的名字对不上');
C.push(`const uint8_t DF_FOE_FORM_LEVELS[4] = {${F.formLevels.join(', ')}};`);
C.push(`const uint8_t DF_FOE_EXP[DF_NLINES] = {${LN.list.map((l) => F.exp[l] || F.expDefault).join(', ')}};`);
C.push(`const uint8_t DF_FOE_CATCH[DF_NLINES] = {${LN.list.map((l) => F.catch[l] || F.catchDefault).join(', ')}};`);
C.push(`const uint8_t DF_PREDATOR_LINES[DF_NLINES] = {${LN.list.map((l) => (B.traits.predatorLines.includes(l) ? 1 : 0)).join(', ')}};`);
C.push(`const uint8_t DF_FREE_RANGE_TYPES[DF_NTYPES] = {${TY.list.map((t) => (B.traits.freeRangeTypes.includes(t) ? 1 : 0)).join(', ')}};`);
const expTab = [];
for (let L = 0; L <= D.MAX_LEVEL + 1; L++) expTab.push(D.expForLevel(L));
need(expTab.every((x) => Number.isInteger(x) && x >= 0), '经验表有负数或小数');
C.push(`const uint32_t DF_EXP_FOR_LEVEL[DF_MAX_LEVEL + 2] = {${expTab.join(', ')}};`, '');

// ---------- 道具 ----------
const USE = { heal: 'DF_USE_HEAL', cure: 'DF_USE_CURE', catch: 'DF_USE_CATCH' };
C.push(
  `const df_item DF_ITEMS[DF_NITEMS] = {\n${IT.list.map((id) => {
    const it = ITEMS[id];
    need(USE[it.use], `道具 ${id} 的用法 ${it.use} 没见过`);
    return `    {${ID(id)}, ${S(it.name)}, ${S(it.desc)}, ${USE[it.use]}, ${it.amount || 0}, ${num(it.ball || 1)}, ${it.price || 0}}`;
  }).join(',\n')},\n};`,
  ''
);

// ---------- 驯龙客：擂台和星章从剧情里找 ----------
const GYM = {};
const BADGE_OF = {};
(function walk(x) {
  if (Array.isArray(x)) {
    x.forEach((n, i) => {
      if (n && typeof n === 'object' && n.fight && typeof n.fight === 'string') {
        if (n.gym) GYM[n.fight] = 1;
        for (let j = i + 1; j < Math.min(x.length, i + 5); j++) if (x[j] && x[j].badge) { BADGE_OF[n.fight] = x[j].badge; break; }
      }
      walk(n);
    });
  } else if (x && typeof x === 'object') for (const k of keys(x)) walk(x[k]);
})(STORY);
// 第一章的擂主走 bossFlow(tid, badge, …)，在函数里，对象树里看不到，从源码里抠
for (const f of ['ch1_redsand.js']) {
  const src = readFileSync(join(SRC, 'data/story', f), 'utf8');
  for (const m of src.matchAll(/bossFlow\(\s*'(\w+)',\s*'(\w+)'/g)) {
    GYM[m[1]] = 1;
    BADGE_OF[m[1]] = m[2];
  }
}
const trRows = [];
for (const id of TR.list) {
  const t = TRAINERS[id];
  need(t.party.length >= 1 && t.party.length <= 6, `驯龙客 ${id} 队伍不是 1–6 只`);
  for (const [sp] of t.party) need(SP.i(sp) != null, `驯龙客 ${id} 的 ${sp} 不存在`);
  need(t.field == null || FD.i(t.field) != null, `驯龙客 ${id} 的场地`);
  need(!BADGE_OF[id] || BD.i(BADGE_OF[id]) != null, `驯龙客 ${id} 的星章`);
  const party = t.party.map(([sp, lv]) => `{${SP.e(sp)}, ${lv}}`).join(', ');
  trRows.push(
    `[${TR.e(id)}] = {${ID(id)}, ${S(t.title)}, ${ID(t.look)}, ${S(t.before)}, ${S(t.after)}, {${party}}, ${t.party.length}, ${t.money || 0}, ${FD.e(t.field)}, ${t.boss ? 1 : 0}, ${GYM[id] ? 1 : 0}, ${BD.e(BADGE_OF[id])}}`
  );
}
C.push(`const df_trainer DF_TRAINERS[DF_NTRAINERS] = {\n    ${trRows.join(',\n    ')},\n};`, '');
C.push(`const df_badge DF_BADGES[DF_NBADGES] = {\n${BADGES.map((b) => `    {${ID(b.id)}, ${S(b.name)}, ${S(b.gym)}, ${S(b.desc)}}`).join(',\n')},\n};`, '');

// ---------- 野外遭遇 ----------
const encRows = [];
for (const id of EN.list) {
  const e = D.ENCOUNTERS[id];
  const U = up(id);
  for (const r of [...e.table, ...(e.season || []), ...(e.rain ? [e.rain] : [])]) need(SP.i(r[0]) != null, `遭遇表 ${id} 的 ${r[0]}`);
  C.push(`static const df_enc_row ENC_${U}[] = {${e.table.map(([s, w, a, b]) => `{${SP.e(s)}, ${w}, ${a}, ${b}}`).join(', ')}};`);
  let season = 'NULL, 0';
  if (e.season) {
    C.push(`static const df_enc_row ENC_${U}_SEASON[] = {${e.season.map(([s, w]) => `{${SP.e(s)}, ${w}, 0, 0}`).join(', ')}};`);
    season = `ENC_${U}_SEASON, ${e.season.length}`;
  }
  const rain = e.rain ? `{${SP.e(e.rain[0])}, ${e.rain[1]}, 0, 0}, 1` : '{0, 0, 0, 0}, 0';
  encRows.push(`{${ID(id)}, ${num(e.rate)}, ENC_${U}, ${e.table.length}, ${season}, ${rain}}`);
}
C.push(`const df_enc DF_ENCS[DF_NENC] = {\n    ${encRows.join(',\n    ')},\n};`, '');

// ---------- 对战文字：UI_TEXT.battle 原样，加上 engine.js 里写死的几句 ----------
// 写死的几句照 engine.js 抄，{name} 这类占位符是 C 这边起的名字；下面会核对原文里真有这些字
const EXTRA = {
  xValueSay: '「{value}」{text}',
  xSpiritSay: '「{spirit}」{text}',
  xInnov: '头一回以「{type}」打中「{line}」，伤害提升两成！',
  xHerd: '{name}蹭了蹭{next}，帮它缓回一口体力！',
  xGuardGone: '「巨岩不动」的护佑散去了。',
  xLockDefault: '被缠住了',
  xLockTar: '沥青泥潭缠爪',
  xFoeSide: '对方',
  xRival: '对手',
};
for (const piece of ['头一回以「', '」打中「', '」，伤害提升两成！', '蹭了蹭', '，帮它缓回一口体力！', '「巨岩不动」的护佑散去了。', "'被缠住了'", "'沥青泥潭缠爪'", "'对方'", "'对手'"]) {
  need(ENGINE_SRC.includes(piece), `engine.js 里找不到「${piece}」，写死的句子可能改过了`);
}
const TXT = [];
(function flat(o, pre) {
  if (typeof o === 'string') return TXT.push([pre, o]);
  if (Array.isArray(o)) return o.forEach((v, i) => flat(v, `${pre}_${i}`));
  for (const k of keys(o)) flat(o[k], pre ? `${pre}_${k}` : k);
})({ ...UI_TEXT.battle, ...EXTRA }, '');
H.push('/* ---------- 对战文字：UI_TEXT.battle 拍平，加上 engine.js 里写死的几句（x 开头），{name} 是占位符 ---------- */');
H.push(`enum {\n${TXT.map(([k], i) => `    DF_TX_${up(k)} = ${i},`).join('\n')}\n    DF_NTX = ${TXT.length}\n};`);
H.push('extern const char *const DF_TXT[DF_NTX];');
C.push(`const char *const DF_TXT[DF_NTX] = {\n${TXT.map(([k, s]) => `    [DF_TX_${up(k)}] = ${S(s)},`).join('\n')}\n};`);

if (bad.length) {
  console.error('导出失败：玩家看得到的字里有「涂鸦」或「tuya」：');
  for (const s of bad) console.error('  ' + s);
  process.exit(1);
}

writeFileSync(join(ROOT, 'core/include/df_dinos.h'), H.join('\n') + '\n');
writeFileSync(join(ROOT, 'core/data/dinos.c'), C.join('\n') + '\n');

// ---------- 给人过目：标记、天性、口诀卡、绝招、道具的名字（id 带办公室味的先看这些） ----------
const show = (title, rows) => {
  console.log(`\n[${title}]`);
  for (const [id, name, extra] of rows) console.log(`  ${id.padEnd(16)} ${name}${extra ? '  —— ' + extra : ''}`);
};
show('标记 MARKS', MK.list.map((k) => [k, D.MARKS[k].name, D.MARKS[k].desc]));
show('天性 VALUES', VL.list.map((k) => [k, D.VALUES[k].name, D.VALUES[k].desc]));
show('口诀卡 CARDS', D.CARDS.map((k) => [k.id, k.name, k.desc]));
show('临场绝招 SPIRITS', SPI.list.map((k) => [k, D.SPIRITS[k].name, D.SPIRITS[k].line]));
show('对战道具 ITEMS', IT.list.map((k) => [k, ITEMS[k].name, ITEMS[k].desc]));
show('场地 FIELDS', FD.list.map((k) => [k, D.FIELDS[k].name]));
show('驯养流派 ARCH', AR.list.map((k) => [k, D.ARCH[k].name]));
show('星章 BADGES', BADGES.map((b) => [b.id, b.name, b.gym]));
console.log(`\n导出 ${SP.list.length} 种恐龙、${MV.list.length} 个招式、${IT.list.length} 件对战道具、${TR.list.length} 位驯龙客、${EN.list.length} 张遭遇表、${TXT.length} 条对战文字`);
console.log('擂台（剧情 gym: true）：' + keys(GYM).map((t) => `${t}${BADGE_OF[t] ? '→' + BADGE_OF[t] : ''}`).join(' '));
