import { fadeOut as coreFadeOut, fadeIn as coreFadeIn, fadeTo, getFadeAlpha, resetFade, wait } from '../engine/core.js';
import { sayDialog, choiceMenu, askConfirm } from '../engine/ui.js';
import { audio } from '../engine/audio.js';
import { storage } from '../engine/storage.js';
import { BADGES, NUM } from '../data/config.js';
import { ITEMS, GEAR, OUTFITS, SHOPS } from '../data/items.js';
import { ALL_SPECIES, MOVES, ARCH, CARDS } from '../data/dinos/index.js';
import { TOWNSFOLK, TRAINERS } from '../data/townsfolk/index.js';
import * as storyData from '../data/story/index.js';
import { getGame, homeState, session, showToast } from './session.js';
import { clock, season } from './clock.js';
import { farm } from './farm.js';
import { social } from './social.js';
import { life } from './life.js';
import { bundles, fests } from './town.js';

const STORY = storyData.STORY || {};

const ui = {
  battle: null,
  ceremony: null,
  chapterCard: null,
  walk: null,
  warp: null,
  emote: null,
  shake: null,
};

export function bindUI(handlers = {}) {
  Object.assign(ui, handlers);
}

function subVars(text, vars) {
  const g = getGame();
  const me = (g && g.name) || '旅人';
  let out = String(text || '').replace(/\{me\}/g, me);
  if (!vars) return out;
  for (const k in vars) {
    const raw = vars[k];
    const display = k === 'sp' && ALL_SPECIES[raw] ? ALL_SPECIES[raw].name : raw;
    out = out.replaceAll('$' + k, String(display));
  }
  return out;
}

function resolveVal(v, vars) {
  if (typeof v === 'string' && v.startsWith('$') && vars && v.slice(1) in vars) {
    return vars[v.slice(1)];
  }
  return v;
}

export function checkTest(name, g = getGame()) {
  if (!name) return false;
  if (name === 'hasEgg') return !!g.egg;
  if (name.startsWith('bundle:')) {
    const id = name.slice(7);
    return bundles.done(id, g);
  }
  if (name === 'can:gym') {
    const c = session.canFight('gym');
    return !!(c && c.ok);
  }
  if (name === 'archTodo') {
    return (g.party || []).some((d) => !d.arch);
  }
  return false;
}

export function checkCond(cond, g = getGame()) {
  if (!cond) return true;
  if (typeof cond === 'string') return !!g.flags[cond];
  if (cond.flag) return !!g.flags[cond.flag];
  if (cond.badge) return (g.badges || []).includes(cond.badge);
  if (cond.badges != null) return (g.badges || []).length >= cond.badges;
  if (cond.test) return checkTest(cond.test, g);
  if (cond.not) return !checkCond(cond.not, g);
  if (Array.isArray(cond.all)) return cond.all.every((c) => checkCond(c, g));
  if (Array.isArray(cond.any)) return cond.any.some((c) => checkCond(c, g));
  return true;
}

async function runTeach(moveId, okSteps, g, vars) {
  const mv = MOVES[moveId];
  if (!mv) return;
  const party = g.party || [];
  if (!party.length) {
    await sayDialog('队伍里还没有恐龙伙伴，等领了伙伴再来学这招吧。');
    return;
  }
  const eligible = party.filter((d) => !(d.moves || []).some((m) => m.id === moveId));
  if (!eligible.length) {
    await sayDialog(`队里伙伴都已经记住「${mv.name}」啦！`);
    return;
  }
  const ok = await askConfirm(`要让哪位伙伴记下「${mv.name}」（${mv.desc || mv.kind}）吗？`);
  if (!ok) return;
  const opts = eligible.map((d) => `${ALL_SPECIES[d.sp]?.name || d.sp} (Lv${d.level})`);
  opts.push('暂不学习');
  const idx = await choiceMenu(opts, { title: `传授「${mv.name}」` });
  if (idx < 0 || idx >= eligible.length) return;
  const target = eligible[idx];
  if (!Array.isArray(target.moves)) target.moves = [];
  if (target.moves.length < 4) {
    target.moves.push({ id: moveId });
  } else {
    const slotOpts = target.moves.map((m) => `忘掉 ${MOVES[m.id]?.name || m.id}`);
    slotOpts.push('保留原招式，不学了');
    const sIdx = await choiceMenu(slotOpts, { title: '招式栏满 4 招，替换哪一招？' });
    if (sIdx < 0 || sIdx >= target.moves.length) return;
    target.moves[sIdx] = { id: moveId };
  }
  audio.playSfx('jingle');
  await sayDialog(`${ALL_SPECIES[target.sp]?.name || target.sp} 学会了「${mv.name}」！`);
  if (okSteps) await runList(okSteps, g, vars);
}

