// Браузерная платформа: загружает game.wasm (то же ядро, тот же Lua и тот же скрипт игры, что и в
// консольной версии), читает mem[] игры и рисует кадр на canvas.
const SYS_STATE = 0, SYS_SCORE = 1, SYS_DELAY = 2, SYS_WIDTH = 3, SYS_HEIGHT = 4, SYS_SCORE2 = 5, SYS_SCREEN = 16;
const KEY_NONE = 0, KEY_UP = 1, KEY_DOWN = 2, KEY_FIRE = 5;
const COLORS = ['#000', '#888', '#fff', '#ffd23f', '#333'];   // пусто, стена, ракетка, мяч, сетка

const canvas = document.getElementById('screen');
const ctx = canvas.getContext('2d');
let pending = KEY_NONE;

addEventListener('keydown', ev => {
  const map = { ArrowUp: KEY_UP, w: KEY_UP, W: KEY_UP, ArrowDown: KEY_DOWN, s: KEY_DOWN, S: KEY_DOWN, ' ': KEY_FIRE };
  if (ev.key in map) { pending = map[ev.key]; ev.preventDefault(); }
});

fetch('game.wasm').then(r => r.arrayBuffer()).then(buf => WebAssembly.instantiate(buf, {})).then(({ instance }) => {
  const g = instance.exports;
  // Сообщение об ошибке игры (C-строка в памяти wasm). Ошибки Lua в wasm-сборке фатальны (trap).
  const message = () => {
    const bytes = new Uint8Array(g.memory.buffer, g.game_message());
    return new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0)));
  };
  const showError = text => { document.getElementById('score').textContent = 'Ошибка игры: ' + text; };
  try {
    if (g.game_start((Math.random() * 0x7fffffff) | 1) !== 0) return showError(message());
  } catch (e) { return showError(message()); }

  function frame() {
    // Память читается заново: wasm-память может быть пересоздана при росте.
    const mem = new Int32Array(g.memory.buffer, g.game_mem(), 2048);
    const w = mem[SYS_WIDTH], h = mem[SYS_HEIGHT];
    const cw = canvas.width / w, ch = canvas.height / h;
    for (let y = 0; y < h; y++)
      for (let x = 0; x < w; x++) {
        ctx.fillStyle = COLORS[mem[SYS_SCREEN + y * w + x]] || COLORS[0];
        ctx.fillRect(x * cw, y * ch, cw, ch);
      }
    const status = mem[SYS_STATE] === 2 ? ' — ВЫ ВЫИГРАЛИ!' : mem[SYS_STATE] === 1 ? ' — вы проиграли' : '';
    document.getElementById('score').textContent = 'Вы: ' + mem[SYS_SCORE] + '   Компьютер: ' + mem[SYS_SCORE2] + status;
    const key = pending; pending = KEY_NONE;
    try {
      if (g.game_update(key) !== 0) return showError(message());
    } catch (e) { return showError(message()); }
    setTimeout(frame, mem[SYS_DELAY] || 50);
  }
  frame();
});
