-- Задача 3: rnd (xorshift32)
for i = 1, 5 do print(rnd()) end
local cnt = {0, 0, 0, 0, 0, 0}
for i = 1, 6000 do local k = rnd(6) + 1; cnt[k] = cnt[k] + 1 end
print("rnd(6) x6000:", table.concat(cnt, " "))
print(pcall(rnd, 0))
