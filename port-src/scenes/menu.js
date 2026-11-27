import * as core from '../engine/core.js';
const { input, pointer, screen, getFrame } = core;
import { COL, drawWoodPanel, drawPaperPanel, drawHearts, cursor, sayDialog, choiceMenu, hpBar } from '../engine/ui.js';
import { PAL, clear } from '../engine/gfx.js';
import { drawText, drawTextCenter, drawTextRight, wrapText } from '../engine/font.js';
import { audio } from '../engine/audio.js';
import { getImage, getCell, getDinoSprite, getDuckSprite, getPortraitSprite, getHudIcon } from '../engine/sprites.js';
import { storage } from '../engine/storage.js';
import { BADGES, NUM } from '../data/config.js';
import { ITEMS, OUTFITS } from '../data/items.js';
import { BUNDLES, KEEPS } from '../data/town_life.js';
import {
  ALL_SPECIES, SPECIES_ORDER, MOVES, MOVE_TYPES, LINES, VALUES, ARCH, FORMS,
} from '../data/dinos/index.js';
import { TOWNSFOLK } from '../data/townsfolk/index.js';
import { MAPS } from '../data/maps/index.js';
import { getGame, homeState, dinoMaxHp, dinoName, session, showToast } from '../systems/session.js';
import { season } from '../systems/clock.js';
import { life } from '../systems/life.js';
import { social } from '../systems/social.js';
import { bundles, expo } from '../systems/town.js';
import { askPlayerName } from './title.js';

export async function showChapterEnd({ title = '落日镇 · 旅途一段', lines = [], g = getGame() } = {}) {
  const safeLines = (Array.isArray(lines) ? lines : [])
    .filter((s) => typeof s === 'string' && s.trim().length > 0)
    .flatMap((s) => wrapText(s, 210));
  const badges = (g && Array.isArray(g.badges) ? g.badges : [])
    .map((id) => BADGES.find((b) => b.id === id))
    .filter(Boolean);

  audio.playSfx('jingle');
  let tick = 0;
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      clear(ctx, W, H, '#241811');
      const pw = Math.min(W - 16, 260);
      const ph = 152;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawTextCenter(ctx, title || '落日镇 · 里程碑', W / 2, oy + 12, '#9c4534');
      ctx.fillStyle = '#c4ae8c';
      ctx.fillRect(ox + 16, oy + 28, pw - 32, 1);

      let y = oy + 36;
      for (const ln of safeLines.slice(0, 6)) {
        drawTextCenter(ctx, ln, W / 2, y, COL.ink);
        y += 13;
      }
      if (badges.length) {
        const startX = Math.max(ox + 18, Math.floor(W / 2 - badges.length * 14));
        for (let i = 0; i < badges.length && i < 6; i++) {
          const bIdx = Math.max(0, BADGES.findIndex((b) => b.id === badges[i].id));
          ctx.drawImage(getCell('badges', bIdx, 0, 24, 24), startX + i * 28, oy + ph - 44);
        }
      }
      if (tick > 25) drawTextCenter(ctx, '点击或按确认继续旅程', W / 2, oy + ph - 18, COL.ink2);
    },
    (s, close) => {
      tick++;
      const ok = pointer.clicked || input.pressed('a') || input.pressed('b');
      if (pointer.clicked) pointer.consume();
      if (tick > 25 && ok) {
        audio.playSfx('ok');
        close();
      }
    },
  );
}

async function inspectDino(d) {
  const sp = ALL_SPECIES[d.sp] || {};
  const line = LINES[sp.line]?.name || sp.line || '';
  const val = VALUES[d.value]?.name || d.value || '沉稳';
  const arch = d.arch && ARCH[d.arch] ? ARCH[d.arch].name : '未定流派';
  const maxHp = dinoMaxHp(d);
  const formName = FORMS[d.form || 0] || '破壳';

  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20, 12, 8, 0.72)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 260);
      const isNarrow = pw < 230;
      const ph = isNarrow ? Math.min(H - 16, 224) : 158;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      const sprS = isNarrow ? 52 : 64;
      ctx.drawImage(getDinoSprite(d.sp), 0, 0, 64, 64, ox + 10, oy + 10, sprS, sprS);

      const ix = ox + sprS + 14;
      drawText(ctx, `${dinoName(d)}  Lv${d.level}`, ix, oy + 12, COL.ink);
      drawText(ctx, `${formName} · ${line}`, ix, oy + 26, COL.blue);
      drawText(ctx, `HP ${d.hp}/${maxHp} ${val}`, ix, oy + 40, COL.ink);
      drawText(ctx, `驯养:${arch}`, ix, oy + 54, COL.ink2);

      const divY = oy + (isNarrow ? 72 : 78);
      ctx.fillStyle = '#c4ae8c';
      ctx.fillRect(ox + 10, divY, pw - 20, 1);

      const mvs = (d.moves || []).slice(0, 4);
      const colW = isNarrow ? Math.floor((pw - 24) / 2) : 116;
      for (let i = 0; i < mvs.length; i++) {
        const m = MOVES[mvs[i].id] || {};
        const col = i % 2;
        const row = Math.floor(i / 2);
        const mx = ox + 12 + col * colW;
        const my = divY + 6 + row * 22;
        drawText(ctx, `${m.name || mvs[i].id}`, mx, my, COL.ink);
        drawText(ctx, `${MOVE_TYPES[m.type]?.name || m.type || ''} 气${m.cost ?? 0}`, mx, my + 10, COL.ink2);
      }

      const desc = wrapText(sp.dexForms?.[d.form || 0] || sp.persona || sp.dex || '', pw - 24).slice(0, isNarrow ? 4 : 2);
      for (let i = 0; i < desc.length; i++) drawText(ctx, desc[i], ox + 12, divY + 52 + i * 12, COL.ink2);
      drawTextRight(ctx, '点击/B关闭', ox + pw - 10, oy + ph - 16, COL.ink2);
    },
    (s, close) => {
      if (pointer.clicked || input.pressed('a') || input.pressed('b')) {
        pointer.consume();
        audio.playSfx('tick');
        close();
      }
    },
  );
}

