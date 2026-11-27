import * as core from '../engine/core.js';
const { fadeOut, fadeIn, getFadeAlpha, resetFade, input, pointer, scenes, getCanvas, getFrame } = core;
import { COL, drawWoodPanel, drawPaperPanel, cursor, sayDialog, askConfirm } from '../engine/ui.js';
import { clear } from '../engine/gfx.js';
import { drawText, drawTextCenter, drawTextRight } from '../engine/font.js';
import { audio } from '../engine/audio.js';
import { getImage, getCell } from '../engine/sprites.js';
import { storage } from '../engine/storage.js';
import { setGame, createNewGame, unpackSave } from '../systems/session.js';
import { UI_TEXT } from '../data/config.js';

let startWorldFn = null;
export function bindWorldStart(fn) {
  startWorldFn = fn;
}

const VALID_NAME = /^[\u4e00-\u9fa5A-Za-z0-9·_-]{1,8}$/;

export function askPlayerName(opts = {}) {
  const title = opts.title || '站牌登记名字';
  const hint = opts.hint || '请输入 1~8 个中英文或数字';
  const initial = String(opts.initial || storage.getName() || '旅人').slice(0, 8);
  const cancellable = opts.cancellable !== false;

  if (typeof document === 'undefined' || !getCanvas()) {
    return Promise.resolve(initial || '旅人');
  }

  return new Promise((resolve) => {
    const canvas = getCanvas();
    const host = canvas.parentElement || document.body;
    const el = document.createElement('input');
    el.type = 'text';
    el.className = 'df-input';
    el.maxLength = 8;
    el.value = initial;
    el.setAttribute('autocomplete', 'off');
    el.setAttribute('spellcheck', 'false');

    const boxH = 102;
    const coords = () => {
      const W = core.W;
      const H = core.H;
      const boxW = Math.min(W - 12, 204);
      const inpW = Math.min(boxW - 36, 152);
      const inpH = 18;
      const boxX = Math.floor((W - boxW) / 2);
      const boxY = Math.floor((H - boxH) / 2);
      const inpX = boxX + Math.floor((boxW - inpW) / 2);
      const inpY = boxY + 42;
      const bw = Math.min(72, Math.floor((boxW - 32) / 2));
      const okBtn = [boxX + 12, boxY + 72, bw, 20];
      const cancelBtn = [boxX + boxW - 12 - bw, boxY + 72, bw, 20];
      return { boxW, boxX, boxY, inpW, inpH, inpX, inpY, okBtn, cancelBtn };
    };

    let errText = '';
    let done = false;

    const place = () => {
      if (!canvas || done) return;
      const { inpW, inpH, inpX, inpY } = coords();
      const cr = canvas.getBoundingClientRect();
      const hr = host.getBoundingClientRect();
      const sx = cr.width / core.W;
      const sy = cr.height / core.H;
      el.style.left = Math.round(cr.left - hr.left + inpX * sx) + 'px';
      el.style.top = Math.round(cr.top - hr.top + inpY * sy) + 'px';
      el.style.width = Math.max(60, Math.round(inpW * sx)) + 'px';
      el.style.height = Math.max(20, Math.round(inpH * sy)) + 'px';
      el.style.fontSize = Math.max(12, Math.round(11 * sy)) + 'px';
      el.style.lineHeight = Math.max(20, Math.round(inpH * sy)) + 'px';
    };

    const cleanup = () => {
      if (done) return;
      done = true;
      window.removeEventListener('resize', place);
      if (window.visualViewport) window.visualViewport.removeEventListener('resize', place);
      el.removeEventListener('keydown', onKey);
      if (el.parentNode) el.parentNode.removeChild(el);
    };

    const submit = () => {
      const val = el.value.trim();
      if (!VALID_NAME.test(val)) {
        errText = '名字需为 1~8 个有效字符';
        audio.playSfx('deny');
        return;
      }
      audio.playSfx('ok');
      storage.setName(val);
      cleanup();
      scenes.pop();
      resolve(val);
    };

    const cancel = () => {
      if (!cancellable) return;
      audio.playSfx('cancel');
      cleanup();
      scenes.pop();
      resolve(null);
    };

    const onKey = (e) => {
      if (e.key === 'Enter') {
        e.preventDefault();
        submit();
      } else if (e.key === 'Escape' && cancellable) {
        e.preventDefault();
        cancel();
      }
    };

    el.addEventListener('keydown', onKey);
    host.appendChild(el);
    place();
    window.addEventListener('resize', place);
    if (window.visualViewport) window.visualViewport.addEventListener('resize', place);
    setTimeout(() => {
      if (!done) {
        el.focus();
        try { el.select(); } catch (_) {}
      }
    }, 30);

    scenes.push({
      aboveFade: true,
      draw(ctx) {
        const W = core.W;
        const H = core.H;
        const { boxW, boxX, boxY, inpW, inpH, inpX, inpY, okBtn, cancelBtn } = coords();
        ctx.fillStyle = 'rgba(20, 12, 8, 0.65)';
        ctx.fillRect(0, 0, W, H);
        drawWoodPanel(ctx, boxX, boxY, boxW, boxH);
        drawPaperPanel(ctx, boxX + 4, boxY + 18, boxW - 8, boxH - 22);
        drawTextCenter(ctx, title, W / 2, boxY + 4, '#fff8ea');
        drawTextCenter(ctx, errText || hint, W / 2, boxY + 24, errText ? COL.red : COL.ink2);
        ctx.fillStyle = '#c4ae8c';
        ctx.fillRect(inpX - 1, inpY - 1, inpW + 2, inpH + 2);
        ctx.fillStyle = '#fbf3e4';
        ctx.fillRect(inpX, inpY, inpW, inpH);

        drawWoodPanel(ctx, okBtn[0], okBtn[1], okBtn[2], okBtn[3]);
        drawTextCenter(ctx, '出发进镇', okBtn[0] + okBtn[2] / 2, okBtn[1] + 3, '#fff8ea');
        if (cancellable) {
          drawPaperPanel(ctx, cancelBtn[0], cancelBtn[1], cancelBtn[2], cancelBtn[3]);
          drawTextCenter(ctx, '返回', cancelBtn[0] + cancelBtn[2] / 2, cancelBtn[1] + 3, COL.ink);
        }
      },
      update() {
        place();
        const { okBtn, cancelBtn } = coords();
        if (pointer.clicked) {
          if (pointer.hit(okBtn[0], okBtn[1], okBtn[2], okBtn[3])) {
            pointer.consume();
            submit();
            return;
          }
          if (cancellable && pointer.hit(cancelBtn[0], cancelBtn[1], cancelBtn[2], cancelBtn[3])) {
            pointer.consume();
            cancel();
            return;
          }
          pointer.consume();
        }
        if (input.pressed('a')) submit();
        else if ((input.pressed('b') || pointer.rightClicked) && cancellable) {
          pointer.consume();
          cancel();
        }
      },
    });
  });
}

