; Задание 5: звёздное небо. rnd из практики 2 (xorshift32), записанный на Lisp
(define seed 2463534242)
(define (rnd)
  (set! seed (bitand (bitxor seed (shl seed 13)) 4294967295))
  (set! seed (bitxor seed (shr seed 17)))
  (set! seed (bitand (bitxor seed (shl seed 5)) 4294967295))
  seed)
(define (rnd-range n) (mod (rnd) n))        ; случайное число в [0, n)

(define W 640)
(define H 400)
(gfx-init W H)
(gfx-clear "#050514")

; сумерки у горизонта: полосы от тёмного к синему
(define sky (array "#07071c" "#0a0a26" "#0d0d30" "#10123a" "#141844" "#191f50"))
(for (i 0 6)
  (gfx-rect 0 (+ 270 (* i 22)) W 22 (array-ref sky i)))

; звёзды: разная яркость и размер
(define colors (array "#ffffff" "#ffe9c4" "#c4d8ff" "#ffd2d2" "#b0b0b0"))
(for (i 0 350)
  (define x (rnd-range W))
  (define y (rnd-range 330))
  (define c (array-ref colors (rnd-range 5)))
  (if (< (rnd-range 10) 2)
      (gfx-rect x y 2 2 c)
      (gfx-point x y c)))

; луна
(gfx-circle 520 80 34 "#f2f2d8")
(gfx-circle 534 72 30 "#050514")
(gfx-show)
