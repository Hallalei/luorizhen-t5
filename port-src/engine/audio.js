import { sleep } from './util.js';
import { onFirstInput } from './core.js';

let ac = null;
let master = null;
let musicGain = null;
let sfxGain = null;
let muted = false;
let boundVisibility = false;

function ensure() {
  if (ac) return true;
  if (typeof window === 'undefined') return false;
  const AC = window.AudioContext || window.webkitAudioContext;
  if (!AC) return false;
  try {
    ac = new AC();
    master = ac.createGain();
    master.gain.value = muted ? 0 : 0.5;
    master.connect(ac.destination);
    musicGain = ac.createGain();
    musicGain.gain.value = 0.32;
    musicGain.connect(master);
    sfxGain = ac.createGain();
    sfxGain.gain.value = 0.55;
    sfxGain.connect(master);
  } catch (_) {
    ac = null;
    return false;
  }
  return true;
}

function tone(type, f0, f1, t0, dur, vol, dest) {
  const o = ac.createOscillator();
  const g = ac.createGain();
  o.type = type === 'pulse' ? 'square' : type;
  o.frequency.setValueAtTime(f0, t0);
  if (f1 && f1 !== f0) o.frequency.exponentialRampToValueAtTime(Math.max(20, f1), t0 + dur);
  g.gain.setValueAtTime(vol, t0);
  g.gain.exponentialRampToValueAtTime(0.0008, t0 + dur);
  o.connect(g);
  g.connect(dest || sfxGain);
  o.start(t0);
  o.stop(t0 + dur + 0.02);
}

let noiseBuf = null;
function noise(t0, dur, vol, hp, dest) {
  if (!noiseBuf) {
    noiseBuf = ac.createBuffer(1, ac.sampleRate * 0.5, ac.sampleRate);
    const d = noiseBuf.getChannelData(0);
    for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
  }
  const s = ac.createBufferSource();
  const g = ac.createGain();
  const f = ac.createBiquadFilter();
  s.buffer = noiseBuf;
  f.type = 'highpass';
  f.frequency.value = hp || 800;
  g.gain.setValueAtTime(vol, t0);
  g.gain.exponentialRampToValueAtTime(0.0008, t0 + dur);
  s.connect(f);
  f.connect(g);
  g.connect(dest || sfxGain);
  s.start(t0);
  s.stop(t0 + dur + 0.02);
}