async function runTrainMenu(g) {
  const spots = [['留在落日镇', null]];
  if (g.flags.trip_saltbay) spots.push(['蒸汽支线 → 白盐湾 · 断轨老街', ['hk_street', 3, 7, 'right']]);
  if (g.flags.trip_rift) spots.push(['装甲矿车 → 千层峡口 · 前哨站', ['sz_street', 3, 7, 'right']]);
  if (spots.length === 1) {
    await sayDialog('列车员："蒸汽支线还没给散客发通行票呢，等赢得前两枚星章再过秋收驯龙祭再来买票吧。"');
    return;
  }
  const idx = await choiceMenu(spots.map((s) => s[0]), { title: '落日镇月台乘车' });
  if (idx <= 0 || !spots[idx][1]) return;
  const [toMap, tx, ty, dir] = spots[idx][1];
  const destName = spots[idx][0].split('→ ')[1] || '边疆下一站';
  if (ui.ceremony && ui.ceremony.trainRide) {
    await ui.ceremony.trainRide({ from: '落日镇', to: destName, lineName: '边疆蒸汽支线' });
  }
  if (ui.warp) await ui.warp(toMap, tx, ty, dir);
}

async function runShuttle(g) {
  const spots = [
    ['绿洲池塘边', ['route1', 8, 5, 'left']],
    ['镇公所合院', ['tower', 19, 18, 'up']],
    ['红砂牧道东口', ['route1', 38, 10, 'left']],
    ['不坐了', null],
  ];
  const idx = await choiceMenu(spots.map((s) => s[0]), { title: '短途马车驿站' });
  if (idx < 0 || !spots[idx][1]) return;
  const [m, x, y, dir] = spots[idx][1];
  if (ui.warp) await ui.warp(m, x, y, dir);
}

async function runArchTodo(g) {
  for (const d of g.party || []) {
    if (d.arch) continue;
    const spName = ALL_SPECIES[d.sp]?.name || d.sp;
    const opts = Object.keys(ARCH).map((k) => `${ARCH[k].name}：${ARCH[k].desc}`);
    const idx = await choiceMenu(opts, { title: `为 ${spName} 定下驯养流派`, cancellable: false });
    const k = Object.keys(ARCH)[Math.max(0, idx)];
    d.arch = k;
    audio.playSfx('ok');
    await sayDialog(`${spName} 今后按「${ARCH[k].name}」照料驯养！`);
  }
}

async function runEvolveCheck(g) {
  for (const d of g.party || []) {
    const sp = ALL_SPECIES[d.sp];
    if (!sp) continue;
    const targetForm = d.level >= 22 ? 3 : d.level >= 14 ? 2 : d.level >= 8 ? 1 : 0;
    if ((d.form || 0) < targetForm) {
      d.form = targetForm;
      audio.playSfx('jingle');
      await sayDialog(`${sp.name} 体格长成，晋升为「${['破壳', '亚成体', '成体', '古王'][targetForm]}」！`);
    }
    if (sp.branches && (d.form || 0) >= sp.branches.at && !d.br) {
      const opts = sp.branches.options.map((o) => `${o.name}：${o.pitch}`);
      const idx = await choiceMenu(opts, { title: `${sp.name} 形态分化选择`, cancellable: false });
      const pickOpt = sp.branches.options[Math.max(0, idx)];
      if (pickOpt) {
        d.br = pickOpt.id;
        audio.playSfx('jingle');
        await sayDialog(`${sp.name} 定型为「${pickOpt.name}」！`);
      }
    }
  }
  const unlocked = session.checkOutfits();
  if (unlocked.length && ui.ceremony && ui.ceremony.outfit) {
    for (const oid of unlocked) await ui.ceremony.outfit({ outfitId: oid });
  }
}

