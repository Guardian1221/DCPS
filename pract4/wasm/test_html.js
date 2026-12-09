const fs = require('fs');
const html = fs.readFileSync('index.html', 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const inputs = ['10', '20', '12', '0'];
const log = [];
const window = {
  prompt: (msg) => { const v = inputs.shift(); log.push(`prompt -> ${v}`); return v; },
  alert: (msg) => log.push(`alert: ${msg}`),
};
let onclick;
const document = { getElementById: () => ({ set onclick(f) { onclick = f; } }) };
new Function('window', 'document', 'atob', 'WebAssembly', 'Uint8Array', 'parseInt', 'Number',
  script)(window, document, (s) => Buffer.from(s, 'base64').toString('binary'), WebAssembly, Uint8Array, parseInt, Number);
setTimeout(() => { onclick(); console.log(log.join('\n')); }, 100);
