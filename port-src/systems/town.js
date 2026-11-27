import { pick, clamp } from '../engine/util.js';
import { audio } from '../engine/audio.js';
import { sayDialog, choiceMenu, askConfirm } from '../engine/ui.js';
import { BADGES, NUM } from '../data/config.js';
import { ITEMS } from '../data/items.js';
import { BUNDLES, FESTS, FEST, KEEPS } from '../data/town_life.js';
import { ALL_SPECIES } from '../data/dinos/index.js';
import { getGame, homeState, showToast } from './session.js';
import { clock, season } from './clock.js';

function countFriends(g, minLv) {
  const th = NUM.bond[minLv - 1] ?? 9;
  const aff = homeState(g).aff || {};
  let n = 0;
  for (const id in aff) if ((aff[id] | 0) >= th) n++;
  return n;
}

function needProgress(spec, g) {
  const [text, key, goal] = spec;
  const h = homeState(g);
  const [kind, a, b] = key.split(':');
  let cur = 0;
  if (kind === 'caughtLine') {
    const pit = g.pit || {};
    cur = Object.keys(pit).filter((id) => pit[id] > 0 && ALL_SPECIES[id] && ALL_SPECIES[id].line === a).length;
  } else if (kind === 'badge') {
    cur = (g.badges || []).includes(a) ? 1 : 0;
  } else if (kind === 'friends') {
    cur = countFriends(g, Number(a) || 2);
  } else if (kind === 'log') {
    cur = (h.log && h.log[a]) | 0;
  } else if (kind === 'four') {
    const arr = (h.log && h.log[a]) || [[], [], [], []];
    cur = arr.reduce((sum, s) => sum + (Array.isArray(s) ? s.length : 0), 0);
  } else if (kind === 'alarm') {
    cur = h.alarm | 0;
  } else if (kind === 'form') {
    const minForm = Number(a) || 1;
    const all = [...(g.party || []), ...(g.box || [])];
    cur = all.filter((d) => (d.form || 0) >= minForm).length;
  } else if (kind === 'custom' && b) {
    cur = g.flags[b] ? 1 : 0;
  }
  return { text, cur: Math.min(goal, cur), goal, ok: cur >= goal };
}

export const bundles = {
  list: BUNDLES,
  done(id, g = getGame()) {
    return !!(homeState(g).bun || []).includes(id);
  },
  countDone(g = getGame()) {
    return (homeState(g).bun || []).length;
  },
  progress(b, g = getGame()) {
    const items = b.needs.map((n) => needProgress(n, g));
    return { items, ready: items.every((x) => x.ok), done: bundles.done(b.id, g) };
  },
  async claimReady(g = getGame(), onCelebrate) {
    const h = homeState(g);
    let any = false;
    for (const b of BUNDLES) {
      if (h.bun.includes(b.id)) continue;
      const p = bundles.progress(b, g);
      if (!p.ready) continue;
      h.bun.push(b.id);
      any = true;
      audio.playSfx('jingle');
      await sayDialog(`修缮包「${b.name}」齐活了！\n${b.done}`);
      if (b.give) {
        if (b.give.plots) h.farm.n = Math.max(h.farm.n, b.give.plots);
        if (b.give.gear && !h.gear[b.give.gear]) h.gear[b.give.gear] = true;
        if (b.give.money) g.money = (g.money | 0) + b.give.money;
        if (b.give.keep && !h.keep.includes(b.give.keep)) h.keep.push(b.give.keep);
      }
      if (b.after) await sayDialog(b.after);
      if (onCelebrate) await onCelebrate(b);
    }
    if (h.bun.length >= BUNDLES.length && !g.flags.line_on) {
      g.flags.line_on = true;
      if (!h.keep.includes('line')) h.keep.push('line');
      audio.jingle('badge');
      await sayDialog('落日镇六张社区修缮包全数完工！站前立起了「拓荒开拓者纪念碑」。');
    }
    return any;
  },
  async openBoard(g = getGame()) {
    await bundles.claimReady(g);
    const h = homeState(g);
    while (true) {
      const opts = BUNDLES.map((b) => {
        const p = bundles.progress(b, g);
        const tag = p.done ? '已成' : p.ready ? '可交' : `${p.items.filter((x) => x.ok).length}/${p.items.length}`;
        return `${b.name} [${tag}]`;
      });
      opts.push('收起木板');
      const idx = await choiceMenu(opts, { title: `工坊修缮包 (${h.bun.length}/${BUNDLES.length})` });
      if (idx < 0 || idx === BUNDLES.length) break;
      const b = BUNDLES[idx];
      const p = bundles.progress(b, g);
      const lines = [`【${b.name}】回报：${b.gives}`];
      for (const it of p.items) lines.push(`${it.ok ? '[√]' : '[ ]'} ${it.text} (${it.cur}/${it.goal})`);
      if (p.done) lines.push('状态：已经修缮妥当。');
      await sayDialog(lines.join('\n'));
    }
  },
};

