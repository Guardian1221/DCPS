#!/usr/bin/env python3
"""Интерпретатор УВМ (задача 1). Формат дампа - XML.
python3 interp.py программа.bin файл_дампа первый_адрес последний_адрес"""
import sys
from isa import Machine1
from uvmcore import interp_main

if __name__ == '__main__':
    sys.exit(interp_main(Machine1, 'xml', sys.argv))
