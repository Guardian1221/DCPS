; Задание 6: комментарии, строки и формат конфигурации в стиле ini, записанный на Lisp.
; Формат: (секция (ключ значение) (ключ значение) ...)  - конфигурация это список секций.
(define config
  '((server   (host "localhost") (port 8080) (debug #t))
    (database (user "admin") (password "s3cret") (name "main db"))
    (window   (width 1280) (height 720) (title "Моё приложение"))))

; (cfg-get config 'секция 'ключ) -> значение или #f
(define (cfg-get cfg section key)
  (define sec (assoc section cfg))
  (if sec
      (let ((pair (assoc key (cdr sec))))
        (if pair (car (cdr pair)) #f))
      #f))

; вывод конфигурации в привычном ini-виде
(define (print-section sec)
  (display "[") (display (car sec)) (display "]") (newline)
  (define items (cdr sec))
  (while (not (null? items))
    (define kv (car items))
    (display (car kv)) (display " = ") (write (car (cdr kv))) (newline)
    (set! items (cdr items))))
(define (print-ini cfg)
  (while (not (null? cfg))
    (print-section (car cfg))
    (set! cfg (cdr cfg))))

(print-ini config)
(newline)
(display (string-append "Адрес: " (cfg-get config 'server 'host)
                        ":" (number->string (cfg-get config 'server 'port))))
(newline)
(display (string-append "Заголовок окна: " (cfg-get config 'window 'title))) (newline)
(display "Нет такого ключа: ") (write (cfg-get config 'server 'nothing)) (newline)
(display "Длина строки \"password\": ")
(print-num (string-length "password")) (newline)
