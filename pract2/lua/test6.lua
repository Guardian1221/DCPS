-- Задача 6: модуль utils
local utils = require("utils")
print(utils.hex(255), utils.sum({1, 2, 3}), utils.rnd(100) < 100)
local t = {}
for k in pairs(utils) do t[#t + 1] = k end
table.sort(t)
print("функции модуля: " .. table.concat(t, ", "))
