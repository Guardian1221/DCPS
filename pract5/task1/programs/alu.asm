; Проверка abs(): результаты в ячейках 2000..2002
ldc r1, -7
ldc r2, 2000
abs [r2], r1
ldc r1, 0
ldc r2, 2001
abs [r2], r1
ldc r1, 12345
ldc r2, 2002
abs [r2], r1
