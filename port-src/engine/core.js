export let W = 426;
export let H = 240;
export let K = 3;
export const TS = 16;
export const safeArea = { top: 0, bottom: 0, left: 0, right: 0 };

let safeProbe = null;

let canvas = null;
let ctx = null;
let frame = 0;
let firstInputHook = null;

export function getFrame() {
  return frame;
}

export function getCtx() {
  return ctx;
}

export function getCanvas() {
  return canvas;
}

export function onFirstInput(fn) {
  firstInputHook = fn;
}

const KEYS = {
  Shift: 'run',
  ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right',
  w: 'up', s: 'down', a: 'left', d: 'right', W: 'up', S: 'down', A: 'left', D: 'right',
  z: 'a', Z: 'a', ' ': 'a', Enter: 'a', j: 'a', J: 'a',
  x: 'b', X: 'b', Escape: 'b', Backspace: 'b', k: 'b', K: 'b',
  c: 'start', C: 'start', Tab: 'start', m: 'start', M: 'start',
  1: 'slot1', 2: 'slot2', 3: 'slot3', 4: 'slot4',
  5: 'slot5', 6: 'slot6', 7: 'slot7', 8: 'slot8',
};
const CODES = { Numpad8: 'up', Numpad2: 'down', Numpad4: 'left', Numpad6: 'right' };

const held = {};
const pressed = {};
const holdT = {};

export const pointer = {
  x: 0,
  y: 0,
  down: false,
  clicked: false,
  rightClicked: false,
  wheel: 0,
  inside: false,
  moved: false,
  toWorld(camX = 0, camY = 0) {
    const wx = pointer.x + camX;
    const wy = pointer.y + camY;
    return { wx, wy, tx: Math.floor(wx / TS), ty: Math.floor(wy / TS) };
  },
  hit(rx, ry, rw, rh) {
    return pointer.x >= rx && pointer.x < rx + rw && pointer.y >= ry && pointer.y < ry + rh;
  },
  consume() {
    pointer.clicked = false;
    pointer.rightClicked = false;
    pointer.wheel = 0;
  },
};

export function press(btn) {
  if (!held[btn]) {
    pressed[btn] = true;
    holdT[btn] = 0;
  }
  held[btn] = true;
  if (firstInputHook) firstInputHook();
}

export function release(btn) {
  held[btn] = false;
}

export const input = {
  held: (b) => !!held[b],
  pressed: (b) => !!pressed[b],
  repeat: (b) => !!pressed[b] || (held[b] && holdT[b] > 18 && holdT[b] % 5 === 0),
  any: () => !!(pressed.a || pressed.b || pointer.clicked),
  dir: () => (held.up ? 'up' : held.down ? 'down' : held.left ? 'left' : held.right ? 'right' : null),
  slotPressed: () => {
    for (let i = 1; i <= 8; i++) if (pressed['slot' + i]) return i - 1;
    return -1;
  },
  clear: () => {
    for (const k in pressed) pressed[k] = false;
    pointer.clicked = false;
    pointer.rightClicked = false;
    pointer.wheel = 0;
    pointer.moved = false;
  },
};

const stack = [];
export const scenes = {
  get stack() { return stack; },
  push(s) {
    stack.push(s);
    if (s.enter) s.enter();
    return s;
  },
  pop(s) {
    const i = s ? stack.lastIndexOf(s) : stack.length - 1;
    if (i >= 0) {
      const [x] = stack.splice(i, 1);
      if (x.leave) x.leave();
    }
  },
  top() {
    return stack[stack.length - 1];
  },
  replaceAll(s) {
    while (stack.length) scenes.pop();
    scenes.push(s);
  },
};

const fx = { alpha: 0, target: 0, speed: 0, color: '#000', resolve: null, flash: 0 };

export function getFadeAlpha() {
  return fx.alpha;
}

export function resetFade() {
  fx.alpha = 0;
  fx.target = 0;
  fx.speed = 0;
  if (fx.resolve) {
    const r = fx.resolve;
    fx.resolve = null;
    r();
  }
}

export function fadeTo(a, ms = 300, color = '#000') {
  return new Promise((res) => {
    if (fx.resolve) {
      const prev = fx.resolve;
      fx.resolve = null;
      prev();
    }
    fx.target = a;
    fx.color = color;
    fx.speed = Math.abs(a - fx.alpha) / Math.max(1, ms / 16.67);
    if (fx.speed === 0) {
      fx.alpha = a;
      res();
      return;
    }
    fx.resolve = res;
  });
}

export function fadeOut(ms, color) {
  return fadeTo(1, ms, color);
}

export function fadeIn(ms) {
  return fadeTo(0, ms);
}

export function flash(n = 6) {
  fx.flash = n;
}

const waiters = [];
export function wait(frames) {
  if (frames <= 0) return Promise.resolve();
  return new Promise((r) => waiters.push({ n: frames, r }));
}

export function nextFrame() {
  return wait(1);
}

