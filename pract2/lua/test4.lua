-- Задача 4: hex как в Python
print(hex(255), hex(0), hex(-255), hex(4096), hex(math.maxinteger))
assert(hex(255) == "0xff" and hex(-255) == "-0xff" and hex(0) == "0x0")
print("OK")
