-- Задача 9. Игра «Лови блоки»: стрелки влево/вправо, пробел — рестарт, Esc — выход.
-- Счёт показан рядом жёлтых квадратов вверху, жизни — красными квадратами.
local W, H
local player, blocks, score, lives, spawn_t, speed

local function reset()
  W, H = gfx.size()
  player = {x = W / 2 - 40, y = H - 30, w = 80, h = 16}
  blocks, score, lives, spawn_t, speed = {}, 0, 3, 0, 150
end

function init()
  math.randomseed(engine.ticks())
  reset()
end

function update(dt)
  if input.down("escape") then engine.quit() end
  if lives <= 0 then
    if input.down("space") then reset() end
    return
  end
  if input.down("left") then player.x = player.x - 400 * dt end
  if input.down("right") then player.x = player.x + 400 * dt end
  player.x = math.max(0, math.min(W - player.w, player.x))

  spawn_t = spawn_t - dt
  if spawn_t <= 0 then
    blocks[#blocks + 1] = {x = math.random(0, W - 24), y = -24, s = 24}
    spawn_t = math.max(0.3, 1.0 - score * 0.03)
  end
  for i = #blocks, 1, -1 do
    local b = blocks[i]
    b.y = b.y + (speed + score * 5) * dt
    if b.y + b.s >= player.y and b.y <= player.y + player.h
       and b.x + b.s >= player.x and b.x <= player.x + player.w then
      score = score + 1
      table.remove(blocks, i)
    elseif b.y > H then
      lives = lives - 1
      table.remove(blocks, i)
    end
  end
end

function draw()
  gfx.clear(20, 20, 40)
  gfx.rect(player.x, player.y, player.w, player.h, 80, 200, 120)
  for _, b in ipairs(blocks) do gfx.rect(b.x, b.y, b.s, b.s, 240, 140, 60) end
  for i = 1, math.min(score, 40) do gfx.rect(8 + (i - 1) * 12, 8, 10, 10, 250, 220, 60) end
  for i = 1, lives do gfx.rect(W - 20 * i, 8, 14, 14, 220, 50, 50) end
  if lives <= 0 then gfx.rect(W / 2 - 100, H / 2 - 30, 200, 60, 200, 30, 30) end
end
