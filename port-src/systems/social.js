import { pick, hashInt, clamp } from '../engine/util.js';
import { audio } from '../engine/audio.js';
import { sayDialog, choiceMenu, askConfirm } from '../engine/ui.js';
import { NUM } from '../data/config.js';
import { ITEMS, SHOPS } from '../data/items.js';
import { HELP_BOARD } from '../data/town_life.js';
import { TOWNSFOLK } from '../data/townsfolk/index.js';
import { getGame, homeState, session, showToast } from './session.js';
import { clock, season } from './clock.js';
import { life, LV_NAMES, affOf, npcLv, addAff, where, rosterIds } from './life.js';

export function weekKey() {
  return Math.floor((clock.day() - 1) / 7);
}

export function isBirthday(npc) {
  const s = npc && npc.social;
  if (!s || !s.bday) return false;
  const d = season.date(clock.day());
  return d.m === s.bday[0] && d.d === s.bday[1];
}

export function giftTier(npc, itemId) {
  const s = npc && npc.social;
  if (!s) return 2;
  if (s.love && s.love.includes(itemId)) return 4;
  if (s.like && s.like.includes(itemId)) return 3;
  if (s.hate && s.hate.includes(itemId)) return 0;
  if (s.no && s.no.includes(itemId)) return 1;
  return 2;
}

export function canGiftToday(npc, g = getGame()) {
  const h = homeState(g);
  const wk = weekKey();
  if (h.gw !== wk) {
    h.gw = wk;
    h.gc = {};
  }
  const used = (h.gc && h.gc[npc.id]) | 0;
  const maxPerWeek = (NUM.gift && NUM.gift.perWeek) || 2;
  const todayKey = `gd_${npc.id}`;
  if (h.seen[todayKey] === clock.day()) return { ok: false, reason: '今天已经送过礼物啦，改天再来。' };
  if (used >= maxPerWeek) return { ok: false, reason: `这周已经送过 ${npc.name} ${maxPerWeek} 回礼了，下周再表心意吧。` };
  return { ok: true, used, left: maxPerWeek - used };
}

export function giftableItems(g = getGame()) {
  const out = [];
  for (const id in g.bag || {}) {
    if ((g.bag[id] | 0) <= 0) continue;
    const it = ITEMS[id];
    if (!it || it.key || it.kind === 'rope') continue;
    out.push({ id, item: it, count: g.bag[id] | 0 });
  }
  return out;
}

export async function giveSpecificGift(npc, itemId, g = getGame()) {
  const chk = canGiftToday(npc, g);
  if (!chk.ok) {
    await sayDialog(`${npc.name}：${chk.reason}`, { name: npc.name, expr: 2 });
    return false;
  }
  if (!itemId || !ITEMS[itemId] || (g.bag[itemId] | 0) <= 0) {
    return false;
  }

  const tier = giftTier(npc, itemId);
  const s = npc.social || {};
  const bday = isBirthday(npc);
  const bondArr = (NUM.gift && NUM.gift.bond) || [0, 0, 0, 1, 2];
  let pts = bondArr[tier] || 0;
  if (tier === 0) pts = -1;
  if (bday && pts > 0) pts *= (NUM.gift && NUM.gift.bday) || 2;

  g.bag[itemId] -= 1;
  if (g.bag[itemId] <= 0) delete g.bag[itemId];

  const h = homeState(g);
  if (!h.gc) h.gc = {};
  h.gc[npc.id] = (h.gc[npc.id] | 0) + 1;
  h.seen[`gd_${npc.id}`] = clock.day();
  h.seen[`met_${npc.id}`] = true;

  if (tier >= 3) h.log.gr = (h.log.gr | 0) + 1;

  if (pts !== 0) addAff(g, npc.id, pts);
  session.noteTodo('gift');
  life.triggerBubble(npc.id, tier >= 2 ? 21 : 20, 120);

  const expr = tier >= 3 ? 1 : tier === 0 ? 2 : 0;
  if (bday) await sayDialog(`今天是 ${npc.name} 的生辰，收下这份心意格外高兴！`, { name: npc.name, expr: 1 });
  if (tier === 4) {
    audio.playSfx('jingle');
    await sayDialog(`${npc.name}：${s.yes || '这正是我最稀罕的！太谢谢你了。'}`, { name: npc.name, expr: 1 });
  } else if (tier === 3) {
    audio.playSfx('ok');
    await sayDialog(`${npc.name}：「哟，这玩意儿正合用，谢了。」`, { name: npc.name, expr: 1 });
  } else if (tier === 2) {
    audio.playSfx('tick');
    await sayDialog(`${npc.name}：「多谢，先搁边上收好。」`, { name: npc.name, expr: 0 });
  } else if (tier === 1) {
    audio.playSfx('tick');
    await sayDialog(`${npc.name}：「……嗯，收下了，不过我平时不太用得着这个。」`, { name: npc.name, expr });
  } else {
    audio.playSfx('deny');
    await sayDialog(`${npc.name}：${s.ugh || '……我实在不喜欢这个，下次别拿这种东西过来。'}`, { name: npc.name, expr: 2 });
  }
  return true;
}

