"""Проверка корректности и сравнение быстродействия (задачи 10, 11)."""
import math
import random
import timeit
from array import array
import invsqrt
import smoothing
import fastlib

xs = [random.uniform(0.01, 1000.0) for _ in range(100_000)]
err = max(abs(invsqrt.rsqrt_c(x) * math.sqrt(x) - 1) for x in xs[:1000])
print(f"Макс. относительная погрешность rsqrt (C, 1000 значений): {err:.4%}")
assert abs(invsqrt.rsqrt_c(4.0) - 0.5) < 0.01
print("rsqrt_c(4.0) =", invsqrt.rsqrt_c(4.0), " rsqrt_py(4.0) =", invsqrt.rsqrt_py(4.0),
      " 1/sqrt(4) = 0.5")

def t(f, n=3):
    return min(timeit.repeat(f, number=1, repeat=n))

print("\n--- Задача 10: обратный квадратный корень, 100 000 значений")
t_math = t(lambda: [1.0 / math.sqrt(x) for x in xs])
t_py = t(lambda: [invsqrt.rsqrt_py(x) for x in xs])
t_c1 = t(lambda: [invsqrt.rsqrt_c(x) for x in xs])
t_cb = t(lambda: invsqrt.rsqrt_list_c(xs))
print(f"1/math.sqrt (Python)            : {t_math*1000:8.2f} мс")
print(f"алгоритм Quake, чистый Python   : {t_py*1000:8.2f} мс")
print(f"C через ctypes, вызов на элемент: {t_c1*1000:8.2f} мс")
print(f"C через ctypes, весь массив     : {t_cb*1000:8.2f} мс")
print(f"ускорение (чистый Python / C-массив): {t_py/t_cb:.1f}x")

print("\n--- Задача 11: экспоненциальное сглаживание, 1 000 000 значений")
data = [random.random() for _ in range(1_000_000)]
a = smoothing.smooth_py(data[:1000], 0.3)
b = smoothing.smooth_c(data[:1000], 0.3)
assert max(abs(p - q) for p, q in zip(a, b)) < 1e-12
t_sp = t(lambda: smoothing.smooth_py(data, 0.3))
t_sc = t(lambda: smoothing.smooth_c(data, 0.3))
print(f"чистый Python: {t_sp*1000:8.1f} мс")
print(f"C (ctypes), список -> массив -> список: {t_sc*1000:8.1f} мс")
data_arr = array("d", data)
work = array("d", data)
def run_array():
    work[:] = data_arr
    smoothing.smooth_c_array(work, 0.3)
t_sa = t(run_array)
t_copy = t(lambda: work.__setitem__(slice(None), data_arr))
print(f"C (ctypes), array('d') на месте        : {t_sa*1000:8.1f} мс (из них копирование исходных данных {t_copy*1000:.1f} мс)")
print(f"ускорение (чистый Python / C на array) : {t_sp/t_sa:.1f}x")
print(f"C, только вызов smooth (без копирования): {(t_sa-t_copy)*1000:8.1f} мс")

print("\n--- Задача 12: привязка Python")
fastlib.srnd(2463534242)
print("rnd x3:", [fastlib.rnd() for _ in range(3)])
print("sum([1.5, 2.5, 3]) =", fastlib.sum_([1.5, 2.5, 3]))
print("rsqrt(16) =", fastlib.rsqrt(16.0))
print("smooth([1,2,3,4], 0.5) =", fastlib.smooth([1, 2, 3, 4], 0.5))