async function openBoxMenu(g) {
  const box = g.box || [];
  if (!box.length) {
    await sayDialog('牧场寄养棚里眼下空着，所有伙伴都带在身边。');
    return;
  }
  while (true) {
    const opts = box.map((d) => `${dinoName(d)} Lv${d.level} (${FORMS[d.form || 0]})`);
    opts.push('关上棚门');
    const idx = await choiceMenu(opts, { title: `棉婶牧棚 (${box.length}只)` });
    if (idx < 0 || idx >= box.length) break;
    const d = box[idx];
    const act = await choiceMenu(['召回身边', '查看详情', '先留棚里'], { title: dinoName(d) });
    if (act === 0) {
      if ((g.party || []).length < 6) {
        box.splice(idx, 1);
        g.party.push(d);
        audio.playSfx('ok');
        showToast(`${dinoName(d)} 回到随行队伍`);
      } else {
        const sOpts = g.party.map((p) => `换下 ${dinoName(p)} Lv${p.level}`);
        sOpts.push('不换了');
        const si = await choiceMenu(sOpts, { title: '队伍已满 6 只，替下谁？' });
        if (si >= 0 && si < g.party.length) {
          const out = g.party[si];
          g.party[si] = d;
          box[idx] = out;
          audio.playSfx('ok');
          showToast(`${dinoName(d)} 换入队伍`);
        }
      }
    } else if (act === 1) {
      await inspectDino(d);
    }
  }
}

async function openDexMenu(g) {
  let tab = 0;
  let cursorIdx = 0;
  const moveTypes = Object.keys(MOVE_TYPES).filter((k) => k !== 'strike');

  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20, 12, 8, 0.72)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 280);
      const isNarrow = pw < 240;
      const ph = isNarrow ? Math.min(H - 16, 252) : 172;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 20, pw - 8, ph - 24);
      drawText(ctx, tab === 0 ? '《边疆手绘龙谱》' : '《裂隙博物手札》', ox + 10, oy + 4, '#fff8ea');
      drawTextRight(ctx, isNarrow ? '点退' : '←/→切页 · 点/B退', ox + pw - 10, oy + 4, '#eadcc3');

      if (tab === 0) {
        const total = SPECIES_ORDER.length;
        const pageSize = isNarrow ? 6 : 7;
        const pageStart = Math.floor(cursorIdx / pageSize) * pageSize;
        const listW = isNarrow ? pw - 20 : 146;
        for (let i = 0; i < pageSize && pageStart + i < total; i++) {
          const idx = pageStart + i;
          const spId = SPECIES_ORDER[idx];
          const sp = ALL_SPECIES[spId];
          const seen = !!(g.seen && g.seen[spId]);
          const caught = (g.pit && g.pit[spId]) | 0;
          const y = oy + 28 + i * 18;
          if (idx === cursorIdx) {
            ctx.fillStyle = 'rgba(224, 160, 48, 0.25)';
            ctx.fillRect(ox + 8, y - 1, listW, 16);
            cursor(ctx, ox + 10, y + 3);
          }
          const tag = caught > 0 ? '★' : seen ? '○' : '·';
          const label = seen ? `${String(idx + 1).padStart(2, '0')} ${tag} ${sp.name}` : `${String(idx + 1).padStart(2, '0')} · ？？？？？`;
          drawText(ctx, label, ox + 20, y, seen ? COL.ink : COL.ink2);
        }
        const selId = SPECIES_ORDER[cursorIdx];
        const sel = ALL_SPECIES[selId];
        if (isNarrow) {
          const py = oy + 144;
          drawPaperPanel(ctx, ox + 10, py, pw - 20, 74);
          if (g.seen && g.seen[selId]) {
            ctx.drawImage(getDinoSprite(selId), 0, 0, 64, 64, ox + 16, py + 5, 58, 58);
            drawText(ctx, `${sel.name}`, ox + 80, py + 12, COL.ink);
            drawText(ctx, `${LINES[sel.line]?.name || ''}`, ox + 80, py + 28, COL.blue);
            drawText(ctx, `收服:${(g.pit && g.pit[selId]) | 0}`, ox + 80, py + 44, COL.ink2);
          } else {
            drawTextCenter(ctx, '未目击此物种', ox + pw / 2, py + 30, COL.ink2);
          }
        } else if (g.seen && g.seen[selId]) {
          ctx.drawImage(getDinoSprite(selId), 0, 0, 64, 64, ox + pw - 86, oy + 34, 64, 64);
          drawTextCenter(ctx, `${LINES[sel.line]?.name || ''}`, ox + pw - 54, oy + 104, COL.blue);
          drawTextCenter(ctx, `收服:${(g.pit && g.pit[selId]) | 0}`, ox + pw - 54, oy + 118, COL.ink2);
        } else {
          drawPaperPanel(ctx, ox + pw - 84, oy + 38, 60, 60);
          drawTextCenter(ctx, '未目击', ox + pw - 54, oy + 62, COL.ink2);
        }
        drawTextRight(ctx, `${Object.keys(g.pit || {}).filter((k) => g.pit[k] > 0).length}/${total}`, ox + pw - 12, oy + ph - 18, COL.ink2);
      } else {
        const total = moveTypes.length;
        for (let i = 0; i < total; i++) {
          const tk = moveTypes[i];
          const mt = MOVE_TYPES[tk] || {};
          const y = oy + 28 + i * 15;
          if (i === cursorIdx) cursor(ctx, ox + 10, y + 3);
          ctx.drawImage(getCell('rubbings', i, 0, 16, 16), ox + 20, y - 1, 12, 12);
          const learnedCount = Object.keys(g.bugMoves || {}).filter((mid) => MOVES[mid]?.type === tk).length;
          drawText(ctx, `${mt.name || tk}`, ox + 36, y, COL.ink);
          drawText(ctx, `已拓 ${learnedCount} 招`, ox + (isNarrow ? pw - 68 : 102), y, COL.ink2);
        }
        const curType = moveTypes[cursorIdx];
        const curMt = MOVE_TYPES[curType] || {};
        if (isNarrow) {
          drawPaperPanel(ctx, ox + 10, oy + ph - 66, pw - 20, 54);
          drawText(ctx, curMt.name || curType, ox + 16, oy + ph - 60, '#9c4534');
          const notes = wrapText(curMt.note || '战场上见识此系生态招式即可补全拓片。', pw - 34).slice(0, 2);
          for (let i = 0; i < notes.length; i++) drawText(ctx, notes[i], ox + 16, oy + ph - 44 + i * 13, COL.ink);
        } else {
          drawPaperPanel(ctx, ox + pw - 104, oy + 30, 92, 110);
          drawTextCenter(ctx, curMt.name || curType, ox + pw - 58, oy + 38, '#9c4534');
          const notes = wrapText(curMt.note || '战场上见识此系生态招式即可补全拓片。', 80).slice(0, 5);
          for (let i = 0; i < notes.length; i++) drawText(ctx, notes[i], ox + pw - 98, oy + 56 + i * 13, COL.ink);
        }
      }
    },
    async (s, close) => {
      const W = core.W;
      const H = core.H;
      const len = tab === 0 ? SPECIES_ORDER.length : moveTypes.length;
      const pw = Math.min(W - 12, 280);
      const isNarrow = pw < 240;
      const ph = isNarrow ? Math.min(H - 16, 252) : 172;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);

      if (pointer.clicked) {
        if (!pointer.hit(ox, oy, pw, ph) || pointer.hit(ox + pw - 44, oy, 44, 20)) {
          pointer.consume();
          audio.playSfx('tick');
          close();
          return;
        }
        if (pointer.hit(ox, oy, pw - 44, 20)) {
          pointer.consume();
          tab = 1 - tab;
          cursorIdx = 0;
          audio.playSfx('tick');
          return;
        }
        if (tab === 0) {
          const pageSize = isNarrow ? 6 : 7;
          const pageStart = Math.floor(cursorIdx / pageSize) * pageSize;
          const listW = isNarrow ? pw - 20 : 146;
          for (let i = 0; i < pageSize && pageStart + i < len; i++) {
            const y = oy + 28 + i * 18;
            if (pointer.hit(ox + 8, y - 1, listW, 16)) {
              pointer.consume();
              cursorIdx = pageStart + i;
              const spId = SPECIES_ORDER[cursorIdx];
              if (g.seen && g.seen[spId]) {
                const sp = ALL_SPECIES[spId];
                await sayDialog(`【${sp.name} · ${sp.era} · ${sp.diet}】\n${sp.persona || ''}\n${sp.dex || ''}`);
              } else {
                await sayDialog('荒野中还没亲眼见过这种古生物。');
              }
              return;
            }
          }
        }
        pointer.consume();
      }

      if (input.repeat('up')) {
        cursorIdx = (cursorIdx - 1 + len) % len;
        audio.playSfx('tick');
      } else if (input.repeat('down')) {
        cursorIdx = (cursorIdx + 1) % len;
        audio.playSfx('tick');
      } else if (input.pressed('left') || input.pressed('right')) {
        tab = 1 - tab;
        cursorIdx = 0;
        audio.playSfx('tick');
      } else if (input.pressed('a') && tab === 0) {
        const spId = SPECIES_ORDER[cursorIdx];
        if (g.seen && g.seen[spId]) {
          const sp = ALL_SPECIES[spId];
          await sayDialog(`【${sp.name} · ${sp.era} · ${sp.diet}】\n${sp.persona || ''}\n${sp.dex || ''}`);
        } else {
          await sayDialog('荒野中还没亲眼见过这种古生物。');
        }
      } else if (input.pressed('b') || pointer.rightClicked) {
        pointer.consume();
        audio.playSfx('tick');
        close();
      }
    },
  );
}