export async function giveGift(npc, g = getGame()) {
  const chk = canGiftToday(npc, g);
  if (!chk.ok) {
    await sayDialog(`${npc.name}：${chk.reason}`, { name: npc.name });
    return false;
  }
  const items = giftableItems(g);
  if (!items.length) {
    await sayDialog('行囊里眼下没有能拿得出手的小物件或吃食。');
    return false;
  }
  const opts = items.map((x) => `${x.item.name} ×${x.count}`);
  opts.push('先收着不送');
  const idx = await choiceMenu(opts, { title: `送给 ${npc.name}${isBirthday(npc) ? ' [今日寿星！]' : ''}` });
  if (idx < 0 || idx >= items.length) return false;
  return giveSpecificGift(npc, items[idx].id, g);
}

export async function inviteEat(npc, g = getGame()) {
  const s = npc && npc.social;
  if (!s) return false;
  if (npcLv(g, npc.id) < 1) {
    await sayDialog(`${npc.name}：「咱俩还没熟到一块坐下吃锅子的地步呢，先多搭几句话吧。」`);
    return false;
  }
  const h = homeState(g);
  if (h.seen[`eat_${npc.id}`] === clock.day()) {
    await sayDialog(`${npc.name}：「今儿才一块用过热汤饭，明儿再约吧。」`);
    return false;
  }
  const shop = SHOPS[s.eat || 'inn_stove'] || SHOPS.inn_stove;
  const price = 100;
  const ok = await askConfirm(`请 ${npc.name} 去「${(shop && shop.name) || '老矿井灶台'}」吃顿热汤饭（花 ${price} 银元）？`);
  if (!ok) return false;
  if ((g.money | 0) < price) {
    await sayDialog('兜里的银元不够付这顿饭钱。');
    return false;
  }
  g.money -= price;
  h.seen[`eat_${npc.id}`] = clock.day();
  const mealMsg = session.meal(s.eat || 'inn_stove');
  audio.playSfx('heal');
  const lines = s.table && s.table.length ? s.table : ['热汤冒着白气，两人边吃边聊了半天边疆闲话。'];
  await sayDialog(`${npc.name}：「来，趁热端碗！」\n${pick(lines)}${mealMsg ? '\n' + mealMsg : ''}`);
  addAff(g, npc.id, 1);
  return true;
}

export async function askPartner(npc, g = getGame()) {
  if (npcLv(g, npc.id) < 3) {
    await sayDialog(`${npc.name}：「想约着结伴同游啊？等咱俩再交深些（「搭档」交情）再说吧。」`);
    return false;
  }
  const h = homeState(g);
  if (h.partner === npc.id) {
    const off = await askConfirm(`正跟 ${npc.name} 结伴中，要各自忙去吗？`);
    if (off) {
      h.partner = null;
      await sayDialog(`${npc.name}：「行，那有空再到镇上碰头。」`);
    }
    return true;
  }
  const yes = await askConfirm(`要邀 ${npc.name} 作为同行搭档吗？`);
  if (!yes) return false;
  h.partner = npc.id;
  audio.playSfx('jingle');
  await sayDialog(`${npc.name}：「走吧，这阵儿算我陪你跑一趟！有什么照应尽管开口。」`);
  return true;
}

