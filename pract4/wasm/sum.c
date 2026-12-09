/* Задание 11. Пример из задания 1 (сумма вводимых чисел, ввод заканчивается нулём).
 * Ввод и вывод - импортированные из JavaScript функции prompt и alert. */
__attribute__((import_module("env"), import_name("prompt"))) int js_prompt(void);
__attribute__((import_module("env"), import_name("alert"))) void js_alert(int value);

__attribute__((export_name("run")))
void run(void)
{
    int sum = 0;
    for (;;) {
        int x = js_prompt();
        if (x == 0)
            break;
        sum += x;
    }
    js_alert(sum);
}
