import * as core from './engine/core.js';
const { initCore, startLoop, press, release, scenes, resize, fadeIn, resetFade } = core;
import { loadPixelFont } from './engine/font.js';
import { loadSprites } from './engine/sprites.js';
import { audio } from './engine/audio.js';
import { storage } from './engine/storage.js';
import { playBattle } from './battle/scene.js';
import { getGame, packSave } from './systems/session.js';
import { createTitleScene, bindWorldStart } from './scenes/title.js';
import { createOverworldScene, bindBattle } from './scenes/overworld.js';

function bindTouchControls() {
  if (typeof document === 'undefined') return;
  const btns = document.querySelectorAll('[data-btn]');
  for (let i = 0; i < btns.length; i++) {
    const el = btns[i];
    const name = el.getAttribute('data-btn');
    if (!name) continue;
    let active = false;
    const down = (e) => {
      if (e) e.preventDefault();
      if (active) return;
      active = true;
      el.classList.add('on');
      audio.unlock();
      press(name);
    };
    const up = (e) => {
      if (e) e.preventDefault();
      if (!active) return;
      active = false;
      el.classList.remove('on');
      release(name);
    };
    el.addEventListener('touchstart', down, { passive: false });
    el.addEventListener('touchend', up, { passive: false });
    el.addEventListener('touchcancel', up, { passive: false });
    el.addEventListener('mousedown', down);
    el.addEventListener('mouseup', up);
    el.addEventListener('mouseleave', up);
  }

  const muteBtn = document.getElementById('mute');
  if (muteBtn) {
    const syncMute = () => {
      muteBtn.textContent = audio.isMuted() ? '声音：关' : '声音：开';
    };
    syncMute();
    muteBtn.addEventListener('click', () => {
      audio.unlock();
      audio.toggleMute();
      syncMute();
    });
  }
}

export async function boot({
  fontUrl = './fonts/fusion-pixel-12px-subset.woff2',
  imgBase = './img/',
  host = globalThis.LZ_HOST,
} = {}) {
  storage.open(host);
  const canvas = typeof document !== 'undefined' ? document.getElementById('screen') : null;
  const ctx = initCore(canvas);
  if (ctx) {
    const W = core.W;
    const H = core.H;
    ctx.fillStyle = '#2d1c2e';
    ctx.fillRect(0, 0, W, 72);
    ctx.fillStyle = '#9c4534';
    ctx.fillRect(0, 72, W, 44);
    ctx.fillStyle = '#47251d';
    ctx.fillRect(0, 116, W, H - 116);
    ctx.fillStyle = '#f7efe0';
    ctx.fillRect(36, 58, W - 72, 42);
    ctx.strokeStyle = '#5c3d28';
    ctx.lineWidth = 2;
    ctx.strokeRect(37, 59, W - 74, 40);
    ctx.fillStyle = '#36261a';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.font = '12px "PingFang SC", "Microsoft YaHei", sans-serif';
    ctx.fillText('落日镇蒸汽列车进站中…', W / 2, 79);
    ctx.textAlign = 'left';
    ctx.textBaseline = 'top';
    ctx.lineWidth = 1;
  }
  bindTouchControls();
  audio.init();

  await Promise.all([
    loadPixelFont(fontUrl),
    loadSprites(imgBase),
  ]);
  resize();

  const title = createTitleScene();
  const overworld = createOverworldScene();

  bindBattle(playBattle);
  bindWorldStart(async (g, isNew) => {
    scenes.replaceAll(overworld);
    overworld.init(g);
    await fadeIn(280);
    resetFade();
    await overworld.onEntered(isNew);
  });

  storage.bindSerializer(
    () => (getGame() ? { data: packSave(getGame()) } : null),
    () => scenes.top() === overworld,
  );

  scenes.push(title);
  startLoop();
  return { title, overworld };
}

globalThis.DuckFrontier = { boot };