async function openBadgesMenu(g) {
  const h = homeState(g);
  const stamps = expo.stampSummary(g);
  await screen(
    (ctx) => {
      const W = core.W;
      const H = core.H;
      ctx.fillStyle = 'rgba(20, 12, 8, 0.72)';
      ctx.fillRect(0, 0, W, H);
      const pw = Math.min(W - 12, 248);
      const isNarrow = pw < 230;
      const ph = 158;
      const ox = Math.floor((W - pw) / 2);
      const oy = Math.floor((H - ph) / 2);
      drawWoodPanel(ctx, ox, oy, pw, ph);
      drawPaperPanel(ctx, ox + 4, oy + 4, pw - 8, ph - 8);
      drawText(ctx, `${g.name || '旅人'} · 边疆星章与纪念物`, ox + 10, oy + 10, COL.ink);
      const cellS = Math.floor((pw - 26) / 4);
      for (let i = 0; i < BADGES.length; i++) {
        const b = BADGES[i];
        const got = (g.badges || []).includes(b.id);
        const col = i % 4;
        const row = Math.floor(i / 4);
        const bx = ox + 12 + col * (cellS + 1);
        const by = oy + 28 + row * 40;
        const bw = cellS - 3;
        drawPaperPanel(ctx, bx, by, bw, 36);
        if (got) ctx.drawImage(getCell('badges', i, 0, 24, 24), bx + Math.floor((bw - 24) / 2), by + 2);
        else drawTextCenter(ctx, '？', bx + bw / 2, by + 6, COL.ink2);
        drawTextCenter(ctx, b.name.slice(0, isNarrow ? 3 : 4), bx + bw / 2, by + 23, got ? COL.ink : COL.ink2);
      }
      const keeps = (h.keep || []).map((k) => KEEPS[k]?.name || k);
      drawText(ctx, `纪念物(${keeps.length})：${keeps.slice(0, 2).join('、') || '暂无'}`, ox + 14, oy + 114, COL.ink);
      drawText(ctx, `白盐信物 ${stamps.hk}/4  千层拓片 ${stamps.sz}/5`, ox + 14, oy + 129, COL.blue);
      drawTextRight(ctx, '点击/B返回', ox + pw - 12, oy + ph - 16, COL.ink2);
    },
    (s, close) => {
      if (pointer.clicked || input.pressed('a') || input.pressed('b')) {
        pointer.consume();
        audio.playSfx('tick');
        close();
      }
    },
  );
}

