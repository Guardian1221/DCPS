"""Задача 10. Обратный квадратный корень: C (Quake III) через ctypes и на чистом Python."""
import struct
from fastlib import rsqrt as rsqrt_c, rsqrt_list as rsqrt_list_c


def rsqrt_py(x):
    """Тот же алгоритм на чистом Python (float32 эмулируется через struct)."""
    i = struct.unpack("<i", struct.pack("<f", x))[0]
    i = 0x5F3759DF - (i >> 1)
    y = struct.unpack("<f", struct.pack("<i", i))[0]
    return y * (1.5 - 0.5 * x * y * y)


__all__ = ["rsqrt_c", "rsqrt_list_c", "rsqrt_py"]