export async function interactSocial(npc, mapId, g = getGame(), opts = {}) {
  if (!npc) return;
  if (opts.onRelayCheck) {
    const handled = await opts.onRelayCheck(npc);
    if (handled) return;
  }
  if (!npc.life) {
    await life.talkLife(npc, mapId, g);
    return;
  }
  const acts = ['搭话叙旧', '送份礼物'];
  if (npc.social && npcLv(g, npc.id) >= 1) acts.push('约顿热饭');
  if (npcLv(g, npc.id) >= 3) acts.push(homeState(g).partner === npc.id ? '暂别搭档' : '邀为搭档');
  if (opts.extraLabel) acts.push(opts.extraLabel);
  acts.push('挥手告别');

  const lv = npcLv(g, npc.id);
  const idx = await choiceMenu(acts, { title: `${npc.name}（${LV_NAMES[lv]}）` });
  if (idx < 0 || acts[idx] === '挥手告别') return;
  const pickAct = acts[idx];
  if (pickAct === '搭话叙旧') await life.talkLife(npc, mapId, g);
  else if (pickAct === '送份礼物') await giveGift(npc, g);
  else if (pickAct === '约顿热饭') await inviteEat(npc, g);
  else if (pickAct === '邀为搭档' || pickAct === '暂别搭档') await askPartner(npc, g);
  else if (opts.extraLabel && pickAct === opts.extraLabel && opts.onExtra) await opts.onExtra();
}

export function activeHelp(g = getGame()) {
  const h = homeState(g);
  const day = clock.day();
  if (h.td !== day || h.ti == null) {
    h.td = day;
    h.ti = hashInt(day * 97 + 13) % HELP_BOARD.length;
    h.ta = 0; // 0: 未接, 1: 已接/进行中, 2: 今日已结
    delete h.relayGot;
  }
  return { req: HELP_BOARD[h.ti], state: h.ta | 0, idx: h.ti };
}

export async function checkRelayNpc(npc, g = getGame()) {
  const { req, state } = activeHelp(g);
  if (!req || !req.relay || state !== 1) return false;
  const h = homeState(g);
  if (npc.id === req.relay && !h.relayGot) {
    h.relayGot = true;
    audio.playSfx('ok');
    await sayDialog(`${npc.name}：${req.got || '东西收到了，快回去复命领赏吧！'}`);
    addAff(g, npc.id, 1);
    return true;
  }
  return false;
}

export async function openHelpBoard(g = getGame()) {
  const h = homeState(g);
  const { req, state } = activeHelp(g);
  const fromName = (TOWNSFOLK[req.from] && TOWNSFOLK[req.from].name) || req.from;

  if (state === 2) {
    await sayDialog('今天布告栏上的委托已经顺顺当当结清啦，明早老姜再贴新的上来。');
    return;
  }
  if (state === 0) {
    await sayDialog(`【镇公所委托 · ${fromName}】\n${req.text}\n报酬：${req.pay} 银元`);
    const ok = await askConfirm('要揭下这张委托吗？');
    if (ok) {
      h.ta = 1;
      audio.playSfx('ok');
      showToast(`接下 ${fromName} 的委托`);
    }
    return;
  }

  // state === 1: in progress
  if (req.relay) {
    if (h.relayGot) {
      h.ta = 2;
      g.money = (g.money | 0) + req.pay;
      h.log.fc = (h.log.fc | 0) + 1;
      audio.playSfx('jingle');
      await sayDialog(`${fromName}：${req.thanks}\n（领到 ${req.pay} 银元跑腿费！）`);
      addAff(g, req.from, 1);
      session.noteTodo('beat');
      return;
    }
    const targetName = (TOWNSFOLK[req.relay] && TOWNSFOLK[req.relay].name) || req.relay;
    await sayDialog(`委托进行中：去把东西亲手交给 ${targetName} 吧！`);
    return;
  }

  const have = (g.bag[req.want] | 0);
  const wantItem = ITEMS[req.want];
  const wantName = wantItem ? wantItem.name : req.want;
  if (have >= req.n) {
    const ok = await askConfirm(`行囊里有 ${wantName}（${have}/${req.n}），要现在交差领 ${req.pay} 银元吗？`);
    if (!ok) return;
    g.bag[req.want] -= req.n;
    if (g.bag[req.want] <= 0) delete g.bag[req.want];
    h.ta = 2;
    g.money = (g.money | 0) + req.pay;
    h.log.fc = (h.log.fc | 0) + 1;
    audio.playSfx('jingle');
    await sayDialog(`${fromName}：${req.thanks}\n（领到 ${req.pay} 银元报酬！）`);
    addAff(g, req.from, 1);
    session.noteTodo('beat');
  } else {
    await sayDialog(`委托进行中：还需准备 ${wantName} ×${req.n}（当前 ${have}）。`);
  }
}

