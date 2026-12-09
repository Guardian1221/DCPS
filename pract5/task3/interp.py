#!/usr/bin/env python3
"""Интерпретатор УВМ (задача 3). Формат дампа - JSON.
python3 interp.py программа.bin файл_дампа первый_адрес последний_адрес"""
import sys
from isa import Machine3
from uvmcore import interp_main

if __name__ == '__main__':
    sys.exit(interp_main(Machine3, 'json', sys.argv))
