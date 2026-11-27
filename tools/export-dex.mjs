#!/usr/bin/env node
// 把原版恐龙的图鉴文字（时代、食性、习性、一句性格、图鉴说明、四个形态的说明、分化后的说明）
// 导出成 core/data/dex.c。只导一次，之后直接改 C 文件（跟 dinos.c 一样）。
// 用法：node tools/export-dex.mjs
import { writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const { ALL_SPECIES } = await import(join(ROOT, 'port-src/data/dinos/index.js'));

// 时代叫法统一成「早/晚 + 某某世」；「巨蕨世」是故意不叫侏罗世（避开知名恐龙电影），照留
const ERA = { 白垩纪: '晚白垩世', '早二叠-三叠遗民': '早二叠世' };
const COMMS = { diurnal: '白天活动', crepuscular: '晨昏出没', migratory: '成群迁徙', solitary: '独来独往' };
const q = (s) => (s == null ? 'NULL' : JSON.stringify(s));

let out = `/* 恐龙图鉴的文字：由 tools/export-dex.mjs 从 duck-frontier 的 JS 原文导出，之后直接改这里。
 * 顺序跟 DF_SPECIES 一样（DF_SP_*）。forms 是破壳、亚成体、成体、古王四个形态各一句，NULL 用 dex；
 * br 是分化以后成体、古王两个形态的说明（按分化的先后），NULL 用 forms。 */
#include "df_dex.h"
#include <stddef.h>

const df_dex DF_DEX[DF_NSPECIES] = {
`;
for (const [id, sp] of Object.entries(ALL_SPECIES)) {
  const forms = [0, 1, 2, 3].map((i) => q(sp.dexForms?.[i] ?? null));
  const opts = sp.branches?.options || [];
  const br = [0, 1].map((k) => `{${q(opts[k]?.dexForms?.[2] ?? null)}, ${q(opts[k]?.dexForms?.[3] ?? null)}}`);
  const comms = (sp.comms || []).map((c) => COMMS[c] || c).join('、');
  out += `    [DF_SP_${id.toUpperCase()}] = {${q(ERA[sp.era] || sp.era)}, ${q(sp.diet)}, ${q(comms)},\n` +
    `        ${q(sp.persona)},\n        ${q(sp.dex)},\n        {${forms.join(',\n         ')}},\n        {${br.join(', ')}}},\n`;
}
out += '};\n';
writeFileSync(join(ROOT, 'core/data/dex.c'), out);
console.log('写出 core/data/dex.c：', Object.keys(ALL_SPECIES).length, '只');
