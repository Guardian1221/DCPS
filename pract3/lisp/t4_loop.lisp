; Задание 4: цикл со счётчиком (for (i от до) ...), до - не включительно
(define (fact n)
  (define r 1)
  (for (i 1 (+ n 1))
    (set! r (* r i)))
  r)
(for (n 0 11)
  (print-num n) (print-char 33) (print-char 32) (print-char 61) (print-char 32)
  (print-num (fact n)) (newline))
; цикл while для сравнения
(define k 3)
(while (> k 0) (print-num k) (print-char 32) (set! k (- k 1)))
(newline)
