-- Пинг-понг. Игровая логика на Lua; ядро и платформы правил игры не знают.
--
-- Слева ракетка игрока (клавиши вверх/вниз), справа ракетка компьютера. Игра идёт до WIN_SCORE очков.
-- Интерфейс с платформой:
--   init(seed)   вызывается один раз при запуске;
--   update(key)  вызывается на каждом такте (key: 0 нет, 1 вверх, 2 вниз, 5 пробел);
--   G            таблица состояния, которую читает платформа:
--                w, h, screen (массив w*h кодов клеток, с 1), state (0 идёт, 1 проигрыш, 2 победа),
--                score (игрок), score2 (компьютер), delay (мс между тактами).
-- Доступны только целые числа и две функции хоста: rand(n) -> 0..n-1 и srand(seed).

local W, H = 40, 20
local EMPTY, WALL, PADDLE, BALL, NET = 0, 1, 2, 3, 4      -- коды клеток экрана
local K_UP, K_DOWN, K_FIRE = 1, 2, 5
local PLAYING, OVER, WON = 0, 1, 2                          -- OVER: выиграл компьютер, WON: игрок
local PH = 5                                                -- высота ракетки
local LX, RX = 2, W - 3                                     -- столбцы ракеток
local WIN_SCORE = 5

G = { w = W, h = H, screen = {}, state = PLAYING, score = 0, score2 = 0, delay = 60 }

local py, ay          -- верхняя клетка ракетки игрока и компьютера
local bx, by          -- положение мяча
local vx, vy          -- скорость мяча: vx = -1 или 1, vy = -1, 0 или 1
local aerr            -- ошибка прицеливания компьютера (меняется при каждом отбитии игроком)
local tick

local function clamp_paddle(y)
  if y < 1 then return 1 end
  if y > H - 1 - PH then return H - 1 - PH end
  return y
end

-- Подача: мяч в центре, летит к тому, кто пропустил (dir = -1 к игроку, 1 к компьютеру).
local function serve(dir)
  bx = W // 2
  by = 1 + rand(H - 2)
  vx = dir
  vy = rand(3) - 1
end

local function reset()
  py = (H - PH) // 2
  ay = (H - PH) // 2
  tick = 0
  G.score, G.score2 = 0, 0
  G.delay = 60
  G.state = PLAYING
  aerr = rand(9) - 4
  serve(1 - 2 * rand(2))
end

-- Угол отскока зависит от того, какой частью ракетки отбит мяч (деление с усечением к нулю).
local function bounce_angle(y, top)
  local d = y - (top + PH // 2)
  if d < 0 then return -((-d) // 2) end
  return d // 2
end

local function move_ball()
  local nx, ny = bx + vx, by + vy
  if ny < 1 or ny > H - 2 then              -- отскок от верхней и нижней стен
    vy = -vy
    ny = by + vy
  end
  if nx == LX and vx < 0 and ny >= py and ny < py + PH then
    vx = 1
    vy = bounce_angle(ny, py)
    nx = LX + 1
    aerr = rand(9) - 4                      -- компьютер прицеливается заново (при |ошибке| > 2 промахнётся)
  end
  if nx == RX and vx > 0 and ny >= ay and ny < ay + PH then
    vx = -1
    vy = bounce_angle(ny, ay)
    nx = RX - 1
  end
  bx, by = nx, ny
  if bx < 1 then                            -- мяч ушёл за левый край: очко компьютера
    G.score2 = G.score2 + 1
    serve(-1)
  end
  if bx > W - 2 then                        -- за правый край: очко игрока
    G.score = G.score + 1
    serve(1)
  end
  if G.score >= WIN_SCORE then G.state = WON end
  if G.score2 >= WIN_SCORE then G.state = OVER end
end

-- Компьютер: пока мяч летит к нему, следует за точкой by + aerr на полной скорости;
-- когда мяч улетает, медленно возвращается к центру.
local function move_ai()
  local target, move = by + aerr, true
  if vx < 0 then
    target = H // 2
    move = tick % 2 == 0
  end
  if move then
    if target < ay + PH // 2 then ay = clamp_paddle(ay - 1) end
    if target > ay + PH // 2 then ay = clamp_paddle(ay + 1) end
  end
end

local function draw()
  local s = G.screen
  for i = 1, W * H do s[i] = EMPTY end
  for x = 0, W - 1 do
    s[x + 1] = WALL
    s[(H - 1) * W + x + 1] = WALL
  end
  for y = 2, H - 2, 2 do s[y * W + W // 2 + 1] = NET end
  for i = 0, PH - 1 do
    s[(py + i) * W + LX + 1] = PADDLE
    s[(ay + i) * W + RX + 1] = PADDLE
  end
  s[by * W + bx + 1] = BALL
end

function init(seed)
  srand(seed)
  reset()
  draw()
end

function update(key)
  if G.state ~= PLAYING then
    if key == K_FIRE then
      reset()
      draw()
    end
    return
  end
  if key == K_UP then py = clamp_paddle(py - 1) end
  if key == K_DOWN then py = clamp_paddle(py + 1) end
  tick = tick + 1
  move_ai()
  move_ball()
  draw()
end
