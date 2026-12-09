# вводит n и печатает n, n-1, ..., 1
        get
        st    n
loop    ld    n
        jpos  body
        halt
body    put
        ld    n
        sub   one
        st    n
        j     loop
n       const
one     const 1
