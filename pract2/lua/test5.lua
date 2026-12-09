-- Задача 5: sum как в Python
print(sum({1, 2, 3, 4}), sum({1, 2, 3}, 10), sum({0.5, 1.5}), sum({}))
print(math.type(sum({1, 2, 3})), math.type(sum({1, 2.0})))
print(pcall(sum, {1, "x"}))
assert(sum({1, 2, 3, 4}) == 10 and sum({}) == 0)
print("OK")
