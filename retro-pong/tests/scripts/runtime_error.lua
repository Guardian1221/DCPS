-- Скрипт для теста wasm: на третьем такте происходит ошибка Lua (в wasm она фатальна).
G = { w = 2, h = 2, screen = { 0, 0, 0, 0 }, state = 0, score = 0, score2 = 0, delay = 50 }
local n = 0
function init(seed) end
function update(key)
  n = n + 1
  G.score = n
  if n == 3 then error_here() end      -- вызов неопределённой функции
end
