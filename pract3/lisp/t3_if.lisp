; Задание 3: if и факториал (рекурсивный)
(define (fact n)
  (if (< n 2)
      1
      (* n (fact (- n 1)))))
(print-num (fact 5))  (newline)
(print-num (fact 10)) (newline)
(print-num (fact 20)) (newline)
(display (if (> 2 1) "истина" "ложь")) (newline)
