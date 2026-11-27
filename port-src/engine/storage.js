let host = null;
let serializer = null;
let loadedRaw = null;
let lastSig = '';
let lastMinorSig = '';
let dirtyAt = 0;
let minorAt = 0;
let timer = null;
let saving = false;
let wantAgain = false;

const MAJOR_MS = 2000;
const MINOR_MS = 30000;
const LS_KEY = 'df-save-v1';
const LS_NAME = 'df-name-v1';

function getHost() {
  return host || globalThis.LZ_HOST || null;
}

export const storage = {
  open(h) {
    if (h) host = h;
    return this;
  },

  async load() {
    const h = getHost();
    if (h && typeof h.open === 'function') {
      try {
        const res = await h.open();
        loadedRaw = res && res.data ? res.data : res || null;
        return loadedRaw;
      } catch (_) {
        loadedRaw = null;
      }
    }
    if (typeof localStorage !== 'undefined') {
      try {
        const raw = localStorage.getItem(LS_KEY);
        loadedRaw = raw ? JSON.parse(raw) : null;
        return loadedRaw;
      } catch (_) {}
    }
    return null;
  },

  bindSerializer(fn, isIdleFn) {
    serializer = fn;
    if (timer) clearInterval(timer);
    timer = setInterval(() => {
      if (!serializer) return;
      if (isIdleFn && !isIdleFn()) return;
      const snap = serializer();
      if (!snap) return;
      const majorSig = JSON.stringify(Object.assign({}, snap.data, { x: 0, y: 0, d: 0, s: 0, t: 0 }));
      const minorSig = JSON.stringify(snap.data);
      const now = Date.now();
      if (majorSig !== lastSig) {
        if (!dirtyAt) dirtyAt = now;
        if (now - dirtyAt >= MAJOR_MS) this.save(snap.data, true);
      } else if (minorSig !== lastMinorSig) {
        if (!minorAt) minorAt = now;
        if (now - minorAt >= MINOR_MS) this.save(snap.data, true);
      }
    }, 1000);
    if (typeof document !== 'undefined') {
      document.addEventListener('visibilitychange', () => {
        if (document.hidden && serializer) {
          const snap = serializer();
          if (snap) this.save(snap.data, true);
        }
      });
    }
  },

  async save(data, quiet = false) {
    if (!data) return false;
    if (saving) {
      wantAgain = true;
      return false;
    }
    saving = true;
    let ok = false;
    try {
      const h = getHost();
      if (h && typeof h.save === 'function') {
        const r = await h.save(data, { quiet });
        ok = !!(r && r.ok !== false);
      } else if (typeof localStorage !== 'undefined') {
        localStorage.setItem(LS_KEY, JSON.stringify(data));
        ok = true;
      }
      if (ok) {
        lastSig = JSON.stringify(Object.assign({}, data, { x: 0, y: 0, d: 0, s: 0, t: 0 }));
        lastMinorSig = JSON.stringify(data);
        dirtyAt = 0;
        minorAt = 0;
      }
    } catch (_) {
      ok = false;
    } finally {
      saving = false;
      if (wantAgain) {
        wantAgain = false;
        if (serializer) {
          const snap = serializer();
          if (snap) this.save(snap.data, true);
        }
      }
    }
    return ok;
  },

  async saveNow(data) {
    const payload = data || (serializer && serializer().data);
    return payload ? this.save(payload, false) : false;
  },

  getName() {
    const h = getHost();
    if (h && h.pvp && typeof h.pvp.getName === 'function') return h.pvp.getName() || '';
    if (typeof localStorage !== 'undefined') {
      try { return localStorage.getItem(LS_NAME) || ''; } catch (_) {}
    }
    return '';
  },

  async setName(name) {
    const clean = String(name || '').trim();
    const h = getHost();
    if (h && h.pvp && typeof h.pvp.register === 'function') {
      try { await h.pvp.register(clean); } catch (_) {}
    }
    if (typeof localStorage !== 'undefined') {
      try { localStorage.setItem(LS_NAME, clean); } catch (_) {}
    }
    return clean;
  },
};