async function turnInLost(g) {
  const lostIds = Object.keys(g.bag || {}).filter((id) => (g.bag[id] | 0) > 0 && ITEMS[id] && ITEMS[id].k === 'lost');
  if (!lostIds.length) return;
  let total = 0;
  let cnt = 0;
  for (const id of lostIds) {
    const n = g.bag[id] | 0;
    cnt += n;
    total += n * (NUM.lostPay || 80);
    delete g.bag[id];
  }
  g.money = (g.money | 0) + total;
  audio.playSfx('jingle');
  await sayDialog(`老姜登记好你拾回的 ${cnt} 件遗失物件，照规矩发下 ${total} 银元拾遗赏金！`);
}

export async function openShop(shopId, g = getGame()) {
  if (shopId === 'mart') {
    await farm.openGeneralStore();
    return;
  }
  const shop = SHOPS[shopId];
  if (shop && Array.isArray(shop.stock)) {
    while (true) {
      const opts = shop.stock.map(([id, pr]) => `${ITEMS[id] ? ITEMS[id].name : id}  ${pr}银元`);
      opts.push('收好钱包离开');
      const idx = await choiceMenu(opts, { title: `${shop.name}（银元:${g.money | 0}）` });
      if (idx < 0 || idx === opts.length - 1) break;
      const [id, pr] = shop.stock[idx];
      if ((g.money | 0) < pr) {
        audio.playSfx('deny');
        await sayDialog('兜里的银元不够。');
        continue;
      }
      g.money -= pr;
      session.addItem(id, 1);
      audio.playSfx('item');
      showToast(`买下 ${ITEMS[id] ? ITEMS[id].name : id}`);
    }
    return;
  }
  await farm.openCounter(shopId);
}

async function runAct(node, g, vars) {
  const a = node.act;
  if (a === 'giveEgg') {
    const sp = resolveVal(node.sp, vars) || 'micropachy';
    g.egg = { sp, steps: node.steps || 120, name: '阿拓塞来的温热龙蛋' };
    audio.playSfx('item');
  } else if (a === 'restChair') {
    const h = homeState(g);
    if (h.seen.chairDay === clock.day()) {
      await sayDialog('今天已经在老柳躺椅上打过盹了，明天再来晒太阳吧。');
      return;
    }
    h.seen.chairDay = clock.day();
    const got = session.gainEnergy(NUM.rest || 2);
    audio.playSfx('heal');
    await sayDialog(`躺在绿洲老柳下的实木躺椅上听水声……舒缓回神了${got ? `（恢复 ${got} 格精力）` : ''}！`);
  } else if (a === 'shuttle') {
    await runShuttle(g);
  } else if (a === 'bundles') {
    await bundles.openBoard(g);
  } else if (a === 'trainMenu') {
    await runTrainMenu(g);
  } else if (a === 'lostCheck') {
    await turnInLost(g);
  } else if (a === 'healParty') {
    session.healParty();
    const d = session.rollDay();
    if (d && d.e < NUM.energy.max) session.gainEnergy(4);
    audio.playSfx('heal');
  } else if (a === 'helpBoard') {
    await social.openHelpBoard(g);
  } else if (a === 'calendar') {
    await season.openCalendar(TOWNSFOLK, homeState(g).j);
  } else if (a === 'openShop') {
    await openShop(node.shop || 'mart', g);
  } else if (a === 'evolveCheck') {
    await runEvolveCheck(g);
  } else if (a === 'archTodo') {
    await runArchTodo(g);
  } else if (a === 'saveNow') {
    await storage.saveNow();
    showToast('已记入营地木牌');
  } else if (a === 'chapterCard') {
    if (ui.chapterCard) await ui.chapterCard({ title: node.title, lines: node.lines || [] });
    else await sayDialog(`${node.title}\n${(node.lines || []).join('\n')}`);
  }
}