function sameDate(a, m, d) {
  return a && a[0] === m && a[1] === d;
}

function daysBetween(m1, d1, m2, d2) {
  const toAbs = (m, d) => (m - 1) * 30 + d;
  let diff = toAbs(m2, d2) - toAbs(m1, d1);
  if (diff < 0) diff += 360;
  return diff;
}

export const fests = {
  today() {
    const d = season.date(clock.day());
    return FESTS.find((f) => sameDate(f.at, d.m, d.d)) || null;
  },
  active() {
    const d = season.date(clock.day());
    const out = [];
    for (const f of FESTS) {
      if (!f.live) {
        if (sameDate(f.at, d.m, d.d)) out.push(f);
      } else {
        const diff = daysBetween(f.at[0], f.at[1], d.m, d.d);
        if (diff >= 0 && diff < FEST.days) out.push(f);
      }
    }
    return out;
  },
  isOn(id) {
    return fests.active().some((f) => f.id === id);
  },
  async openBoard() {
    const act = fests.active();
    const d = season.date(clock.day());
    const lines = act.length
      ? act.map((f) => `【进行中】${f.name}：${f.note}`)
      : [`今日 ${d.m}月${d.d}日 镇上风平浪静。`, ...FESTS.slice(0, 4).map((f) => `${f.at[0]}/${f.at[1]} ${f.name}`)];
    await sayDialog(lines.join('\n'));
  },
  async openFishing(g = getGame()) {
    const h = homeState(g);
    const n = h.fest.fish | 0;
    if (!fests.isOn('fishing')) {
      await sayDialog('老姜："冰鳞冬钓赛每年 12 月 5 日连开三天，眼下还没开锣，先把鱼竿擦亮吧。"');
      return;
    }
    await sayDialog(`老姜："冰鳞冬钓赛开锣了！三天里你在绿洲一共钓上 ${n} 条河鲜。"`);
    for (const tier of FEST.fishing.tiers) {
      const fk = 'fish_' + tier.n;
      if (n >= tier.n && !h.fest[fk]) {
        h.fest[fk] = true;
        audio.playSfx('jingle');
        if (tier.money) {
          g.money = (g.money | 0) + tier.money;
          await sayDialog(`老姜："钓够 ${tier.n} 条了！拿好 ${tier.money} 银元彩头！"`);
        }
        if (tier.keep && !h.keep.includes(tier.keep)) {
          h.keep.push(tier.keep);
          const kp = KEEPS[tier.keep];
          await sayDialog(`收获纪念物【${kp ? kp.name : tier.keep}】！`);
        }
        if (tier.item) {
          const [id, cnt] = tier.item;
          g.bag[id] = (g.bag[id] | 0) + cnt;
          await sayDialog(`获赠 ${ITEMS[id] ? ITEMS[id].name : id}×${cnt}！`);
        }
      }
    }
  },
  async openMarket(g = getGame()) {
    const slot = clock.slot();
    if (!fests.isOn('market') || !FEST.market.slots.includes(slot)) {
      await sayDialog('雪夜篝火市集只在 12 月 12 日起的傍晚到夜里摆摊。');
      return;
    }
    const h = homeState(g);
    while (true) {
      const opts = FEST.market.stall.map(([id, pr]) => `${ITEMS[id] ? ITEMS[id].name : id}  ${pr}银元`);
      const lampBought = h.keep.includes(FEST.market.lamp.keep);
      if (!lampBought) opts.push(`纪念雪夜小灯笼  ${FEST.market.lamp.price}银元`);
      opts.push('收摊走开');
      const idx = await choiceMenu(opts, { title: `雪夜篝火摊（银元:${g.money | 0}）` });
      if (idx < 0 || idx === opts.length - 1) break;
      if (!lampBought && idx === opts.length - 2) {
        if ((g.money | 0) < FEST.market.lamp.price) {
          await sayDialog('兜里银元不够买这盏小灯笼。');
          continue;
        }
        g.money -= FEST.market.lamp.price;
        h.keep.push(FEST.market.lamp.keep);
        audio.playSfx('jingle');
        await sayDialog(`买下【${KEEPS[FEST.market.lamp.keep].name}】，暖光晃得雪花都发甜。`);
      } else {
        const [id, pr] = FEST.market.stall[idx];
        if ((g.money | 0) < pr) {
          await sayDialog('银元还差一点。');
          continue;
        }
        g.money -= pr;
        g.bag[id] = (g.bag[id] | 0) + 1;
        audio.playSfx('ok');
        showToast(`买下 ${ITEMS[id] ? ITEMS[id].name : id}`);
      }
    }
  },
  async openGala(g = getGame(), targetChoices = []) {
    if (!fests.isOn('gala')) {
      await sayDialog('小满："守岁交换礼每年 1 月 15 日连开三天，到时候来找我抽木签！"');
      return;
    }
    const h = homeState(g);
    if (!h.fest.gala_to) {
      const pool = targetChoices.length ? targetChoices : ['maisui', 'laojiang', 'mianshen', 'jiutong', 'atuo', 'laodeng'];
      h.fest.gala_to = pick(pool);
      await sayDialog('小满："快抓一根木签……抽中谁，待会儿就替他送一份压岁礼！"');
    }
    if (h.fest.gala_done) {
      await sayDialog('小满："今年的守岁木筹已经换完啦，明年再一起守夜！"');
      return;
    }
    const ok = await askConfirm(`要把手头的守岁礼签交差，领回大家合凑的回礼吗？`);
    if (!ok) return;
    h.fest.gala_done = true;
    const [gid, gcnt] = FEST.gala.gift;
    g.bag[gid] = (g.bag[gid] | 0) + gcnt;
    if (!h.keep.includes(FEST.gala.keep)) h.keep.push(FEST.gala.keep);
    audio.playSfx('jingle');
    await sayDialog(`小满把【${KEEPS[FEST.gala.keep].name}】和 ${ITEMS[gid] ? ITEMS[gid].name : gid}×${gcnt} 塞进你手里！`);
  },
};

