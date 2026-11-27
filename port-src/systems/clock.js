import { hashInt } from '../engine/util.js';
import * as core from '../engine/core.js';
const { getFrame, input, pointer, screen } = core;
import { drawText, drawTextCenter, drawTextRight } from '../engine/font.js';
import { PAL, clear } from '../engine/gfx.js';
import { drawPaperPanel, drawWoodPanel } from '../engine/ui.js';
import { audio } from '../engine/audio.js';
import { NUM } from '../data/config.js';
import { FESTS, FEST } from '../data/town_life.js';

export const SEASON_NAMES = ['春', '夏', '秋', '冬'];
export const WEEK_NAMES = ['日', '一', '二', '三', '四', '五', '六'];
export const SLOT_NAMES = {
  early: '清晨',
  am: '上午',
  lunch: '正午',
  pm: '午后',
  dusk: '黄昏',
  night: '夜里',
};
export const WX_NAMES = {
  sun: '晴',
  cloud: '阴',
  rain: '雨',
  hot: '燥热',
  wind: '大风',
  snow: '雪',
};

const MIX = [
  [['sun', 45], ['cloud', 25], ['rain', 30]],
  [['sun', 40], ['cloud', 15], ['rain', 25], ['hot', 20]],
  [['sun', 45], ['cloud', 25], ['rain', 15], ['wind', 15]],
  [['sun', 35], ['cloud', 35], ['rain', 10], ['snow', 20]],
];

const DC = NUM.dayClock || { startHour: 6, startMin: 30, endHour: 26, realSecPer10Min: 7 };
const START_MIN = DC.startHour * 60 + DC.startMin;
const END_MIN = DC.endHour * 60;
const REAL_MS_PER_10M = (DC.realSecPer10Min || 7) * 1000;

export const clock = {
  off: 0,
  dayOff: 0,
  min: START_MIN,
  accMs: 0,
  now() {
    return new Date(Date.now() + clock.off);
  },
  day() {
    const d = clock.now();
    return Math.floor((d.getTime() - d.getTimezoneOffset() * 60000) / 86400000) + (clock.dayOff | 0);
  },
  hour() {
    return Math.floor(clock.min / 60);
  },
  minute() {
    return clock.min % 60;
  },
  clockText() {
    const h = clock.hour() % 24;
    const m = clock.minute();
    return `${String(h).padStart(2, '0')}:${String(m).padStart(2, '0')}`;
  },
  isNightLit() {
    return clock.hour() >= 19;
  },
  weekday() {
    const dt = season.date(clock.day());
    return dt.wd;
  },
  weekend() {
    const k = clock.weekday();
    return k === 0 || k === 6;
  },
  friday() {
    return clock.weekday() === 5;
  },
  slot() {
    const h = clock.hour();
    if (h < 6) return 'night';
    if (h < 9) return 'early';
    if (h < 12) return 'am';
    if (h < 14) return 'lunch';
    if (h < 18) return 'pm';
    if (h < 21) return 'dusk';
    return 'night';
  },
  tick(dtMs = 16.667, paused = false) {
    if (paused) return null;
    clock.accMs += dtMs;
    if (clock.accMs >= REAL_MS_PER_10M) {
      clock.accMs -= REAL_MS_PER_10M;
      clock.min += 10;
      if (clock.min >= END_MIN) {
        clock.min = END_MIN;
        return 'passout';
      }
      return '10min';
    }
    return null;
  },
  nextDay(advanceDays = 1) {
    clock.dayOff = (clock.dayOff | 0) + advanceDays;
    clock.min = START_MIN;
    clock.accMs = Math.floor(REAL_MS_PER_10M * 0.5);
    season.flush();
    return clock.day();
  },
  resetMorning() {
    clock.min = START_MIN;
    clock.accMs = Math.floor(REAL_MS_PER_10M * 0.5);
  },
  setHour(h, min = 0) {
    clock.min = Math.max(360, Math.min(END_MIN, (h | 0) * 60 + (min | 0)));
    clock.accMs = 0;
  },
  hudInfo() {
    const d = clock.day();
    const dt = season.date(d);
    const s = season.ofMonth(dt.m);
    const wx = season.weather(d);
    return {
      day: d,
      seasonIdx: s,
      seasonName: SEASON_NAMES[s],
      m: dt.m,
      d: dt.d,
      wd: dt.wd,
      wdName: WEEK_NAMES[dt.wd],
      wx,
      wxName: WX_NAMES[wx],
      hour: clock.hour(),
      min: clock.minute(),
      clockText: clock.clockText(),
      slotName: SLOT_NAMES[clock.slot()] || '日间',
    };
  },
};