async function runOne(node, g, vars) {
  if (!node || typeof node !== 'object') return false;

  if (node.end) return 'end';

  if (node.if) {
    const pass = checkCond(node.if, g);
    const branch = pass ? node.then : node.else;
    if (branch) {
      const r = await runList(branch, g, vars);
      if (r === 'end') return 'end';
    }
    return false;
  }

  if (node.call) {
    const sub = STORY[node.call];
    if (sub) {
      const nextVars = Object.assign({}, vars || {}, node.with || {});
      const r = await runList(sub, g, nextVars);
      if (r === 'end') return 'end';
    }
    return false;
  }

  if (node.fade) {
    if (node.fade === 'out') {
      if (node.t != null && node.t <= 20) await fadeTo(0.32, 160);
      else await coreFadeOut(node.t || 280);
    } else {
      await coreFadeIn(node.t || 280);
    }
    return false;
  }

  if (node.note) {
    await sayDialog(subVars(node.note, vars));
    return false;
  }

  if (node.emote) {
    const iconMap = { '\u266a': 19, '...': 20, '?': 20, '\u2665': 21, '!': 22 };
    const idx = typeof node.icon === 'number' ? node.icon : (iconMap[node.icon] || 22);
    if (ui.emote) ui.emote(node.emote, idx, node.frames || 90);
    else if (node.emote !== 'me') life.triggerBubble(node.emote, idx, node.frames || 90);
    audio.playSfx(node.icon === '\u2665' ? 'ok' : node.icon === '!' ? 'alert' : 'tick');
    await wait(node.wait != null ? node.wait : 12);
    return false;
  }

  if (node.shake) {
    if (ui.shake) ui.shake(Math.max(4, (node.shake | 0) * 2));
    audio.playSfx('step');
    await wait(8);
    return false;
  }

  if (Array.isArray(node.choices) && node.choices.length) {
    const labels = node.choices.map((c) => subVars(c.label || c.text || '…', vars));
    const idx = await choiceMenu(labels, {
      title: node.title ? subVars(node.title, vars) : undefined,
      prompt: node.prompt ? subVars(node.prompt, vars) : undefined,
      cancellable: false,
    });
    const picked = node.choices[Math.max(0, idx)];
    if (picked) {
      if (picked.flag) g.flags[picked.flag] = true;
      if (picked.set) g.flags[picked.set] = true;
      if (Array.isArray(picked.heart)) {
        const [npcId, pts] = picked.heart;
        if (npcId && pts) {
          const delta = pts >= 5 ? Math.max(1, Math.round(pts / 10)) : pts;
          social.addAff(g, npcId, delta);
          const nm = (TOWNSFOLK[npcId] && TOWNSFOLK[npcId].name) || npcId;
          audio.playSfx('ok');
          showToast(`${nm} 好感提升了！`);
        }
      }
      if (picked.give) {
        const qty = picked.n || 1;
        session.addItem(picked.give, qty);
        audio.playSfx('item');
        const nm = ITEMS[picked.give] ? ITEMS[picked.give].name : picked.give;
        showToast(`获得 ${nm}×${qty}`);
      }
      if (Array.isArray(picked.steps)) {
        const r = await runList(picked.steps, g, vars);
        if (r === 'end') return 'end';
      }
    }
    return false;
  }

  if (node.say) {
    const msg = subVars(node.say, vars);
    const opts = {};
    if (node.expr != null) opts.expr = node.expr;
    if (node.who === 'me') {
      await sayDialog(`${g.name || '旅人'}：${msg}`, opts);
    } else if (node.who) {
      const sp = life.resolveSpeaker(node.who, g);
      if (sp) {
        opts.name = sp.name;
        await sayDialog(msg, opts);
      } else {
        await sayDialog(`${node.who}：${msg}`, opts);
      }
    } else {
      await sayDialog(msg, opts);
    }
    return false;
  }

  if (node.prompt) {
    await sayDialog(subVars(node.prompt, vars));
    return false;
  }

  if (node.ask) {
    const yes = await askConfirm(subVars(node.ask, vars));
    const branch = yes ? node.yes : node.no;
    if (branch) {
      const r = await runList(branch, g, vars);
      if (r === 'end') return 'end';
    }
    return false;
  }

  if (node.set) {
    const val = node.to !== undefined ? resolveVal(node.to, vars) : true;
    g.flags[node.set] = val;
    return false;
  }

  if (node.give) {
    const itemId = resolveVal(node.give, vars);
    const qty = node.n || 1;
    session.addItem(itemId, qty);
    audio.playSfx('item');
    const name = ITEMS[itemId] ? ITEMS[itemId].name : itemId;
    showToast(`获得 ${name}×${qty}`);
    return false;
  }

  if (node.dino) {
    const spId = resolveVal(node.dino, vars);
    const res = await session.addDino(spId, node.level || 5, true);
    if (ui.ceremony && ui.ceremony.newDino && res && res.dino) {
      await ui.ceremony.newDino({ dino: res.dino });
    }
    return false;
  }

  if (node.teach) {
    await runTeach(node.teach, node.ok, g, vars);
    return false;
  }

  if (node.walk) {
    if (ui.walk) await ui.walk(node.walk, node.path || []);
    return false;
  }

  if (node.warp) {
    const [m, tx, ty, dir] = node.warp;
    if (ui.warp) await ui.warp(m, tx, ty, dir || 'down');
    return false;
  }

  if (node.wild) {
    if (ui.battle) {
      const spId = resolveVal(node.wild, vars);
      const res = await ui.battle({ kind: 'wild', sp: spId, level: node.level || 3, noLose: !!node.noLose });
      if (res === 'lose' && !node.noLose) {
        if (node.lose) await runList(node.lose, g, vars);
        return 'end';
      }
    }
    return false;
  }

  if (node.fight) {
    if (ui.battle) {
      const tid = resolveVal(node.fight, vars);
      const t = TRAINERS[tid];
      const res = await ui.battle({ kind: node.gym ? 'gym' : 'trainer', trainerId: tid, trainer: t });
      if (res === 'win') {
        g.flags['tr_' + tid] = true;
      } else {
        if (node.lose) await runList(node.lose, g, vars);
        return 'end';
      }
    }
    return false;
  }

  if (node.badge) {
    const bid = node.badge;
    if (!g.badges.includes(bid)) {
      g.badges.push(bid);
      const b = BADGES.find((x) => x.id === bid) || { id: bid, name: bid, cap: 10 };
      if (ui.ceremony && ui.ceremony.badge) {
        await ui.ceremony.badge({ badge: b, party: g.party });
      } else {
        await sayDialog(`获得星章：【${b.name}】！`);
      }
      if (b.card && CARDS[b.card] && !g.cards.includes(b.card)) {
        g.cards.push(b.card);
        if (ui.ceremony && ui.ceremony.card) await ui.ceremony.card({ cardId: b.card });
      }
    }
    return false;
  }

  if (node.act) {
    await runAct(node, g, vars);
    return false;
  }

  return false;
}

