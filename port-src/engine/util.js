export function clamp(v, min, max) {
  return v < min ? min : v > max ? max : v;
}

export function hashStr(str) {
  const s = String(str);
  let h = 2166136261 >>> 0;
  for (let i = 0; i < s.length; i++) {
    h ^= s.charCodeAt(i);
    h = Math.imul(h, 16777619) >>> 0;
  }
  return h >>> 0;
}

export function hashInt(n) {
  let h = Math.imul(n | 0, 2654435761) >>> 0;
  h ^= h >>> 15;
  h = Math.imul(h, 2246822519) >>> 0;
  h ^= h >>> 13;
  return h >>> 0;
}

export function createRng(seed) {
  let a = (seed >>> 0) || 1;
  return function next() {
    a |= 0;
    a = (a + 0x6d2b79f5) | 0;
    let t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

let defaultRng = createRng((Date.now() ^ 0x5eed) >>> 0);

export function setSeed(n) {
  defaultRng = createRng(n);
}

export function rnd() {
  return defaultRng();
}

export function ri(a, b, rng = defaultRng) {
  return a + Math.floor(rng() * (b - a + 1));
}

export function chance(p, rng = defaultRng) {
  return rng() < p;
}

export function pick(arr, rng = defaultRng) {
  return arr[Math.floor(rng() * arr.length)];
}

export function pickWeighted(list, rng = defaultRng) {
  let sum = 0;
  for (const e of list) sum += e[1];
  if (sum <= 0) return list[0][0];
  let r = rng() * sum;
  for (const e of list) {
    r -= e[1];
    if (r < 0) return e[0];
  }
  return list[list.length - 1][0];
}

export function deepClone(v) {
  if (v == null || typeof v !== 'object') return v;
  if (Array.isArray(v)) return v.map(deepClone);
  const out = {};
  for (const k of Object.keys(v)) out[k] = deepClone(v[k]);
  return out;
}

export function sleep(ms) {
  return new Promise((r) => setTimeout(r, ms));
}