export const expo = {
  hasTicket(g = getGame(), dest) {
    if (dest === 'hk_street') return !!g.flags.trip_saltbay;
    if (dest === 'sz_street') return !!g.flags.trip_rift;
    return true;
  },
  stampSummary(g = getGame()) {
    const hk = Number(!!g.flags.hk_arrive) + Number(!!g.flags.hk_shell) + Number(!!g.flags.hk_full) + Number(!!g.flags.hk_72);
    const sz = Number(!!g.flags.sz_arrive) + Number(!!g.flags.sz_spot) + Number(!!g.flags.sz_full) + Number(!!g.flags.sz_titan_left) + Number(!!g.flags.sz_titan_right);
    return { hk, sz };
  },
};

export const nightWatch = {
  isDuskOrNight() {
    const s = clock.slot();
    return s === 'dusk' || s === 'night';
  },
  recordCalm(g = getGame()) {
    const h = homeState(g);
    h.alarm = (h.alarm | 0) + 1;
    showToast('安抚了一次夜惊恐龙群');
    return h.alarm;
  },
  async openDndToggle(g = getGame()) {
    if (!g.flags.d_dnd) return false;
    g.flags.dnd_on = !g.flags.dnd_on;
    audio.playSfx('tick');
    await sayDialog(g.flags.dnd_on ? '挂上了安睡木牌：荒原里太弱的小龙不会来拦路打扰。' : '摘下了安睡木牌：照常遇见所有野生恐龙。');
    return g.flags.dnd_on;
  },
};

export const town = { bundles, fests, expo, nightWatch };