async function openWardrobeMenu(g) {
  const list = (g.wardrobe || ['lanyard']).map((id) => OUTFITS.find((o) => o.id === id)).filter(Boolean);
  if (!list.length) return;
  const opts = list.map((o) => `${o.id === g.outfit ? '★' : ' '}${o.name}`);
  opts.push('返回');
  const idx = await choiceMenu(opts, { title: '换身衣裳' });
  if (idx >= 0 && idx < list.length) {
    g.outfit = list[idx].id;
    audio.playSfx('ok');
    await sayDialog(`换上了「${list[idx].name}」：${list[idx].desc}`);
  }
}

const TABS_WIDE = ['行囊', '恐龙队', '镇民榜', '小镇图', '龙谱包'];
const TABS_NARROW = ['行囊', '龙队', '镇民', '全图', '龙谱'];

const WORLD_NODES = [
  { id: 'mine1', name: '古矿坑', rx: 0.46, ry: 0.14, hint: '后山北侧页岩古矿洞，嵌有发光琥珀脉与古老石碑。', dinos: '穴居龙 / 肿头龙 / 美颌龙' },
  { id: 'backhill', name: '后山汤泉', rx: 0.46, ry: 0.31, hint: '松林热泉池旁小憩即可恢复全队精力与恐龙体力！', dinos: '似鸟龙 / 嗜鸟龙 / 慈母龙' },
  { id: 'westwood', name: '西河湾', rx: 0.17, ry: 0.52, hint: '古苏铁密林被清溪隔开，双岸木桥通往风车草甸。', dinos: '微盗龙 / 鹦鹉嘴龙 / 板龙' },
  { id: 'route1', name: '落日镇', rx: 0.46, ry: 0.52, hint: '西部绿洲核心：牧场木屋、镇公所合院与老银矿酒馆。', dinos: '副栉龙 / 棘龙 / 古神翼龙' },
  { id: 'reedlake', name: '芦苇滩', rx: 0.46, ry: 0.78, hint: '镇南湖岸浅滩与垂钓木栈道，傍晚亮起石圈篝火。', dinos: '重爪龙 / 双型齿翼龙 / 北票龙' },
  { id: 'wild1', name: '红砂牧野', rx: 0.72, ry: 0.52, hint: '镇东赤红砂砾荒野与千层台地，初出茅庐历练首选。', dinos: '原角龙 / 迅猛龙 / 敏迷龙' },
  { id: 'hk_street', name: '白盐湾', rx: 0.84, ry: 0.24, hint: '蒸汽支线直达海港长堤与汐照擂台，盛产海盐鲜鱼。', dinos: '戟龙 / 翼手龙 / 甲龙' },
  { id: 'sz_street', name: '千层峡', rx: 0.84, ry: 0.78, hint: '装甲矿车直入叠层矿场市集与琥珀深峡擂台。', dinos: '羽暴龙 / 霸王龙 / 腕龙' },
];

const WORLD_LINKS = [
  ['mine1', 'backhill'],
  ['backhill', 'route1'],
  ['westwood', 'route1'],
  ['reedlake', 'route1'],
  ['route1', 'wild1'],
  ['wild1', 'hk_street'],
  ['wild1', 'sz_street'],
];

const MAP_TO_NODE = {
  route1: 'route1', tower: 'route1', b1: 'route1',
  backhill: 'backhill', mine1: 'mine1', westwood: 'westwood', reedlake: 'reedlake',
  wild1: 'wild1', gym1: 'wild1', route2: 'wild1', gym2: 'wild1',
  hk_street: 'hk_street', hk_beach: 'hk_street', hk_hall: 'hk_street', hk_gym: 'hk_street',
  sz_street: 'sz_street', sz_market: 'sz_street', sz_mold: 'sz_street', sz_lab: 'sz_street', sz_hall: 'sz_street',
};

function drawWorldMap(ctx, x, y, w, h, curMapId, selectedNodeId, t) {
  drawPaperPanel(ctx, x, y, w, h);
  const ix = x + 5;
  const iy = y + 5;
  const iw = w - 10;
  const ih = h - 22;

  // Hand-drawn biome washes on parchment
  ctx.fillStyle = '#d9e3c1';
  ctx.fillRect(ix, iy, Math.round(iw * 0.62), Math.round(ih * 0.65));
  ctx.fillStyle = '#e7cfab';
  ctx.fillRect(ix + Math.round(iw * 0.62), iy + Math.round(ih * 0.34), Math.round(iw * 0.38), Math.round(ih * 0.66));
  ctx.fillStyle = '#c4dce8';
  ctx.fillRect(ix + Math.round(iw * 0.64), iy, Math.round(iw * 0.36), Math.round(ih * 0.34));
  ctx.fillRect(ix + Math.round(iw * 0.25), iy + Math.round(ih * 0.68), Math.round(iw * 0.38), Math.round(ih * 0.32));

  const posOf = (n) => [ix + Math.round(n.rx * iw), iy + Math.round(n.ry * ih)];
  const nodeMap = {};
  for (const n of WORLD_NODES) nodeMap[n.id] = n;

  // Trails between regions
  ctx.strokeStyle = '#7c5334';
  ctx.lineWidth = 2;
  for (const [a, b] of WORLD_LINKS) {
    const na = nodeMap[a];
    const nb = nodeMap[b];
    if (!na || !nb) continue;
    const [ax, ay] = posOf(na);
    const [bx, by] = posOf(nb);
    ctx.beginPath();
    ctx.moveTo(ax, ay);
    ctx.lineTo(bx, by);
    ctx.stroke();
  }
  ctx.lineWidth = 1;

  // Compass rose top-left
  drawText(ctx, '北', ix + 4, iy + 2, '#8b4c24');

  const activeNodeId = MAP_TO_NODE[curMapId] || 'route1';
  const blink = (t >> 4) % 2 === 0;
  const hitNodes = [];

  for (const n of WORLD_NODES) {
    const [nx, ny] = posOf(n);
    const isHere = n.id === activeNodeId;
    const isSel = n.id === selectedNodeId;
    const unlocked = n.id === 'hk_street' ? !!MAPS.hk_street : n.id === 'sz_street' ? !!MAPS.sz_street : !!MAPS[n.id];

    if (isHere && blink) {
      ctx.strokeStyle = '#fde642';
      ctx.lineWidth = 2;
      ctx.beginPath();
      ctx.arc(nx, ny, 7, 0, Math.PI * 2);
      ctx.stroke();
      ctx.lineWidth = 1;
    } else if (isSel) {
      ctx.strokeStyle = '#9c4534';
      ctx.strokeRect(nx - 6, ny - 6, 12, 12);
    }

    ctx.fillStyle = isHere ? '#e84a36' : unlocked ? '#5b8a42' : '#8c7a66';
    ctx.fillRect(nx - 4, ny - 4, 8, 8);
    ctx.strokeStyle = '#241811';
    ctx.strokeRect(nx - 4.5, ny - 4.5, 9, 9);

    const ly = ny > iy + ih - 14 ? ny - 15 : ny + 6;
    drawTextCenter(ctx, n.name.slice(0, 4), nx, ly, isHere ? '#9c4534' : COL.ink);
    hitNodes.push({ n, nx, ny });
  }

  const curTitle = (MAPS[curMapId]?.name || '落日镇').split('·')[0].trim();
  drawText(ctx, `当前：${curTitle}（点地名看风物）`, ix + 2, y + h - 16, '#6c3e20');
  return hitNodes;
}

