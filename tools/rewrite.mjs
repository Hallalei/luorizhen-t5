// 文案改写表 tools/rewrite.json：[{from, to, in}]。from 是原版原文（换完 {me}、$sp 之后），to 是离线版的说法。
// to 里的「｜」把一句拆成几页；to 为「（删）」就不要这句。in 是 story 或 talk，说明哪个导出脚本用它。
// 导出脚本跑完调 done()：表里属于自己的条目有没用上的（原文改了或抄错了）就报错。
import { readFileSync, existsSync } from 'node:fs';
import { join } from 'node:path';

export const DEL = '（删）';
export function loadRewrite(root, who) {
  const p = join(root, 'tools/rewrite.json');
  const list = existsSync(p) ? JSON.parse(readFileSync(p, 'utf8')) : [];
  const map = new Map(), used = new Set();
  for (const r of list) if (r.in === who || r.in === 'both') map.set(r.from, r.to);
  return {
    rw(s) {
      if (!map.has(s)) return s;
      used.add(s);
      return map.get(s);
    },
    done() {
      const miss = [...map.keys()].filter((k) => !used.has(k));
      if (miss.length) throw new Error(`rewrite.json 里有 ${miss.length} 条没对上原文：\n` + miss.join('\n'));
    },
  };
}