function measureSafeArea(iw, ih) {
  if (typeof window === 'undefined' || typeof document === 'undefined' || !document.body) return;
  if (!safeProbe) {
    safeProbe = document.createElement('div');
    safeProbe.style.cssText = 'position:fixed;top:0;left:0;width:0;height:0;visibility:hidden;pointer-events:none;padding:env(safe-area-inset-top,0px) env(safe-area-inset-right,0px) env(safe-area-inset-bottom,0px) env(safe-area-inset-left,0px);';
    document.body.appendChild(safeProbe);
  }
  const cs = window.getComputedStyle(safeProbe);
  const pt = parseFloat(cs.paddingTop) || 0;
  const pb = parseFloat(cs.paddingBottom) || 0;
  const pl = parseFloat(cs.paddingLeft) || 0;
  const pr = parseFloat(cs.paddingRight) || 0;
  const sx = W / Math.max(1, iw);
  const sy = H / Math.max(1, ih);
  safeArea.top = Math.max(0, Math.round(pt * sy));
  safeArea.bottom = Math.max(0, Math.round(pb * sy));
  safeArea.left = Math.max(0, Math.round(pl * sx));
  safeArea.right = Math.max(0, Math.round(pr * sx));
}

export function resize() {
  if (typeof window === 'undefined' || typeof document === 'undefined' || !canvas) return;
  const vv = window.visualViewport;
  const iw = Math.max(200, Math.round((vv && vv.width) || window.innerWidth || 1280));
  const ih = Math.max(160, Math.round((vv && vv.height) || window.innerHeight || 720));
  const b = document.body;
  const forceTouch = typeof location !== 'undefined' && location.search.indexOf('touch=1') >= 0;
  const touch = forceTouch || 'ontouchstart' in window || (navigator && navigator.maxTouchPoints > 0);
  b.classList.toggle('touch', touch);
  b.classList.toggle('desk', !touch);

  if (iw < 520) {
    K = 1;
    W = Math.max(200, Math.min(228, Math.round(iw / 1.875)));
    H = Math.max(160, Math.round((W * ih) / iw));
    canvas.width = W;
    canvas.height = H;
    canvas.style.width = iw + 'px';
    canvas.style.height = ih + 'px';
  } else {
    let k = Math.max(1, Math.min(4, Math.floor(Math.min(iw / 320, ih / 200))));
    if (iw >= 960 && ih >= 540) k = Math.max(2, Math.min(4, Math.round(Math.min(iw / 426, ih / 240))));
    while (k > 1 && (Math.round(iw / k) < 240 || Math.round(ih / k) < 160)) k--;
    K = k;
    W = Math.max(240, Math.round(iw / k));
    H = Math.max(160, Math.round(ih / k));
    canvas.width = W;
    canvas.height = H;
    canvas.style.width = iw + 'px';
    canvas.style.height = ih + 'px';
  }
  measureSafeArea(iw, ih);
  if (ctx) ctx.imageSmoothingEnabled = false;
}

function mapClient(clientX, clientY) {
  if (!canvas) return { x: 0, y: 0 };
  const r = canvas.getBoundingClientRect();
  if (!r.width || !r.height) return { x: 0, y: 0 };
  return {
    x: Math.max(0, Math.min(W - 1, Math.floor(((clientX - r.left) / r.width) * W))),
    y: Math.max(0, Math.min(H - 1, Math.floor(((clientY - r.top) / r.height) * H))),
  };
}

export function initCore(el) {
  canvas = el;
  if (!canvas) return null;
  ctx = canvas.getContext('2d');
  resize();
  if (typeof window !== 'undefined') {
    let lastTouchAt = 0;
    window.addEventListener('resize', resize);
    if (window.visualViewport) window.visualViewport.addEventListener('resize', resize);
    window.addEventListener('keydown', (e) => {
      if (e.metaKey || e.ctrlKey || e.altKey) return;
      const ae = typeof document !== 'undefined' ? document.activeElement : null;
      if (ae && (ae.tagName === 'INPUT' || ae.tagName === 'TEXTAREA' || ae.isContentEditable)) return;
      const b = KEYS[e.key] || CODES[e.code];
      if (!b) return;
      e.preventDefault();
      if (!e.repeat) press(b);
    });
    window.addEventListener('keyup', (e) => {
      const b = KEYS[e.key] || CODES[e.code];
      if (b) release(b);
    });
    window.addEventListener('blur', () => {
      for (const k in held) held[k] = false;
      pointer.down = false;
    });

    canvas.addEventListener('mousemove', (e) => {
      const pt = mapClient(e.clientX, e.clientY);
      pointer.x = pt.x;
      pointer.y = pt.y;
      pointer.inside = true;
      pointer.moved = true;
    });
    canvas.addEventListener('mouseleave', () => {
      pointer.inside = false;
      pointer.down = false;
    });
    canvas.addEventListener('mousedown', (e) => {
      if (Date.now() - lastTouchAt < 450) return;
      const pt = mapClient(e.clientX, e.clientY);
      pointer.x = pt.x;
      pointer.y = pt.y;
      pointer.inside = true;
      if (firstInputHook) firstInputHook();
      if (e.button === 2) {
        pointer.rightClicked = true;
      } else {
        pointer.down = true;
        pointer.clicked = true;
      }
    });
    window.addEventListener('mouseup', () => {
      pointer.down = false;
    });
    canvas.addEventListener('contextmenu', (e) => {
      e.preventDefault();
    });
    canvas.addEventListener('wheel', (e) => {
      if (!e.deltaY) return;
      e.preventDefault();
      pointer.wheel += Math.sign(e.deltaY);
    }, { passive: false });
    canvas.addEventListener('touchstart', (e) => {
      lastTouchAt = Date.now();
      const t = e.touches && e.touches[0];
      if (!t) return;
      const pt = mapClient(t.clientX, t.clientY);
      pointer.x = pt.x;
      pointer.y = pt.y;
      pointer.inside = true;
      pointer.down = true;
      pointer.clicked = true;
      if (firstInputHook) firstInputHook();
    }, { passive: true });
    canvas.addEventListener('touchmove', (e) => {
      const t = e.touches && e.touches[0];
      if (!t) return;
      const pt = mapClient(t.clientX, t.clientY);
      pointer.x = pt.x;
      pointer.y = pt.y;
      pointer.moved = true;
    }, { passive: true });
    canvas.addEventListener('touchend', () => {
      pointer.down = false;
    }, { passive: true });
  }
  return ctx;
}