const SFX = {
  blip: (t) => tone('square', 880, 0, t, 0.025, 0.05),
  tick: (t) => tone('square', 1200, 0, t, 0.04, 0.12),
  ok: (t) => { tone('square', 990, 0, t, 0.05, 0.14); tone('square', 1480, 0, t + 0.05, 0.07, 0.12); },
  back: (t) => tone('square', 660, 440, t, 0.08, 0.12),
  buzz: (t) => tone('sawtooth', 140, 120, t, 0.18, 0.15),
  hit: (t) => { noise(t, 0.12, 0.35, 600); tone('square', 220, 80, t, 0.1, 0.18); },
  hit2: (t) => { noise(t, 0.22, 0.45, 300); tone('square', 330, 60, t, 0.2, 0.22); tone('square', 660, 120, t + 0.04, 0.16, 0.12); },
  hit0: (t) => { noise(t, 0.08, 0.2, 1600); tone('square', 160, 120, t, 0.08, 0.1); },
  drain: (t) => tone('triangle', 520, 260, t, 0.25, 0.08),
  heal: (t) => { [523, 659, 784, 1046].forEach((f, i) => tone('square', f, 0, t + i * 0.06, 0.08, 0.1)); },
  up: (t) => { for (let i = 0; i < 6; i++) tone('square', 440 + i * 110, 0, t + i * 0.04, 0.05, 0.08); },
  down: (t) => { for (let i = 0; i < 6; i++) tone('square', 1000 - i * 110, 0, t + i * 0.04, 0.05, 0.08); },
  faint: (t) => tone('square', 600, 60, t, 0.5, 0.16),
  send: (t) => { noise(t, 0.15, 0.2, 2000); tone('square', 300, 900, t, 0.15, 0.1); },
  cry: (t) => { tone('sawtooth', 380, 520, t, 0.08, 0.1); tone('sawtooth', 520, 300, t + 0.08, 0.14, 0.1); },
  status: (t) => { tone('square', 700, 0, t, 0.06, 0.1); tone('square', 500, 0, t + 0.08, 0.06, 0.1); tone('square', 700, 0, t + 0.16, 0.06, 0.1); },
  throw: (t) => tone('triangle', 300, 1200, t, 0.35, 0.12),
  absorb: (t) => tone('square', 1200, 200, t, 0.3, 0.1),
  shake: (t) => { tone('square', 200, 0, t, 0.05, 0.14); tone('square', 160, 0, t + 0.07, 0.05, 0.14); },
  caught: (t) => { [784, 988, 1175, 1568].forEach((f, i) => tone('square', f, 0, t + i * 0.09, 0.12, 0.12)); },
  exp: (t) => tone('square', 400, 1600, t, 0.35, 0.05),
  levelup: (t) => { [523, 659, 784, 1046, 784, 1046].forEach((f, i) => tone('square', f, 0, t + i * 0.07, 0.09, 0.12)); },
  bump: (t) => tone('square', 90, 70, t, 0.08, 0.2),
  door: (t) => { noise(t, 0.1, 0.15, 3000); tone('square', 400, 300, t, 0.1, 0.08); },
  encounter: (t) => { for (let i = 0; i < 8; i++) tone('square', 880 - (i % 2) * 220, 0, t + i * 0.05, 0.05, 0.1); },
  item: (t) => { [659, 784, 988, 1318].forEach((f, i) => tone('square', f, 0, t + i * 0.08, 0.1, 0.12)); },
  save: (t) => { [523, 784, 1046].forEach((f, i) => tone('square', f, 0, t + i * 0.1, 0.1, 0.1)); },
  clang: (t) => { noise(t, 0.3, 0.28, 2400); tone('square', 196, 98, t, 0.16, 0.2); [1568, 2093, 2637, 3136].forEach((f, i) => tone('triangle', f, 0, t + 0.04 + i * 0.05, 0.22, 0.07)); },
  shine: (t) => { tone('triangle', 1800, 3600, t, 0.14, 0.05); tone('triangle', 2400, 4200, t + 0.06, 0.1, 0.035); },
  slot: (t) => { tone('square', 1318, 0, t, 0.05, 0.09); tone('square', 1760, 0, t + 0.05, 0.1, 0.09); },
  rustle: (t) => { noise(t, 0.09, 0.16, 3200); noise(t + 0.1, 0.08, 0.12, 3600); },
  swish: (t) => { noise(t, 0.26, 0.3, 1400); noise(t + 0.05, 0.22, 0.2, 4200); tone('triangle', 420, 1700, t, 0.22, 0.08); },
  flick: (t) => { noise(t, 0.1, 0.12, 2800); tone('triangle', 380, 900, t, 0.12, 0.06); },
  stamp: (t) => { tone('square', 150, 55, t, 0.16, 0.24); noise(t, 0.07, 0.3, 300); [1318, 1760].forEach((f, i) => tone('triangle', f, 0, t + 0.12 + i * 0.07, 0.14, 0.07)); },
};