export function checkMailbox(g = getGame()) {
  const h = homeState(g);
  const inbox = h.mail;
  const pushOnce = (id, title, from, body, gift) => {
    if (h.seen[`mail_${id}`]) return;
    h.seen[`mail_${id}`] = true;
    inbox.push({ id, title, from, body, gift, read: false });
  };

  if (g.flags.got_starter && clock.day() >= 2) {
    pushOnce('welcome', '棉婶的糊窗纸条', '棉婶', '门外菜地昨夜替你翻好了头茬松土，别忘了每天浇一次水。', ['s_onion', 2]);
  }
  if ((g.badges || []).length >= 1) {
    pushOnce('badge1', '老姜的铁盒批条', '老姜', '拿到第一枚星章后荒原风大，巡哨时带上热咖啡稳心神。', ['coffee', 2]);
  }
  if (g.flags.trip_saltbay) {
    pushOnce('saltbay', '小满寄来的白盐信封', '小满', '听说白砚老师也在白盐湾采风！替我把新作的向日葵干花捎给他看看。', ['s_chili', 2]);
  }
  if (g.flags.trip_rift) {
    pushOnce('rift', '铁桂的矿道通行批复', '铁桂', '千层峡口温差大，这两杯冰黑咖和牛肉干随身留着顶用。', ['sz_bank', 2]);
  }
}

export async function openMailbox(g = getGame()) {
  checkMailbox(g);
  const h = homeState(g);
  if (!h.mail.length) {
    await sayDialog('屋角信箱里空空的，风沙只吹进来两片干草。');
    return;
  }
  while (true) {
    const opts = h.mail.map((m) => `${m.read ? ' ' : '★'}${m.title}（${m.from}）`);
    opts.push('合上信箱');
    const idx = await choiceMenu(opts, { title: '牧场木信箱' });
    if (idx < 0 || idx === h.mail.length) break;
    const m = h.mail[idx];
    m.read = true;
    await sayDialog(`【${m.from}来信】\n${m.body}`);
    if (m.gift && !m.claimed) {
      m.claimed = true;
      const [gid, qty] = m.gift;
      g.bag[gid] = (g.bag[gid] | 0) + qty;
      audio.playSfx('jingle');
      await sayDialog(`随信附上 ${ITEMS[gid] ? ITEMS[gid].name : gid} ×${qty}！`);
    }
  }
}

export function rosterInfo(g = getGame()) {
  const h = homeState(g);
  const wk = weekKey();
  const gc = h.gw === wk && h.gc ? h.gc : {};
  return rosterIds().map((id) => {
    const npc = TOWNSFOLK[id];
    const aff = affOf(g, id);
    const lv = npcLv(g, id);
    const pos = where(npc, g);
    const l = npc.life || {};
    const s = npc.social || {};
    return {
      id,
      name: npc.name,
      role: npc.role || l.duty || '',
      look: npc.look || 'duck:1',
      portraitRow: npc.portraitRow,
      bondDino: npc.bondDino,
      aff,
      hearts: life.affToHearts(aff),
      giftsThisWeek: gc[id] | 0,
      lv,
      lvName: LV_NAMES[lv],
      pos,
      bday: s.bday || null,
      perk: l.perk || '',
      bio: l.bio || [],
      love: (s.love || []).map((k) => (ITEMS[k] ? ITEMS[k].name : k)),
      hate: (s.hate || []).map((k) => (ITEMS[k] ? ITEMS[k].name : k)),
      met: !!h.seen[`met_${id}`],
      isPartner: h.partner === id,
    };
  });
}

export function hearts(npcId, g = getGame()) {
  return life.affToHearts(affOf(g, npcId));
}

export const social = {
  weekKey,
  isBirthday,
  giftTier,
  canGiftToday,
  giveGift,
  giveSpecificGift,
  inviteEat,
  askPartner,
  interactSocial,
  activeHelp,
  checkRelayNpc,
  openHelpBoard,
  checkMailbox,
  openMailbox,
  rosterInfo,
  hearts,
  addAff,
};
