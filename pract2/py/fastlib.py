"""Задача 12. Привязка Python к библиотеке libfast через ctypes."""
import ctypes
import os
import sys

_name = {"win32": "fast.dll", "darwin": "libfast.dylib"}.get(sys.platform, "libfast.so")
_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", _name)
_lib = ctypes.CDLL(_path)

_lib.rnd.restype = ctypes.c_uint32
_lib.rnd.argtypes = []
_lib.srnd.restype = None
_lib.srnd.argtypes = [ctypes.c_uint32]
_lib.sum.restype = ctypes.c_double
_lib.sum.argtypes = [ctypes.POINTER(ctypes.c_double), ctypes.c_int]
_lib.rsqrt.restype = ctypes.c_float
_lib.rsqrt.argtypes = [ctypes.c_float]
_lib.rsqrt_array.restype = None
_lib.rsqrt_array.argtypes = [ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_int]
_lib.smooth.restype = None
_lib.smooth.argtypes = [ctypes.POINTER(ctypes.c_double), ctypes.c_int, ctypes.c_double]


def rnd():
    return _lib.rnd()


def srnd(seed):
    _lib.srnd(seed)


def sum_(values):
    arr = (ctypes.c_double * len(values))(*values)
    return _lib.sum(arr, len(values))


def rsqrt(x):
    return _lib.rsqrt(x)


def rsqrt_list(values):
    n = len(values)
    src = (ctypes.c_float * n)(*values)
    dst = (ctypes.c_float * n)()
    _lib.rsqrt_array(src, dst, n)
    return list(dst)


def smooth(values, alpha):
    """Экспоненциальное сглаживание: возвращает новый список."""
    n = len(values)
    arr = (ctypes.c_double * n)(*values)
    _lib.smooth(arr, n, alpha)
    return list(arr)


def smooth_array(arr, alpha):
    """Сглаживание на месте для array.array('d'): без копирования данных."""
    buf = (ctypes.c_double * len(arr)).from_buffer(arr)
    _lib.smooth(buf, len(arr), alpha)