export function report(what, err) {
  if (typeof console !== 'undefined') console.error(what, err);
  try {
    if (globalThis.LZ_HOST && globalThis.LZ_HOST.report) globalThis.LZ_HOST.report(what, err);
  } catch (_) {}
}

let crashed = false;
let dead = false;

export function crash(err) {
  if (crashed) {
    dead = true;
    return;
  }
  crashed = true;
  report('游戏运行出错', err);
  acc = 0;
  fx.alpha = fx.target = 0;
  fx.flash = 0;
  stack.length = 0;
  stack.push({
    draw(c) {
      c.fillStyle = '#241811';
      c.fillRect(0, 0, W, H);
      c.fillStyle = '#f7efe0';
      c.textBaseline = 'top';
      c.font = '12px "PingFang SC", "Microsoft YaHei", sans-serif';
      ['落日镇信号出了点岔子', '', '请按确认键重新进镇', '你的进度会自动保留'].forEach((s, i) => {
        c.fillText(s, 20, 32 + i * 18);
      });
    },
    update() {
      if (pressed.a && typeof location !== 'undefined') location.reload();
    },
  });
}

export function _update() {
  frame++;
  for (const k in held) if (held[k]) holdT[k] = (holdT[k] || 0) + 1;
  const top = stack[stack.length - 1];
  if (top && top.update) top.update();
  for (let i = waiters.length - 1; i >= 0; i--) {
    if (--waiters[i].n <= 0) {
      const w = waiters.splice(i, 1)[0];
      w.r();
    }
  }
  if (fx.alpha !== fx.target) {
    fx.alpha += Math.sign(fx.target - fx.alpha) * fx.speed;
    if (Math.abs(fx.alpha - fx.target) <= fx.speed) {
      fx.alpha = fx.target;
      const r = fx.resolve;
      fx.resolve = null;
      if (r) r();
    }
  }
  if (fx.flash > 0) fx.flash--;
  input.clear();
}

export function _draw() {
  if (!ctx) return;
  ctx.fillStyle = '#000';
  ctx.fillRect(0, 0, W, H);
  for (const s of stack) if (s.draw && !s.aboveFade) s.draw(ctx);
  if (fx.alpha > 0) {
    ctx.globalAlpha = Math.min(1, fx.alpha);
    ctx.fillStyle = fx.color;
    ctx.fillRect(0, 0, W, H);
    ctx.globalAlpha = 1;
  }
  for (const s of stack) if (s.draw && s.aboveFade) s.draw(ctx);
  if (fx.flash > 0 && fx.flash % 2) {
    ctx.fillStyle = 'rgba(255,255,255,0.8)';
    ctx.fillRect(0, 0, W, H);
  }
}

let acc = 0;
let last = 0;
function tick(t) {
  if (dead) return;
  requestAnimationFrame(tick);
  if (!last) last = t;
  acc += Math.min(100, t - last);
  last = t;
  try {
    let steps = 0;
    while (acc >= 16.667 && steps < 4) {
      _update();
      acc -= 16.667;
      steps++;
    }
    _draw();
  } catch (e) {
    crash(e);
  }
}

export function startLoop() {
  if (typeof requestAnimationFrame === 'function') requestAnimationFrame(tick);
}

export function screen(drawFn, updateFn) {
  return new Promise((resolve) => {
    const s = {
      aboveFade: true,
      draw: drawFn,
      update() {
        updateFn(s, (val) => {
          scenes.pop(s);
          resolve(val);
        });
      },
    };
    scenes.push(s);
  });
}
