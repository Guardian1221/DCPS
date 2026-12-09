"""Задача 11. Экспоненциальное сглаживание: C (smooth) через ctypes и на чистом Python."""
from fastlib import smooth as smooth_c, smooth_array as smooth_c_array


def smooth_py(values, alpha):
    out = list(values)
    for i in range(1, len(out)):
        out[i] = alpha * out[i] + (1.0 - alpha) * out[i - 1]
    return out


__all__ = ["smooth_c", "smooth_c_array", "smooth_py"]
