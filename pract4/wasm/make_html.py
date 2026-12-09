# Встраивает sum.wasm (base64) в HTML-страницу index.html
import base64
b64 = base64.b64encode(open('sum.wasm', 'rb').read()).decode()
html = '''<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<title>Сумма чисел на WebAssembly</title>
</head>
<body>
<h1>Сумма вводимых чисел (WebAssembly)</h1>
<p>Нажмите кнопку и вводите числа; ввод заканчивается нулём.</p>
<button id="start">Запустить</button>
<script>
// Модуль, скомпилированный из sum.c (clang --target=wasm32), закодирован в base64
const wasmBase64 = "%s";
const bytes = Uint8Array.from(atob(wasmBase64), c => c.charCodeAt(0));

// Импортируемые функции: prompt и alert браузера
const imports = {
  env: {
    prompt: () => {
      const s = window.prompt("Введите число (0 - конец ввода):");
      const n = parseInt(s, 10);
      return Number.isNaN(n) ? 0 : n;      // отмена или не число завершают ввод
    },
    alert: (n) => window.alert("Сумма: " + n)
  }
};

WebAssembly.instantiate(bytes, imports).then(({ instance }) => {
  document.getElementById("start").onclick = () => instance.exports.run();
});
</script>
</body>
</html>
''' % b64
open('index.html', 'w', encoding='utf-8').write(html)
print('index.html:', len(html), 'байт')
