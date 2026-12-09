-- Задача 8. «Чёрный квадрат» на Lua (ядро — engine.c)
function draw()
  local w, h = gfx.size()
  gfx.clear(255, 255, 255)
  local side = math.floor(math.min(w, h) * 0.6)
  gfx.rect((w - side) // 2, (h - side) // 2, side, side, 0, 0, 0)
  if input.down("escape") then engine.quit() end
end
