#!/usr/bin/env node
// 把镇民台词和地图上能点的东西的文字导出成 C，写到 core/data/talk.c。
// 跟 export-maps.mjs 一样是一次性的翻译工具：导出后直接改 C。
// 用法：node tools/export-talk.mjs
import { writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const { loadRewrite, DEL } = await import('./rewrite.mjs');
const RW = loadRewrite(ROOT, 'talk');
const { MAPS } = await import(join(ROOT, 'port-src/data/maps/index.js'));
const tf = await import(join(ROOT, 'port-src/data/townsfolk/index.js'));
const TOWNSFOLK = tf.TOWNSFOLK || tf.default;
const { STORY } = await import(join(ROOT, 'port-src/data/story/index.js'));

const FOLK = ['xiaoman', 'atuo', 'maisui', 'jiutong', 'laojiang', 'chengtuo', 'mianshen'];
const MAPS_OUT = ['route1', 'b1'];
const BY_NAME = Object.fromEntries(FOLK.map((id) => [TOWNSFOLK[id].name, id]));

// 原版里要走剧情脚本（商店、恐龙伙伴、火车菜单……）的东西，离线版先只给一段话
const RUN_TEXT = {
  'shop.window:cart': '咖啡推车今天没出摊，车把上挂着块木牌：「老板进豆子去了」。',
  'shop.window:ranch_barn': '谷仓的买卖窗口关着，棉婶在里头忙着给小龙添草料。',
  'route1.bundles': '镇公告栏上贴着几张修缮清单：驿道、垂钓台、谷仓屋顶，墨迹还没干透。',
  'route1.train': '蒸汽机车停在月台尽头。司炉探出头说：今天的车次发完了，明早再来。',
  'tower.rest': '钻进小屋的木床，被子晒过太阳，一躺下就睡着了……',
  'shop.window:inn_stove': '大铜锅咕嘟咕嘟滚着热汤，麦穗在锅边忙着撇浮沫。',
  'shop.window:tea_stall': '茶摊上摆着一排粗陶碗，壶嘴还冒着热气。',
  'shop.window:mart': '杂货柜上码着麻绳、灯油和几包菜籽，价钱用粉笔写在小黑板上。',
  'b1.mart': '柜台角上压着一本账簿，翻开那页记满了赊账的名字。',
};
// 看完以后做的事（df_talk.h 的 DF_ACT_*）
const RUN_ACT = { 'tower.rest': 'DF_ACT_SLEEP' };

const cstr = (s) => JSON.stringify(s);
const me = (s) => RW.rw(String(s).replace(/\{me\}/g, '旅人'));
const bad = [];
// 一句可能被改写表拆成几页（返回好几行）或删掉（返回空数组）
function line(who, text) {
  const t = me(text);
  if (t === DEL) return [];
  if (/涂鸦|tuya/i.test(t)) bad.push(t);
  return t.split('｜').map((x) => x.trim()).filter(Boolean).map((x) => `{${who ? cstr(who) : 'NULL'}, ${cstr(x)}}`);
}
// 原版一句台词是字符串，或者 [说话人, 文字]，说话人 me 是旁白
function fromLife(id, l) { return fromLife1(id, l); }
function fromLife1(id, l) {
  if (Array.isArray(l)) return l[0] === 'me' ? line(null, l[1]) : line(BY_NAME[l[0]] || l[0], l[1]);
  return line(id, l);
}
// 剧情脚本里只取 note（旁白）和 say（台词），遇到选项就停
function fromStory(steps) {
  const out = [];
  for (const s of steps) {
    if (s.prompt || s.call || s.end) break;
    if (s.if && s.else) { out.push(...fromStory(s.else)); continue; }
    if (s.if) continue;
    if (s.note) out.push(...line(null, s.note));
    if (s.say) out.push(...line(s.who ? BY_NAME[s.who] || null : null, s.say));
  }
  return out;
}

const L = [];
let nlines = 0;
L.push('/* 镇民台词、能点的东西的文字：由 tools/export-talk.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */');
L.push('#include "df_talk.h"', '');
const say = (name, lines) => {
  nlines += lines.length;
  L.push(`static const df_line ${name}[] = {\n    ${lines.join(',\n    ')},\n};`);
  return `{${name}, ${lines.length}}`;
};
const strs = (name, arr0) => {
  /* 随机挑一句的表：拆页的合成一句，删掉的去掉 */
  const arr = arr0.map((s) => me(s)).filter((s) => s !== DEL).map((s) => s.replace(/｜/g, ''));
  L.push(`static const char *const ${name}[] = {\n    ${arr.map((s) => cstr(s)).join(',\n    ')},\n};`);
  for (const s of arr) if (/涂鸦|tuya/i.test(s)) bad.push(s);
  return `${name}, ${arr.length}`;
};

const folkRows = [];
for (const id of FOLK) {
  const n = TOWNSFOLK[id], l = n.life || {}, U = id.toUpperCase();
  const hello = strs(`${U}_HELLO`, l.hello.lv0);
  const any = strs(`${U}_ANY`, l.hello.any || l.hello.lv0);
  const chat = strs(`${U}_CHAT`, l.chat || []);
  const days = (l.days || []).map((d, i) => say(`${U}_DAY${i}`, d.flatMap((x) => fromLife(id, x))));
  L.push(`static const df_say ${U}_DAYS[] = {${days.join(', ')}};`, '');
  folkRows.push(`{${cstr(id)}, ${cstr(n.name)}, ${n.portraitRow}, ${hello}, ${any}, ${chat}, ${U}_DAYS, ${days.length}}`);
}
L.push(`const df_folk DF_FOLK[] = {\n    ${folkRows.join(',\n    ')},\n};`);
L.push(`const int DF_NFOLK = ${FOLK.length};`, '');

const signTables = [];
for (const mid of MAPS_OUT) {
  const rows = [];
  for (const o of MAPS[mid].objects || []) {
    const key = o.run === 'shop.window' ? `shop.window:${o.args.shop}` : o.run;
    let lines;
    if (RUN_TEXT[key]) lines = line(null, RUN_TEXT[key]);
    else if (o.run && STORY[o.run] && !o.text) lines = fromStory(STORY[o.run]);
    else if (o.text) lines = line(null, o.text);
    if (!lines || !lines.length) throw new Error(`${mid} (${o.x},${o.y}) ${o.run} 没有文字`);
    rows.push(`{${o.x}, ${o.y}, ${say(`S_${mid.toUpperCase()}_${o.x}_${o.y}`, lines)}, ${RUN_ACT[o.run] || 0}}`);
  }
  L.push(`static const df_sign SIGNS_${mid.toUpperCase()}[] = {\n    ${rows.join(',\n    ')},\n};`, '');
  signTables.push(`{${cstr(mid)}, SIGNS_${mid.toUpperCase()}, ${rows.length}}`);
}
L.push(`const df_signs DF_SIGNS[] = {\n    ${signTables.join(',\n    ')},\n};`);
L.push(`const int DF_NSIGNS = ${signTables.length};`);

RW.done();
if (bad.length) { console.error('有不能对外的字：\n' + bad.join('\n')); process.exit(1); }
const out = join(ROOT, 'core/data/talk.c');
writeFileSync(out, L.join('\n') + '\n');
console.log(`写出 ${out}（镇民 ${FOLK.length}，地图 ${MAPS_OUT.length}，多句台词 ${nlines} 句）`);
