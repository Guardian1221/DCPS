// Запуск game.wasm под Node.js: node wasm_run.js game.wasm SEED KEY,KEY,...
// Печатает хэш памяти игры после init и после каждого update (как gamecli --trace).
const fs = require('fs');
const [, , wasmPath, seedArg, keysArg] = process.argv;
const keys = (keysArg || '').split(',').filter(s => s !== '').map(Number);
WebAssembly.instantiate(fs.readFileSync(wasmPath), {}).then(({ instance }) => {
  const e = instance.exports;
  const hex = h => (h >>> 0).toString(16).padStart(8, '0');
  const message = () => {                       // сообщение об ошибке: C-строка из памяти wasm
    const bytes = new Uint8Array(e.memory.buffer, e.game_message());
    return new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0)));
  };
  const out = [];
  try {
    const code = e.game_start(Number(seedArg));
    if (code !== 0) { console.log('error=' + code + ' message=' + message()); process.exit(3); }
    out.push(hex(e.game_hash()));
    for (const k of keys) {
      const c = e.game_update(k);
      if (c !== 0) { console.log('error=' + c + ' message=' + message()); process.exit(3); }
      out.push(hex(e.game_hash()));
    }
  } catch (err) {                               // фатальная ошибка Lua в wasm-сборке: trap
    console.log('trap message=' + message());
    process.exit(3);
  }
  // экран: слова памяти, как их видит браузер
  const mem = new Int32Array(e.memory.buffer, e.game_mem(), 16 + 40 * 20);
  console.log(out.join('\n'));
  console.log('state=' + mem[0] + ' score=' + mem[1] + ' score2=' + mem[5] + ' w=' + mem[3] + ' h=' + mem[4]);
});