function getPauseLayout() {
  const W = core.W;
  const H = core.H;
  const safeArea = core.safeArea;
  const isTall = H > W || W < 260;
  const st = safeArea ? safeArea.top : 0;
  const sb = safeArea ? safeArea.bottom : 0;
  const pw = isTall ? W - 10 : Math.min(W - 10, 326);
  const ph = isTall ? Math.min(H - st - sb - 12, 360) : Math.min(H - st - sb - 10, 204);
  const ox = Math.floor((W - pw) / 2);
  const oy = Math.max(st + 4, Math.floor((st + H - sb - ph) / 2));
  const bodyY = oy + 20;
  const bodyH = ph - 20;
  const px = ox + 10;
  const py = bodyY + 10;
  const tabs = pw < 240 ? TABS_NARROW : TABS_WIDE;
  const tabW = Math.floor((pw - 24) / tabs.length);
  return { isTall, pw, ph, ox, oy, bodyY, bodyH, px, py, tabs, tabW };
}

export async function openPauseMenu(g = getGame(), initialTab = 0) {
  if (!g) return;
  let tab = initialTab | 0;
  let sel = 0;
  let mapSel = MAP_TO_NODE[g.map] || 'route1';

  await screen(
    (ctx) => {
      ctx.fillStyle = 'rgba(20, 12, 8, 0.68)';
      ctx.fillRect(0, 0, core.W, core.H);
      const { isTall, pw, ox, oy, bodyY, bodyH, px, py, tabs, tabW } = getPauseLayout();

      // Top 5 Wooden Tabs
      for (let i = 0; i < tabs.length; i++) {
        const tx = ox + i * tabW;
        const active = i === tab;
        const ty = active ? oy : oy + 3;
        drawWoodPanel(ctx, tx, ty, tabW - 2, 22);
        if (active) drawPaperPanel(ctx, tx + 2, ty + 2, tabW - 6, 18);
        drawTextCenter(ctx, tabs[i], tx + (tabW - 2) / 2, ty + 5, active ? COL.ink : '#fff8ea');
      }

      // Close [X] button
      drawWoodPanel(ctx, ox + pw - 22, oy + 2, 20, 18);
      drawTextCenter(ctx, '×', ox + pw - 12, oy + 4, '#fff8ea');

      // Main container
      drawWoodPanel(ctx, ox, bodyY, pw, bodyH);
      drawPaperPanel(ctx, ox + 4, bodyY + 4, pw - 8, bodyH - 8);

      const d = session.rollDay();

      if (tab === 0) {
        const ids = Object.keys(g.bag || {}).filter((k) => (g.bag[k] | 0) > 0 && ITEMS[k]);
        const listW = isTall ? pw - 20 : pw - 110;
        const vis = isTall ? Math.max(5, Math.floor((bodyH - 132) / 18)) : 6;
        const start = Math.max(0, Math.min(Math.max(0, ids.length - vis), sel - 2));
        drawText(ctx, `银元: ${g.money | 0} G   精力: ${d ? d.e : 20}/${NUM.energy.max}`, px, py, '#8b4c24');
        for (let i = 0; i < vis && start + i < ids.length; i++) {
          const id = ids[start + i];
          const it = ITEMS[id];
          const ry = py + 16 + i * 18;
          if (start + i === sel) {
            ctx.fillStyle = 'rgba(224, 160, 48, 0.25)';
            ctx.fillRect(px, ry - 1, listW, 16);
            cursor(ctx, px + 2, ry + 3);
          }
          if (it.iconIdx != null) ctx.drawImage(getHudIcon(it.iconIdx), px + 10, ry - 1);
          drawText(ctx, `${it.name}`, px + 30, ry + 1, COL.ink);
          drawTextRight(ctx, `×${g.bag[id]}`, px + listW - 6, ry + 1, COL.dim);
        }
        if (!ids.length) drawText(ctx, '行囊眼下空空的。', px + 10, py + 28, COL.dim);

        const selIt = ids[sel] ? ITEMS[ids[sel]] : null;
        const descY = isTall ? bodyY + bodyH - 94 : bodyY + bodyH - 46;
        drawPaperPanel(ctx, px, descY, pw - 20, 36);
        const desc = selIt ? (selIt.desc || '边疆日用物事。') : `眼下目标：${session.goalText()}`;
        wrapText(desc, pw - 34).slice(0, 2).forEach((ln, k) => drawText(ctx, ln, px + 6, descY + 5 + k * 13, COL.ink));

        const btns = ['使用/吃用', '保存记账', `声音:${audio.isMuted() ? '关' : '开'}`, '改名/目标'];
        if (isTall) {
          const bw = Math.floor((pw - 26) / 2);
          const by0 = bodyY + bodyH - 54;
          for (let i = 0; i < btns.length; i++) {
            const col = i % 2;
            const row = Math.floor(i / 2);
            const bx = px + col * (bw + 6);
            const by = by0 + row * 24;
            drawWoodPanel(ctx, bx, by, bw, 20);
            drawTextCenter(ctx, btns[i], bx + bw / 2, by + 4, '#fff8ea');
          }
        } else {
          const bx = ox + pw - 92;
          for (let i = 0; i < btns.length; i++) {
            drawWoodPanel(ctx, bx, py + 16 + i * 24, 80, 20);
            drawTextCenter(ctx, btns[i], bx + 40, py + 20 + i * 24, '#fff8ea');
          }
        }
      } else if (tab === 1) {
        const party = g.party || [];
        const listW = isTall ? pw - 20 : pw - 102;
        if (!party.length) {
          drawText(ctx, '还没领养恐龙伙伴，快去棉婶东厢暖棚挑一只吧！', px, py + 12, COL.dim);
        } else {
          for (let i = 0; i < party.length; i++) {
            const p = party[i];
            const ry = py + i * 24;
            if (i === sel) {
              ctx.fillStyle = 'rgba(224, 160, 48, 0.25)';
              ctx.fillRect(px, ry - 1, listW, 22);
              cursor(ctx, px + 2, ry + 6);
            }
            ctx.drawImage(getDinoSprite(p.sp), 0, 0, 64, 64, px + 10, ry, 20, 20);
            drawText(ctx, `${i === 0 ? '★' : ''}${dinoName(p)} Lv${p.level}`, px + 34, ry + 2, COL.ink);
            const mhp = dinoMaxHp(p);
            const hx = isTall ? px + pw - 74 : px + 148;
            hpBar(ctx, hx, ry + 6, 44, p.hp / Math.max(1, mhp));
            drawText(ctx, `${p.hp}/${mhp}`, hx, ry + 11, COL.ink2);
          }
        }
        const pBtns = ['看详录', '调首位', '牧棚交换', '分化流派'];
        if (isTall) {
          const bw = Math.floor((pw - 26) / 2);
          const by0 = bodyY + bodyH - 56;
          for (let i = 0; i < pBtns.length; i++) {
            const col = i % 2;
            const row = Math.floor(i / 2);
            const bx = px + col * (bw + 6);
            const by = by0 + row * 24;
            drawWoodPanel(ctx, bx, by, bw, 22);
            drawTextCenter(ctx, pBtns[i], bx + bw / 2, by + 5, '#fff8ea');
          }
        } else {
          const bx = ox + pw - 86;
          for (let i = 0; i < pBtns.length; i++) {
            drawWoodPanel(ctx, bx, py + 10 + i * 28, 74, 22);
            drawTextCenter(ctx, pBtns[i], bx + 37, py + 15 + i * 28, '#fff8ea');
          }
        }
      } else if (tab === 2) {
        const list = social.rosterInfo(g);
        const vis = isTall ? Math.max(5, Math.floor((bodyH - 36) / 30)) : 5;
        const start = Math.max(0, Math.min(Math.max(0, list.length - vis), sel - 2));
        drawText(ctx, '落日镇邻里十心榜（点击看详传）', px, py, '#8b4c24');
        for (let i = 0; i < vis && start + i < list.length; i++) {
          const r = list[start + i];
          const ry = py + 16 + i * 30;
          if (start + i === sel) {
            ctx.fillStyle = 'rgba(224, 160, 48, 0.25)';
            ctx.fillRect(px, ry - 1, pw - 20, 28);
          }
          const prow = r.portraitRow != null ? r.portraitRow : 1;
          ctx.drawImage(getPortraitSprite(prow, 0), 0, 0, 48, 48, px + 4, ry + 1, 24, 24);
          drawText(ctx, `${r.name}${r.isPartner ? '[伴]' : ''}`, px + 32, ry + 1, COL.ink);
          drawText(ctx, `${r.lvName}`, px + (isTall ? 74 : 80), ry + 1, COL.blue);
          drawHearts(ctx, px + 32, ry + 15, r.hearts, 10);
          const giftMark = r.giftsThisWeek >= 2 ? '送礼√√' : r.giftsThisWeek === 1 ? '送礼√○' : '送礼○○';
          drawTextRight(ctx, giftMark, ox + pw - 14, ry + 1, r.giftsThisWeek >= 2 ? '#489858' : COL.ink2);
          const locName = (r.pos && MAPS[r.pos[0]] && MAPS[r.pos[0]].name.split('·')[0].trim()) || '';
          drawTextRight(ctx, locName, ox + pw - 14, ry + 14, COL.dim);
        }
      } else if (tab === 3) {
        const mapBoxW = isTall ? pw - 20 : pw - 110;
        const mapBoxH = isTall ? bodyH - 54 : bodyH - 22;
        drawWorldMap(ctx, px, py, mapBoxW, mapBoxH, g.map, mapSel, getFrame());

        const mBtns = isTall ? ['公所月历', '星章信箱', '出货预览'] : ['镇公所月历', '星章与信物', '出货箱预览'];
        if (isTall) {
          const bw = Math.floor((pw - 32) / 3);
          const by = bodyY + bodyH - 36;
          for (let i = 0; i < mBtns.length; i++) {
            const bx = px + i * (bw + 6);
            drawWoodPanel(ctx, bx, by, bw, 24);
            drawTextCenter(ctx, mBtns[i], bx + bw / 2, by + 6, '#fff8ea');
          }
        } else {
          const bx = ox + pw - 94;
          for (let i = 0; i < mBtns.length; i++) {
            drawWoodPanel(ctx, bx, py + 12 + i * 32, 82, 24);
            drawTextCenter(ctx, mBtns[i], bx + 41, py + 18 + i * 32, '#fff8ea');
          }
        }
      } else if (tab === 4) {
        const h = homeState(g);
        drawText(ctx, `社区修缮包 (${(h.bun || []).length}/${BUNDLES.length})`, px, py, '#8b4c24');
        const rightTagX = isTall ? ox + pw - 16 : ox + pw - 102;
        for (let i = 0; i < BUNDLES.length; i++) {
          const b = BUNDLES[i];
          const p = bundles.progress(b, g);
          const ry = py + 16 + i * 18;
          const tag = p.done ? '√已成' : p.ready ? '★可交' : `${p.items.filter((x) => x.ok).length}/${p.items.length}`;
          drawText(ctx, `${b.name}`, px + 6, ry, p.done ? '#3a7a48' : COL.ink);
          drawTextRight(ctx, tag, rightTagX, ry, p.done ? '#3a7a48' : COL.ink2);
        }
        const dBtns = ['翻《龙谱》', '交修缮包', '衣橱换装'];
        if (isTall) {
          const bw = Math.floor((pw - 32) / 3);
          const by = bodyY + bodyH - 36;
          for (let i = 0; i < dBtns.length; i++) {
            const bx = px + i * (bw + 6);
            drawWoodPanel(ctx, bx, by, bw, 24);
            drawTextCenter(ctx, dBtns[i], bx + bw / 2, by + 6, '#fff8ea');
          }
        } else {
          const bx = ox + pw - 90;
          for (let i = 0; i < dBtns.length; i++) {
            drawWoodPanel(ctx, bx, py + 16 + i * 32, 78, 24);
            drawTextCenter(ctx, dBtns[i], bx + 39, py + 22 + i * 32, '#fff8ea');
          }
        }
      }
    },
    async (s, close) => {
      const { isTall, pw, ox, oy, bodyY, bodyH, px, py, tabs, tabW } = getPauseLayout();

      const listLen =
        tab === 0 ? Object.keys(g.bag || {}).filter((k) => (g.bag[k] | 0) > 0 && ITEMS[k]).length
          : tab === 1 ? (g.party || []).length
            : tab === 2 ? social.rosterInfo(g).length
              : tab === 4 ? BUNDLES.length : 1;

      if (pointer.clicked) {
        if (!pointer.hit(ox, oy, pw, bodyY + bodyH - oy) || pointer.hit(ox + pw - 24, oy, 24, 20)) {
          pointer.consume();
          audio.playSfx('back');
          close();
          return;
        }
        for (let i = 0; i < tabs.length; i++) {
          if (pointer.hit(ox + i * tabW, oy, tabW - 2, 22)) {
            pointer.consume();
            tab = i;
            sel = 0;
            audio.playSfx('tick');
            return;
          }
        }
        if (tab === 0) {
          const ids = Object.keys(g.bag || {}).filter((k) => (g.bag[k] | 0) > 0 && ITEMS[k]);
          const listW = isTall ? pw - 20 : pw - 110;
          const vis = isTall ? Math.max(5, Math.floor((bodyH - 132) / 18)) : 6;
          const start = Math.max(0, Math.min(Math.max(0, ids.length - vis), sel - 2));
          for (let i = 0; i < vis && start + i < ids.length; i++) {
            const ry = py + 16 + i * 18;
            if (pointer.hit(px, ry - 1, listW, 16)) {
              pointer.consume();
              sel = start + i;
              audio.playSfx('tick');
              return;
            }
          }
          const hitBtn = (i) => {
            if (isTall) {
              const bw = Math.floor((pw - 26) / 2);
              const by0 = bodyY + bodyH - 54;
              return pointer.hit(px + (i % 2) * (bw + 6), by0 + Math.floor(i / 2) * 24, bw, 20);
            }
            return pointer.hit(ox + pw - 92, py + 16 + i * 24, 80, 20);
          };
          if (hitBtn(0) && ids[sel]) {
            pointer.consume();
            const id = ids[sel];
            const it = ITEMS[id];
            if (it.use === 'heal' && g.party.length) {
              const pOpts = g.party.map((d) => `${dinoName(d)} ${d.hp}/${dinoMaxHp(d)}`);
              pOpts.push('取消');
              const pi = await choiceMenu(pOpts, { title: `喂食 ${it.name}` });
              if (pi >= 0 && pi < g.party.length) {
                const d = g.party[pi];
                session.takeItem(id, 1);
                d.hp = Math.min(dinoMaxHp(d), d.hp + (it.amount || 20));
                audio.playSfx('heal');
                showToast(`${dinoName(d)} 回复了体力`);
              }
            } else if (it.k === 'food' && session.metered()) {
              session.takeItem(id, 1);
              session.drink(3);
              audio.playSfx('heal');
              showToast(`吃下 ${it.name}，精力舒缓了`);
            } else {
              await sayDialog(`${it.name}：${it.desc || '可在镇上或牧场使用。'}`);
            }
            return;
          }
          if (hitBtn(1)) {
            pointer.consume();
            const ok = await storage.saveNow();
            audio.playSfx(ok ? 'ok' : 'deny');
            showToast(ok ? '营地木牌已记账' : '保存失败');
            return;
          }
          if (hitBtn(2)) {
            pointer.consume();
            const m = audio.toggleMute();
            showToast(m ? '已静音' : '开启音效');
            return;
          }
          if (hitBtn(3)) {
            pointer.consume();
            const sub = await choiceMenu(['查看眼下目标', '修改站牌名字', '返回'], { title: '杂务' });
            if (sub === 0) await sayDialog(`眼下目标：${session.goalText()}`);
            else if (sub === 1) {
              const nm = await askPlayerName({ title: '修改登记名字', initial: g.name });
              if (nm) { g.name = nm; showToast(`名字改为 ${nm}`); }
            }
            return;
          }
        } else if (tab === 1) {
          const party = g.party || [];
          const listW = isTall ? pw - 20 : pw - 102;
          for (let i = 0; i < party.length; i++) {
            const ry = py + i * 24;
            if (pointer.hit(px, ry - 1, listW, 22)) {
              pointer.consume();
              sel = i;
              audio.playSfx('tick');
              return;
            }
          }
          const hitPBtn = (i) => {
            if (isTall) {
              const bw = Math.floor((pw - 26) / 2);
              const by0 = bodyY + bodyH - 56;
              return pointer.hit(px + (i % 2) * (bw + 6), by0 + Math.floor(i / 2) * 24, bw, 22);
            }
            return pointer.hit(ox + pw - 86, py + 10 + i * 28, 74, 22);
          };
          if (hitPBtn(0) && party[sel]) {
            pointer.consume();
            await inspectDino(party[sel]);
            return;
          }
          if (hitPBtn(1) && party[sel] && sel > 0) {
            pointer.consume();
            const tmp = party[0]; party[0] = party[sel]; party[sel] = tmp; sel = 0;
            audio.playSfx('ok');
            showToast(`${dinoName(party[0])} 排到首位`);
            return;
          }
          if (hitPBtn(2)) {
            pointer.consume();
            await openBoxMenu(g);
            return;
          }
          if (hitPBtn(3) && party[sel]) {
            pointer.consume();
            const d = party[sel];
            const sp = ALL_SPECIES[d.sp] || {};
            if (sp.branches && (d.form || 0) >= sp.branches.at && !d.br) {
              const bOpts = sp.branches.options.map((o) => `${o.name}：${o.pitch}`);
              const bi = await choiceMenu(bOpts, { title: `${sp.name} 分化选择` });
              if (bi >= 0 && sp.branches.options[bi]) {
                d.br = sp.branches.options[bi].id;
                audio.playSfx('jingle');
                showToast(`分化为 ${sp.branches.options[bi].name}`);
              }
            } else if (!d.arch) {
              const aKeys = Object.keys(ARCH);
              const ki = await choiceMenu(aKeys.map((k) => `${ARCH[k].name}：${ARCH[k].desc}`), { title: '选定驯养流派' });
              if (ki >= 0) { d.arch = aKeys[ki]; audio.playSfx('ok'); }
            } else {
              await sayDialog(`${dinoName(d)} 眼下流派：${ARCH[d.arch]?.name || '未定'}。`);
            }
            return;
          }
        } else if (tab === 2) {
          const list = social.rosterInfo(g);
          const vis = isTall ? Math.max(5, Math.floor((bodyH - 36) / 30)) : 5;
          const start = Math.max(0, Math.min(Math.max(0, list.length - vis), sel - 2));
          for (let i = 0; i < vis && start + i < list.length; i++) {
            const ry = py + 16 + i * 30;
            if (pointer.hit(px, ry - 1, pw - 20, 28)) {
              pointer.consume();
              sel = start + i;
              const r = list[sel];
              const bdayStr = r.bday ? `${r.bday[0]}月${r.bday[1]}日` : '未知';
              const lines = [
                `${r.role} · 生辰 ${bdayStr} · 本周送礼 ${r.giftsThisWeek}/2`,
                r.perk ? `照应：${r.perk}` : '',
                r.love.length ? `偏爱：${r.love.join('、')}` : '',
                r.bio[0] || '',
              ].filter(Boolean);
              await sayDialog(lines.join('\n'), { name: r.name, portrait: r.portraitRow, hearts: r.hearts });
              return;
            }
          }
        } else if (tab === 3) {
          const mapBoxW = isTall ? pw - 20 : pw - 110;
          const mapBoxH = isTall ? bodyH - 54 : bodyH - 22;
          const ix = px + 5;
          const iy = py + 5;
          const iw = mapBoxW - 10;
          const ih = mapBoxH - 22;
          for (const n of WORLD_NODES) {
            const nx = ix + Math.round(n.rx * iw);
            const ny = iy + Math.round(n.ry * ih);
            if (pointer.hit(nx - 14, ny - 14, 28, 28)) {
              pointer.consume();
              mapSel = n.id;
              audio.playSfx('tick');
              await sayDialog(`【${n.name}】${n.hint}\n常出没龙种：${n.dinos}`);
              return;
            }
          }
          const hitMBtn = (i) => {
            if (isTall) {
              const bw = Math.floor((pw - 32) / 3);
              return pointer.hit(px + i * (bw + 6), bodyY + bodyH - 36, bw, 24);
            }
            return pointer.hit(ox + pw - 94, py + 12 + i * 32, 82, 24);
          };
          if (hitMBtn(0)) {
            pointer.consume();
            await season.openCalendar(TOWNSFOLK, homeState(g).j);
            return;
          }
          if (hitMBtn(1)) {
            pointer.consume();
            await openBadgesMenu(g);
            return;
          }
          if (hitMBtn(2)) {
            pointer.consume();
            const bd = session.shippingBreakdown(g);
            await sayDialog(bd.total ? `今晚出货箱已放入 ${bd.items.length} 项货物，明早结算可得 ${bd.total} G！` : '出货箱里空空的，收完菜/钓完鱼可以放进去。');
            return;
          }
        } else if (tab === 4) {
          const hitDBtn = (i) => {
            if (isTall) {
              const bw = Math.floor((pw - 32) / 3);
              return pointer.hit(px + i * (bw + 6), bodyY + bodyH - 36, bw, 24);
            }
            return pointer.hit(ox + pw - 90, py + 16 + i * 32, 78, 24);
          };
          if (hitDBtn(0)) {
            pointer.consume();
            await openDexMenu(g);
            return;
          }
          if (hitDBtn(1)) {
            pointer.consume();
            await bundles.claimReady(g);
            return;
          }
          if (hitDBtn(2)) {
            pointer.consume();
            await openWardrobeMenu(g);
            return;
          }
        }
        pointer.consume();
      }

      if (pointer.wheel && listLen > 0) {
        const dir = pointer.wheel > 0 ? 1 : -1;
        pointer.consume();
        sel = (sel + dir + listLen) % listLen;
        audio.playSfx('tick');
      }
      if (input.pressed('left')) {
        tab = (tab - 1 + tabs.length) % tabs.length;
        sel = 0;
        audio.playSfx('tick');
      } else if (input.pressed('right')) {
        tab = (tab + 1) % tabs.length;
        sel = 0;
        audio.playSfx('tick');
      } else if (input.repeat('up') && listLen > 0) {
        sel = (sel - 1 + listLen) % listLen;
        audio.playSfx('tick');
      } else if (input.repeat('down') && listLen > 0) {
        sel = (sel + 1) % listLen;
        audio.playSfx('tick');
      } else if (input.pressed('b') || input.pressed('start') || pointer.rightClicked) {
        pointer.consume();
        audio.playSfx('back');
        close();
      }
    },
  );
}

export const menu = { open: openPauseMenu, chapterEnd: showChapterEnd };