export async function runList(list, g = getGame(), vars = null) {
  if (!Array.isArray(list)) return false;
  for (const node of list) {
    const r = await runOne(node, g, vars);
    if (r === 'end') return 'end';
  }
  return false;
}

export async function runStory(id, g = getGame(), vars = null) {
  const list = STORY[id];
  if (!list) return false;
  try {
    return await runList(list, g, vars);
  } finally {
    if (getFadeAlpha() > 0) await coreFadeIn(150);
    resetFade();
  }
}

export async function checkHeartEvent({ npcId = null, mapId = null, g = getGame() } = {}) {
  if (!g || !g.flags || !g.flags.intro_done) return false;
  const list = Array.isArray(storyData.HEART_EVENTS) ? storyData.HEART_EVENTS : [];
  for (const ev of list) {
    if (!ev || !ev.id || g.flags[ev.id]) continue;
    if (npcId != null && ev.npc && ev.npc !== npcId) continue;
    if (mapId != null && ev.map && ev.map !== mapId) continue;
    if (npcId == null && ev.npc && !ev.map) continue;
    if (ev.npc && social.hearts(ev.npc, g) < (ev.hearts || 0)) continue;
    if (ev.if && !checkCond(ev.if, g)) continue;
    g.flags[ev.id] = true;
    audio.playSfx('jingle');
    try {
      await runList(ev.steps || [], g);
    } finally {
      if (getFadeAlpha() > 0) await coreFadeIn(150);
      resetFade();
    }
    return true;
  }
  return false;
}

export const story = {
  bindUI,
  checkTest,
  checkCond,
  checkHeartEvent,
  runList,
  runStory,
  runEvolveCheck,
  openShop,
};