function drawSunsetBackdrop(ctx, t) {
  const W = core.W;
  const H = core.H;
  const isTall = H > W;
  const bands = [
    [0, 0.16, '#231528'],
    [0.16, 0.34, '#4c2638'],
    [0.34, 0.52, '#8f3f32'],
    [0.52, 0.68, '#cf6b35'],
    [0.68, 0.78, '#f0b158'],
  ];
  for (const [y0, y1, c] of bands) {
    ctx.fillStyle = c;
    ctx.fillRect(0, Math.floor(y0 * H), W, Math.ceil((y1 - y0) * H) + 1);
  }

  // Twinkling stars in upper dusk sky
  for (let i = 0; i < 14; i++) {
    const sx = (i * 47 + 13) % Math.max(40, W);
    const sy = (i * 23 + 8) % Math.max(24, Math.floor(H * 0.28));
    if ((t + i * 9) % 44 < 30) {
      ctx.fillStyle = i % 3 === 0 ? '#fde6a2' : '#d8c4b8';
      ctx.fillRect(sx, sy, 1, 1);
    }
  }

  const horizonY = Math.floor(H * (isTall ? 0.72 : 0.73));
  const sunX = Math.floor(W * 0.76);
  const sunY = horizonY - (isTall ? 28 : 22);
  ctx.fillStyle = 'rgba(253, 230, 162, 0.22)';
  ctx.beginPath();
  ctx.arc(sunX, sunY, 30, 0, Math.PI * 2);
  ctx.fill();
  ctx.fillStyle = '#fde6a2';
  ctx.beginPath();
  ctx.arc(sunX, sunY, 20, 0, Math.PI * 2);
  ctx.fill();

  // Layered distant mesas and ridgeline
  ctx.fillStyle = '#6a3327';
  ctx.fillRect(Math.floor(W * 0.04), horizonY - 22, 62, 18);
  ctx.fillRect(Math.floor(W * 0.08), horizonY - 30, 34, 8);
  ctx.fillRect(Math.floor(W * 0.42), horizonY - 16, 48, 12);
  ctx.fillRect(Math.max(10, W - 78), horizonY - 20, 58, 16);

  // Swaying silhouette pine trees along ridge
  ctx.fillStyle = '#3b1f19';
  const treeCount = Math.max(7, Math.floor(W / 24));
  for (let i = 0; i < treeCount; i++) {
    const tx = i * 24 + ((i * 7) % 9);
    const th = 14 + ((i * 5) % 10);
    const sway = Math.round(Math.sin(t * 0.04 + i * 1.3));
    ctx.fillRect(tx - 1, horizonY - 4, 3, 6);
    ctx.fillRect(tx - 5 + sway, horizonY - th + 6, 11, 5);
    ctx.fillRect(tx - 3 + sway, horizonY - th + 2, 7, 5);
    ctx.fillRect(tx - 1 + sway, horizonY - th - 1, 3, 4);
  }

  // Gliding pterosaur silhouettes in dusk sky
  for (let p = 0; p < 2; p++) {
    const px = Math.floor(((t * (0.38 + p * 0.14) + p * 140) % (W + 60)) - 30);
    const py = Math.floor(H * (0.2 + p * 0.11) + Math.sin(t * 0.06 + p * 2) * 4);
    const flap = ((t >> 3) + p * 2) % 4 < 2 ? -2 : 2;
    ctx.fillStyle = '#2d1812';
    ctx.fillRect(px, py, 6, 2);
    ctx.fillRect(px + 6, py - 1, 3, 2);
    ctx.fillRect(px - 4, py + flap, 5, 2);
    ctx.fillRect(px + 2, py - flap, 4, 1);
  }

  ctx.fillStyle = '#47251d';
  ctx.fillRect(0, horizonY - 4, W, 18);
  ctx.fillStyle = '#2d1812';
  ctx.fillRect(0, horizonY + 12, W, H - horizonY - 12);

  // Rails & sleepers
  const railY = horizonY + 20;
  ctx.fillStyle = '#4a3224';
  for (let x = 0; x < W; x += 12) ctx.fillRect(x, railY + 1, 5, 5);
  ctx.fillStyle = '#8b735a';
  ctx.fillRect(0, railY, W, 2);
  ctx.fillRect(0, railY + 4, W, 2);

  // Steam locomotive
  const loco = getImage('b_locomotive');
  const lx = Math.floor(W * 0.1);
  const ly = railY - (loco ? loco.height - 2 : 16);
  const puffX = (t * 0.45) % 80;
  for (let i = 0; i < 4; i++) {
    const px = lx + 12 - ((puffX + i * 16) % 56);
    const py = ly - 4 - i * 4;
    ctx.globalAlpha = Math.max(0.15, 0.72 - i * 0.16);
    ctx.fillStyle = '#f2e3cc';
    ctx.fillRect(px, py, 7 - i, 4);
  }
  ctx.globalAlpha = 1;

  if (loco) {
    ctx.drawImage(loco, lx, ly);
  } else {
    ctx.fillStyle = '#231610';
    ctx.fillRect(lx, ly, 48, 16);
    ctx.fillRect(lx + 10, ly - 8, 8, 8);
    ctx.fillStyle = '#d46b38';
    ctx.fillRect(lx + 2, ly + 6, 44, 3);
  }

  const st = getImage('b_station');
  if (st && W >= 240) {
    ctx.drawImage(st, Math.floor(W * 0.68), horizonY + 10 - st.height);
  }

  const walkCol = [0, 4, 5, 4][(t >> 4) % 4];
  const duck = getCell('ducks_main', walkCol, 0, 16, 32);
  ctx.drawImage(duck, Math.floor(W * 0.82), railY - 30);
}

