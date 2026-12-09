-- Задача 7: итератор dir
local names = {}
for name in dir("lua") do names[#names + 1] = name end
table.sort(names)
print("файлов: " .. #names)
for _, n in ipairs(names) do print("  " .. n) end
for name in dir("lua") do break end      -- ранний выход: каталог закроется через __gc
print(pcall(dir, "/нет/такого"))
