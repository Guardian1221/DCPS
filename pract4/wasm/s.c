/* Задание 10. S = n(n+1)/2 для компиляции в WebAssembly */
__attribute__((export_name("S")))
int S(int n)
{
    return n * (n + 1) / 2;
}