export function createTitleScene() {
  let saved = null;
  let opts = [];
  let idx = 0;
  let busy = false;
  let hasSaved = false;

  const refreshOpts = async () => {
    saved = await storage.load();
    hasSaved = !!(saved && Array.isArray(saved.p));
    opts = hasSaved ? ['继续旅程', '从头开始', '关于本镇'] : ['下车进镇', '关于本镇'];
    idx = 0;
  };

  function layout() {
    const W = core.W;
    const H = core.H;
    const isNarrow = W < 260;
    const st = core.safeArea ? core.safeArea.top : 0;
    const titleW = isNarrow ? W - 16 : Math.min(W - 24, 248);
    const titleX = Math.floor((W - titleW) / 2);
    const titleY = Math.max(st + 12, Math.floor(H * (isNarrow ? 0.14 : 0.08)));
    const rowH = isNarrow ? 24 : 20;
    const menuW = isNarrow ? Math.min(W - 36, 152) : 122;
    const menuH = 16 + opts.length * rowH;
    const totalW = !isNarrow && hasSaved ? menuW + 112 : menuW;
    const mx = isNarrow ? Math.floor((W - menuW) / 2) : Math.floor((W - totalW) / 2);
    const my = titleY + (isNarrow ? 58 : 54);
    const saveCard = hasSaved
      ? (isNarrow ? [mx, my + menuH + 8, menuW, 44] : [mx + menuW + 8, my, 104, 48])
      : null;
    return { isNarrow, titleW, titleX, titleY, menuW, menuH, rowH, mx, my, saveCard };
  }

  async function activate(choice) {
    audio.unlock();
    audio.playSfx('ok');
    busy = true;
    try {
      if (choice === '继续旅程' && saved) {
        const g = unpackSave(saved);
        setGame(g);
        try {
          await fadeOut(260);
          if (startWorldFn) await startWorldFn(g, false);
        } finally {
          if (getFadeAlpha() > 0) await fadeIn(200);
          resetFade();
        }
      } else if (choice === '下车进镇' || choice === '从头开始') {
        if (hasSaved) {
          const yes = await askConfirm('站前旧行囊和菜地进度会被新旅途盖掉，确定重新下车吗？');
          if (!yes) { busy = false; return; }
        }
        const name = await askPlayerName({
          title: '站牌登记名字',
          hint: '新来的，车票上写谁的名字？',
          initial: (saved && saved.nm) || storage.getName() || '旅人',
        });
        if (!name) { busy = false; return; }
        const g = createNewGame(name);
        setGame(g);
        await storage.saveNow();
        try {
          await fadeOut(280);
          if (startWorldFn) await startWorldFn(g, true);
        } finally {
          if (getFadeAlpha() > 0) await fadeIn(200);
          resetFade();
        }
      } else if (choice === '关于本镇') {
        await sayDialog(
          '《落日镇：风沙与龙骨》\n' +
          '百年琥珀地磁风暴让三叠纪、早白垩与晚白垩的地层叠在了一起。种菜、钓鱼、跟镇民交心，带着跨纪元恐龙走出自己的共生之路。\n' +
          '操控：WASD/方向键或点击地面移动，1~8/滚轮切换快捷栏，点击 NPC 对话或送礼，C/Tab 打开大面板。\n' +
          '像素字体采用 TakWolf Fusion Pixel Font 12px（SIL OFL 1.1），单机本地自动保存。'
        );
      }
    } finally {
      busy = false;
    }
  }

  return {
    enter() {
      busy = false;
      refreshOpts();
      audio.playBgm('title');
    },
    draw(ctx) {
      const W = core.W;
      const H = core.H;
      clear(ctx, W, H, '#1b110d');
      const t = getFrame();
      drawSunsetBackdrop(ctx, t);

      const { titleW, titleX, titleY, menuW, menuH, rowH, mx, my, saveCard } = layout();
      drawWoodPanel(ctx, titleX, titleY, titleW, 46);
      drawPaperPanel(ctx, titleX + 4, titleY + 4, titleW - 8, 38);
      drawTextCenter(ctx, `《${UI_TEXT.gameTitle || '落日镇：风沙与龙骨'}》`, W / 2, titleY + 10, COL.ink);
      drawTextCenter(ctx, '西部绿洲生活 × 跨纪元驯龙物语', W / 2, titleY + 25, '#9c4534');

      drawWoodPanel(ctx, mx, my, menuW, menuH);
      drawPaperPanel(ctx, mx + 4, my + 4, menuW - 8, menuH - 8);
      for (let i = 0; i < opts.length; i++) {
        const ry = my + 8 + i * rowH;
        const padY = Math.floor((rowH - 12) / 2);
        if (i === idx) {
          ctx.fillStyle = 'rgba(224, 160, 48, 0.30)';
          ctx.fillRect(mx + 6, ry, menuW - 12, rowH - 2);
          cursor(ctx, mx + 9, ry + padY);
        }
        drawText(ctx, opts[i], mx + 22, ry + padY - 1, i === idx ? COL.ink : COL.ink2);
      }

      if (saveCard && saved) {
        const [sx, sy, sw, sh] = saveCard;
        const days = Math.max(1, (saved.ds | 0) + 1);
        const badges = (saved.b || []).length;
        drawWoodPanel(ctx, sx, sy, sw, sh);
        drawPaperPanel(ctx, sx + 4, sy + 4, sw - 8, sh - 8);
        drawText(ctx, saved.nm || storage.getName() || '旅人', sx + 10, sy + 9, COL.ink);
        drawText(ctx, `第${days}天 · ${badges}星章`, sx + 10, sy + 24, COL.ink2);
      }

      const sb = core.safeArea ? core.safeArea.bottom : 0;
      drawTextCenter(ctx, '点击木牌选项或按确认键出发', core.W / 2, core.H - sb - 16, '#e7d6be', '#241811');
    },
    async update() {
      if (busy || !opts.length) return;
      const { menuW, rowH, mx, my } = layout();

      if (pointer.moved || pointer.clicked) {
        for (let i = 0; i < opts.length; i++) {
          const ry = my + 8 + i * rowH;
          if (pointer.hit(mx + 6, ry, menuW - 12, rowH - 2)) {
            idx = i;
            if (pointer.clicked) {
              pointer.consume();
              await activate(opts[idx]);
              return;
            }
          }
        }
        if (pointer.clicked) pointer.consume();
      }

      if (input.repeat('up')) {
        idx = (idx - 1 + opts.length) % opts.length;
        audio.playSfx('tick');
      } else if (input.repeat('down')) {
        idx = (idx + 1) % opts.length;
        audio.playSfx('tick');
      } else if (input.pressed('a')) {
        await activate(opts[idx]);
      }
    },
  };
}