const NOTE = { C: 0, 'C#': 1, D: 2, 'D#': 3, E: 4, F: 5, 'F#': 6, G: 7, 'G#': 8, A: 9, 'A#': 10, B: 11 };
function freq(n) {
  const m = n.match(/^([A-G]#?)(\d)$/);
  return m ? 440 * Math.pow(2, (NOTE[m[1]] + (+m[2] + 1) * 12 - 69) / 12) : 0;
}
const parse = (s) => s.trim().split(/\s+/);

const SONGS = {
  title: {
    bpm: 112, loop: true,
    lead: parse('C5 - E5 - G5 - C6 - B5 - G5 - E5 - G5 - A5 - - - G5 - E5 - F5 - - - E5 - D5 - C5 - D5 - E5 - G5 - E5 - D5 - - - - - . . C5 - E5 - G5 - C6 - D6 - C6 - B5 - A5 - G5 - E5 - G5 - A5 - G5 - - - F5 - E5 - D5 - E5 - C5 - - - - - - - . .'),
    bass: parse('C3 . C3 . G2 . G2 . A2 . A2 . E2 . E2 . F2 . F2 . C3 . C3 . G2 . G2 . G2 . G2 . C3 . C3 . E3 . E3 . F3 . F3 . A2 . A2 . F2 . F2 . G2 . G2 . C3 . G2 . C3 . . .'),
  },
  town: {
    bpm: 120, loop: true,
    lead: parse('E5 . G5 . C6 - B5 . A5 . G5 . E5 - . . F5 . A5 . G5 - E5 . D5 . C5 . D5 - . . E5 . G5 . C6 - D6 . E6 . D6 . C6 - . . A5 . G5 . E5 - D5 . C5 - - - . . . . E5 . G5 . A5 - G5 . F5 . E5 . D5 - . . F5 . E5 . D5 - C5 . D5 . E5 . G5 - . . A5 . B5 . C6 - B5 . A5 . G5 . E5 - . . F5 . E5 . D5 - E5 . C5 - - - . . . .'),
    bass: parse('C3 . G3 . C3 . G3 . A2 . E3 . A2 . E3 . F2 . C3 . F2 . C3 . G2 . D3 . G2 . D3 . C3 . G3 . C3 . G3 . A2 . E3 . A2 . E3 . F2 . C3 . G2 . D3 . C3 . G2 . C3 . . . A2 . E3 . A2 . E3 . F2 . C3 . F2 . C3 . D3 . A2 . D3 . A2 . G2 . D3 . G2 . D3 . A2 . E3 . A2 . E3 . F2 . C3 . F2 . C3 . G2 . D3 . G2 . B2 . C3 . G2 . C3 . . .'),
  },
  battle: {
    bpm: 152, loop: true, drums: true,
    lead: parse('A5 . A5 . C6 . A5 . E6 - D6 . C6 . B5 . A5 . . . G5 . A5 . B5 . C6 - B5 . A5 . G5 . E5 - - - . . A5 . A5 . C6 . A5 . E6 - F6 . E6 . D6 . C6 . . . B5 . C6 . D6 . E6 - D6 . C6 . B5 . A5 - - - . . F5 . A5 . C6 . F6 - E6 . C6 . A5 . G5 - . . G5 . B5 . D6 . G6 - F6 . D6 . B5 . A5 - - - - - . . . .'),
    bass: parse('A2 A2 A3 A2 A2 A2 A3 A2 A2 A2 A3 A2 A2 A2 A3 A2 G2 G2 G3 G2 G2 G2 G3 G2 E2 E2 E3 E2 E2 E2 E3 E2 A2 A2 A3 A2 A2 A2 A3 A2 F2 F2 F3 F2 F2 F2 F3 F2 G2 G2 G3 G2 G2 G2 G3 G2 A2 A2 A3 A2 E2 E2 E3 E2 F2 F2 F3 F2 F2 F2 F3 F2 G2 G2 G3 G2 G2 G2 G3 G2 A2 A2 A3 A2 A2 A2 A3 A2 E2 E2 E3 E2 E2 E2 E3 E2'),
  },
  gym: {
    bpm: 160, loop: true, drums: true,
    lead: parse('E5 . G5 . B5 . E6 - D6 . B5 . G5 . A5 - - - . . E5 . G5 . B5 . D6 - C6 . B5 . A5 . B5 - - - . . C6 . B5 . A5 . G5 - A5 . B5 . C6 . D6 - - - . . E6 - D6 - B5 - G5 - A5 . G5 . F#5 . E5 - - - - - . .'),
    bass: parse('E2 E2 E3 E2 E2 E2 E3 E2 C3 C3 C2 C3 C3 C3 C2 C3 E2 E2 E3 E2 E2 E2 E3 E2 B2 B2 B1 B2 B2 B2 B1 B2 A2 A2 A3 A2 A2 A2 A3 A2 B2 B2 B1 B2 B2 B2 B1 B2 C3 C3 C2 C3 D3 D3 D2 D3 E2 E2 E3 E2 E2 E2 E3 E2'),
  },
  victory: {
    bpm: 140, loop: false,
    lead: parse('G5 . G5 . G5 . C6 - - - B5 . C6 . D6 . E6 - - - - - - - . .'),
    bass: parse('C3 . . . G2 . . . C3 . . . G2 . . . C3 . . . . . . . . .'),
  },
  heal: {
    bpm: 150, loop: false,
    lead: parse('C6 . E6 . G6 . E6 . C6 - - - G5 . C6 - - - - - . .'),
    bass: parse('C4 . . . G3 . . . C4 . . . G3 . C3 . . . . .'),
  },
  badge: {
    bpm: 144, loop: false,
    lead: parse('C5 . E5 . G5 . C6 - - - G5 . C6 . E6 - - - G5 . C6 . E6 . G6 - - - - - E6 . G6 . C7 - - - - - - - - - - . .'),
    bass: parse('C3 . . . G3 . C4 - - - C3 . G3 . C4 - - - F3 . A3 . C4 . B3 - - - - - G3 . B3 . C4 - - - - - - - - - - . .'),
  },
  outfit: {
    bpm: 168, loop: false,
    lead: parse('D5 . G5 . B5 . D6 . B5 . D6 . G6 - - - . . E6 . F#6 . G6 - - - - - . .'),
    bass: parse('G3 . . . D3 . . . G3 . . . D3 . . . C4 . D4 . G3 - - - - - . .'),
  },
  evolve: {
    bpm: 130, loop: false,
    lead: parse('C5 E5 G5 C6 E6 G6 C7 - - - . . G6 - E6 - C6 - - - - - - - . .'),
    bass: parse('C3 . . . G3 . . . C4 . . . G3 . . . C3 . . . . . . . . .'),
  },
};

let cur = null;
let curName = null;
let timer = null;
let wanted = null;

function stopSong() {
  if (timer) clearInterval(timer);
  timer = null;
  cur = null;
  curName = null;
}

function startSong(name) {
  stopSong();
  const s = SONGS[name];
  if (!s || !ac) return;
  curName = name;
  cur = { s, step: 0, next: ac.currentTime + 0.08, len: Math.max(s.lead.length, s.bass.length) };
  const spb = 60 / s.bpm / 4;
  timer = setInterval(() => {
    if (!cur || muted) return;
    while (cur.next < ac.currentTime + 0.15) {
      const i = cur.step;
      if (i >= cur.len) {
        if (!s.loop) {
          stopSong();
          return;
        }
        cur.step = 0;
        continue;
      }
      const play = (arr, type, vol) => {
        const n = arr[i % arr.length];
        if (!n || n === '-' || n === '.') return;
        let len = 1;
        while (arr[(i + len) % arr.length] === '-' && len < 16) len++;
        tone(type, freq(n), 0, cur.next, spb * len * 0.95, vol, musicGain);
      };
      play(s.lead, 'square', 0.09);
      play(s.bass, 'triangle', 0.22);
      if (s.drums) {
        if (i % 4 === 0) tone('sine', 120, 50, cur.next, 0.09, 0.35, musicGain);
        if (i % 8 === 4) noise(cur.next, 0.07, 0.18, 1500, musicGain);
        else if (i % 2 === 0) noise(cur.next, 0.02, 0.06, 6000, musicGain);
      }
      cur.step++;
      cur.next += spb;
    }
  }, 40);
}

function unlock() {
  if (ensure()) {
    if (ac.state !== 'running' && (typeof document === 'undefined' || !document.hidden)) ac.resume();
    if (wanted && curName !== wanted) startSong(wanted);
  }
}

export const audio = {
  init() {
    onFirstInput(unlock);
    if (!boundVisibility && typeof document !== 'undefined') {
      boundVisibility = true;
      document.addEventListener('visibilitychange', () => {
        if (!ac) return;
        if (document.hidden) ac.suspend();
        else ac.resume();
      });
    }
  },
  unlock,
  playSfx(name) {
    if (!ac || muted || !SFX[name]) return;
    SFX[name](ac.currentTime + 0.005);
  },
  playBgm(name) {
    wanted = name;
    if (!ac || curName === name) return;
    startSong(name);
  },
  stopBgm() {
    wanted = null;
    stopSong();
  },
  jingle(name) {
    const back = wanted;
    if (!ac || muted || !SONGS[name]) return sleep(10);
    startSong(name);
    const s = SONGS[name];
    const ms = (Math.max(s.lead.length, s.bass.length) * 60 / s.bpm / 4) * 1000 + 100;
    return sleep(ms).then(() => {
      if ((curName === name || !curName) && back) {
        wanted = back;
        startSong(back);
      }
    });
  },
  toggleMute() {
    muted = !muted;
    if (master) master.gain.value = muted ? 0 : 0.5;
    return muted;
  },
  isMuted() {
    return muted;
  },
};