export const season = {
  NAMES: SEASON_NAMES,
  WX: WX_NAMES,
  WEEK: WEEK_NAMES,

  date(day) {
    const d = new Date(day * 86400000);
    return {
      y: d.getUTCFullYear(),
      m: d.getUTCMonth() + 1,
      d: d.getUTCDate(),
      wd: d.getUTCDay(),
    };
  },

  dayOf(y, m, d) {
    return Math.floor(Date.UTC(y, m - 1, d) / 86400000);
  },

  ofMonth(m) {
    return m >= 3 && m <= 5 ? 0 : m >= 6 && m <= 8 ? 1 : m >= 9 && m <= 11 ? 2 : 3;
  },

  of(day) {
    return season.ofMonth(season.date(day).m);
  },

  hash(n) {
    return hashInt(n);
  },

  weather(day) {
    let r = hashInt(day * 7 + 13) % 100;
    for (const [k, n] of MIX[season.of(day)]) {
      if (r < n) return k;
      r -= n;
    }
    return 'sun';
  },

  wet(day) {
    const w = season.weather(day);
    return w === 'rain' || w === 'snow';
  },

  _cache: { at: -999, day: 0, s: 0, wx: 'sun' },

  now() {
    const f = getFrame();
    if (f - season._cache.at > 60 || f < season._cache.at) {
      const day = clock.day();
      season._cache = { at: f, day, s: season.of(day), wx: season.weather(day) };
    }
    return season._cache;
  },

  flush() {
    season._cache.at = -999;
  },

  drawTint(ctx, mapBg, active) {
    if (!active && clock.hour() < 17) return;
    const h = clock.hour() + clock.minute() / 60;
    const out = mapBg === 'lawn' || mapBg === 'beach' || mapBg === 'gym2';
    let c = null;
    if (h >= 21) c = out ? 'rgba(12,18,52,0.46)' : 'rgba(12,18,52,0.18)';
    else if (h >= 19.5) c = out ? 'rgba(20,26,72,0.34)' : 'rgba(20,26,72,0.12)';
    else if (h >= 17.5) c = out ? 'rgba(245,126,42,0.18)' : 'rgba(245,126,42,0.06)';
    else if (h < 7.5 && out) c = 'rgba(255,224,160,0.08)';
    if (c) {
      ctx.fillStyle = c;
      ctx.fillRect(0, 0, core.W, core.H);
    }
  },

  drawWeatherOverlay(ctx, mapBg, active) {
    if (!active || mapBg !== 'lawn') return;
    const W = core.W;
    const H = core.H;
    const wx = season.now().wx;
    const f = getFrame();
    if (wx === 'rain') {
      ctx.fillStyle = 'rgba(40,60,110,0.16)';
      ctx.fillRect(0, 0, W, H);
      ctx.fillStyle = 'rgba(200,220,255,0.55)';
      for (let i = 0; i < 64; i++) {
        const x = ((hashInt(i) % (W + 20)) + f * 2) % (W + 20) - 10;
        const y = ((hashInt(i * 3 + 1) % (H + 20)) + f * 6) % (H + 20) - 10;
        ctx.fillRect(x, y, 1, 5);
        ctx.fillRect(x + 1, y - 3, 1, 3);
      }
    } else if (wx === 'snow') {
      ctx.fillStyle = 'rgba(220,230,250,0.10)';
      ctx.fillRect(0, 0, W, H);
      ctx.fillStyle = 'rgba(255,255,255,0.9)';
      for (let i = 0; i < 56; i++) {
        const x = ((hashInt(i * 5) % W) + Math.sin((f + i * 40) / 30) * 6 + W) % W;
        const y = ((hashInt(i * 7 + 2) % (H + 10)) + f * (0.4 + (i % 3) * 0.2)) % (H + 10) - 5;
        ctx.fillRect(x | 0, y | 0, i % 4 ? 1 : 2, i % 4 ? 1 : 2);
      }
    } else if (wx === 'wind') {
      for (let i = 0; i < 14; i++) {
        const x = ((hashInt(i * 11) % (W + 40)) + f * (2 + (i % 3))) % (W + 40) - 20;
        const y = (hashInt(i * 13 + 5) % H) + Math.sin((f + i * 30) / 12) * 5;
        ctx.fillStyle = i % 2 ? '#e0a040' : '#c8782a';
        ctx.fillRect(x | 0, y | 0, 3, 2);
      }
    } else if (wx === 'hot') {
      ctx.fillStyle = 'rgba(255,200,90,0.08)';
      ctx.fillRect(0, 0, W, H);
    } else if (wx === 'cloud') {
      ctx.fillStyle = 'rgba(90,100,120,0.10)';
      ctx.fillRect(0, 0, W, H);
    }
  },

  drawIcon(ctx, wx, x, y) {
    const sun = () => {
      ctx.fillStyle = '#ffd040';
      ctx.fillRect(x + 2, y + 2, 5, 5);
      ctx.fillRect(x + 4, y, 1, 9);
      ctx.fillRect(x, y + 4, 9, 1);
    };
    const cloud = (c) => {
      ctx.fillStyle = c;
      ctx.fillRect(x + 1, y + 4, 7, 3);
      ctx.fillRect(x + 2, y + 2, 4, 2);
    };
    if (wx === 'sun') sun();
    else if (wx === 'hot') {
      sun();
      ctx.fillStyle = '#ff7030';
      ctx.fillRect(x + 3, y + 3, 3, 3);
    } else if (wx === 'cloud') {
      cloud('#c8d0e0');
    } else if (wx === 'rain') {
      cloud('#a8b4cc');
      ctx.fillStyle = '#6ab0f0';
      ctx.fillRect(x + 2, y + 7, 1, 2);
      ctx.fillRect(x + 4, y + 8, 1, 1);
      ctx.fillRect(x + 6, y + 7, 1, 2);
    } else if (wx === 'snow') {
      cloud('#d8e0f0');
      ctx.fillStyle = '#ffffff';
      ctx.fillRect(x + 2, y + 8, 1, 1);
      ctx.fillRect(x + 4, y + 7, 1, 1);
      ctx.fillRect(x + 6, y + 8, 1, 1);
    } else {
      ctx.fillStyle = '#c8d0e0';
      ctx.fillRect(x, y + 2, 6, 1);
      ctx.fillRect(x + 2, y + 4, 7, 1);
      ctx.fillRect(x + 1, y + 6, 5, 1);
    }
  },

  wildExtra(encounterDef, speciesMap, active) {
    if (!encounterDef || !encounterDef.table) return [];
    const base = encounterDef.table;
    if (!encounterDef.season || !active) {
      return base.filter((r) => speciesMap[r[0]] && !speciesMap[r[0]].legend);
    }
    const n = season.now();
    const lo = base[0][2];
    const hi = base[0][3];
    const out = base.slice();
    if (encounterDef.season[n.s]) out.push([encounterDef.season[n.s][0], encounterDef.season[n.s][1], lo, hi]);
    if (n.wx === 'rain' && encounterDef.rain) out.push([encounterDef.rain[0], encounterDef.rain[1], lo, hi]);
    return out.filter((r) => speciesMap[r[0]] && !speciesMap[r[0]].legend);
  },

  fest(day, after = false) {
    const dt = season.date(day);
    for (const f of FESTS) {
      for (const y of [dt.y, dt.y - 1]) {
        const start = season.dayOf(y, f.at[0], f.at[1]);
        const k = day - start;
        if (k >= 0 && k < FEST.days) return { f, phase: k, start, key: f.id + y };
        if (after && k >= FEST.days && k < FEST.echo) return { f, phase: k, start, key: f.id + y, over: true };
      }
    }
    return null;
  },

  marks(day, townsfolk = {}, homeJoinDay = 0) {
    const dt = season.date(day);
    const out = [];
    for (const f of FESTS) {
      const s = season.dayOf(dt.y, f.at[0], f.at[1]);
      if (day >= s && day < s + FEST.days) {
        out.push({
          k: 'fest',
          text: `${f.name}${day === s ? '' : ` 第${day - s + 1}天`}`,
          f,
          first: day === s,
        });
      }
    }
    for (const id in townsfolk) {
      const person = townsfolk[id];
      const b = person && person.social && person.social.bday;
      if (b && b[0] === dt.m && b[1] === dt.d) {
        out.push({ k: 'bday', text: `${person.name}的生日`, id });
      }
    }
    if (homeJoinDay) {
      const j = season.date(homeJoinDay);
      if (j.m === dt.m && j.d === dt.d && dt.y > j.y) {
        out.push({ k: 'me', text: '来落日镇周年日' });
      }
    }
    return out;
  },

  coming(day, n, townsfolk = {}, homeJoinDay = 0) {
    const out = [];
    for (let k = 0; k < n; k++) {
      for (const mk of season.marks(day + k, townsfolk, homeJoinDay)) {
        out.push(Object.assign({ in: k, day: day + k }, mk));
      }
    }
    return out;
  },

  openCalendar(townsfolk = {}, homeJoinDay = 0) {
    const today = clock.day();
    const t = season.date(today);
    let y = t.y;
    let m = t.m;
    let sel = today;
    return screen(
      (ctx) => {
        const W = core.W;
        const H = core.H;
        ctx.fillStyle = 'rgba(24, 16, 10, 0.72)';
        ctx.fillRect(0, 0, W, H);
        const pw = Math.min(W - 8, 248);
        const ph = 168;
        const ox = Math.floor((W - pw) / 2);
        const oy = Math.floor((H - ph) / 2);
        const colW = Math.floor((pw - 12) / 7);
        drawWoodPanel(ctx, ox, oy, pw, ph);
        drawPaperPanel(ctx, ox + 4, oy + 18, pw - 8, ph - 22);
        drawText(ctx, `${y}年${m}月 · ${SEASON_NAMES[season.ofMonth(m)]}`, ox + 8, oy + 4, '#f7efe0');
        drawTextRight(ctx, '点日/B退', ox + pw - 8, oy + 4, '#eadcc3');
        for (let k = 0; k < 7; k++) {
          drawTextCenter(ctx, WEEK_NAMES[k], ox + 6 + k * colW + Math.floor(colW / 2), oy + 22, k === 0 || k === 6 ? '#b85028' : PAL.dim);
        }
        const first = season.dayOf(y, m, 1);
        const wd0 = season.date(first).wd;
        const n = season.date(season.dayOf(y, m + 1, 1) - 1).d;
        for (let d = 1; d <= n; d++) {
          const day = first + d - 1;
          const col = (wd0 + d - 1) % 7;
          const row = Math.floor((wd0 + d - 1) / 7);
          const x = ox + 6 + col * colW;
          const yy = oy + 35 + row * 16;
          const mk = season.marks(day, townsfolk, homeJoinDay);
          if (day === sel) {
            ctx.fillStyle = '#f8d288';
            ctx.fillRect(x, yy, colW - 1, 15);
          }
          if (day === today) {
            ctx.fillStyle = '#c84a2a';
            ctx.fillRect(x, yy, colW - 1, 1);
            ctx.fillRect(x, yy + 14, colW - 1, 1);
            ctx.fillRect(x, yy, 1, 15);
            ctx.fillRect(x + colW - 2, yy, 1, 15);
          }
          drawText(ctx, String(d), x + 2, yy + 1, day < today ? '#a89a88' : PAL.ink);
          if (mk.some((k) => k.k === 'fest')) {
            ctx.fillStyle = '#e0a020';
            ctx.fillRect(x + colW - 13, yy + 2, 4, 4);
          }
          if (mk.some((k) => k.k !== 'fest')) {
            ctx.fillStyle = '#d84858';
            ctx.fillRect(x + colW - 8, yy + 2, 4, 4);
          }
          if (day >= today && day <= today + 1 && !mk.length && colW >= 30) {
            season.drawIcon(ctx, season.weather(day), x + 21, yy + 3);
          }
        }
        const sd = season.date(sel);
        const mk = season.marks(sel, townsfolk, homeJoinDay);
        ctx.fillStyle = PAL.paperDim;
        ctx.fillRect(ox + 6, oy + 132, pw - 12, 30);
        const wxTag =
          sel === today
            ? ` · 今日${WX_NAMES[season.weather(sel)]}`
            : sel === today + 1
              ? ` · 明日${WX_NAMES[season.weather(sel)]}`
              : '';
        drawText(ctx, `${sd.m}月${sd.d}日 周${WEEK_NAMES[sd.wd]}${wxTag}`, ox + 10, oy + 134, '#7a522c');
        drawText(
          ctx,
          (mk.length ? mk.map((k) => k.text).join(' ') : '寻常好日子，照常干活过日子。').slice(0, Math.floor((pw - 20) / 12)),
          ox + 10,
          oy + 147,
          mk.length ? PAL.ink : PAL.dim
        );
      },
      (s, done) => {
        if (pointer.clicked) {
          const W = core.W;
          const H = core.H;
          const pw = Math.min(W - 8, 248);
          const ph = 168;
          const ox = Math.floor((W - pw) / 2);
          const oy = Math.floor((H - ph) / 2);
          const colW = Math.floor((pw - 12) / 7);
          if (!pointer.hit(ox, oy, pw, ph)) {
            pointer.consume();
            audio.playSfx('back');
            done();
            return;
          }
          const first = season.dayOf(y, m, 1);
          const wd0 = season.date(first).wd;
          const n = season.date(season.dayOf(y, m + 1, 1) - 1).d;
          for (let d = 1; d <= n; d++) {
            const col = (wd0 + d - 1) % 7;
            const row = Math.floor((wd0 + d - 1) / 7);
            const x = ox + 6 + col * colW;
            const yy = oy + 35 + row * 16;
            if (pointer.hit(x, yy, colW - 1, 15)) {
              pointer.consume();
              sel = first + d - 1;
              audio.playSfx('tick');
              return;
            }
          }
          pointer.consume();
        }
        let d = 0;
        if (input.repeat('right')) d = 1;
        else if (input.repeat('left')) d = -1;
        else if (input.repeat('down')) d = 7;
        else if (input.repeat('up')) d = -7;
        if (d) {
          sel += d;
          const sd = season.date(sel);
          y = sd.y;
          m = sd.m;
          audio.playSfx('tick');
        }
        if (input.pressed('b') || input.pressed('a') || pointer.rightClicked) {
          pointer.consume();
          audio.playSfx('back');
          done();
        }
      }
    );
  },
};
