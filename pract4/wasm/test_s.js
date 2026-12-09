// Задание 10: проверка wasmInstance.exports.S(10)
const fs = require('fs');
WebAssembly.instantiate(fs.readFileSync('s.wasm'), {}).then(({ instance: wasmInstance }) => {
  console.log('exports:', Object.keys(wasmInstance.exports).join(', '));
  for (const n of [1, 10, 100]) console.log(`wasmInstance.exports.S(${n}) =`, wasmInstance.exports.S(n));
});
