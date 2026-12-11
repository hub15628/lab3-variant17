#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
#define __USE_MINGW_ANSI_STDIO 1
#endif

#include <conio.h>
#include <windows.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_N 1000000L
#define MAX_X 1000000.0
#define KEY_UP 256
#define KEY_DOWN 257
#define KEY_NONE 258

//исходная функция
double initial(double x)
{
    return x*x*x - x*x + 5*x + 8;
}

//первообразная
double primitive(double x)
{
    return x*x*x*x / 4.0 - x*x*x / 3.0
           + 5.0*x*x / 2.0 + 8.0*x;
}

//поиск корня методом половинного деления
double find_root(void)
{
    double left = -2.0, right = -1.0;

    for (int i = 0; i < 100; i++) {
        double middle = (left + right) / 2.0;

        if (initial(left) * initial(middle) <= 0)
            right = middle;
        else
            left = middle;
    }

    return (left + right) / 2.0;
}

//считывание строки с клавиатуры
int read_line(const char *message, char *line, size_t size)
{
    int ch;
    printf("%s", message);
    fflush(stdout);

    if (fgets(line, (int)size, stdin) == NULL) {
        printf("\nВвод завершён.\n");
        exit(EXIT_SUCCESS);
    }

    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        while ((ch = getchar()) != '\n' && ch != EOF) { }
        printf("Ошибка: слишком длинная строка.\n");
        return 0;
    }

    return 1;
}

//проверка на наличие пробелов
int only_spaces(const char *text)
{
    while (isspace((unsigned char)*text)) ++text;
    return *text == '\0';
}

//проверка вещественного числа
double read_real(const char *message)
{
    char line[256], *end;
    double value;

    for (;;) {
        if (!read_line(message, line, sizeof(line))) continue;

        errno = 0;
        value = strtod(line, &end);

        if (end != line && only_spaces(end) && errno == 0 &&
            isfinite(value) && fabs(value) <= MAX_X)
            return value;

        printf("Ошибка: введите число от -1000000 до 1000000.\n");
    }
}

//проверка целого числа
long read_integer(const char *message, long low, long high)
{
    char line[256], *end;
    long value;

    for (;;) {
        if (!read_line(message, line, sizeof(line))) continue;

        errno = 0;
        value = strtol(line, &end, 10);

        if (end != line && only_spaces(end) && errno == 0 &&
            value >= low && value <= high)
            return value;

        printf("Ошибка: требуется целое число от %ld до %ld.\n",
               low, high);
    }
}

//ввод пределов интегрирования
void read_limits(double root, double *a, double *b)
{
    double left, right;

    for (;;) {
        left = read_real("Левый предел a = ");
        right = read_real("Правый предел b = ");

        if (left < root) {
            printf("Ошибка: левый предел должен быть не меньше корня %.12f.\n",
                   root);
            continue;
        }

        if (right <= left) {
            printf("Ошибка: правый предел должен быть больше левого.\n");
            continue;
        }

        *a = left;
        *b = right;

        printf("Пределы успешно приняты.\n");
        return;
    }
}

//ввод шага интегрирования
double read_step(double a, double b)
{
    double h, count;

    for (;;) {
        h = read_real("Шаг интегрирования h = ");

        if (h <= 0) {
            printf("Ошибка: шаг должен быть больше нуля.\n");
            continue;
        }

        count = ceil((b - a) / h);

        if (!isfinite(count) || count > MAX_N) {
            printf("Ошибка: слишком много разбиений. Увеличьте шаг.\n");
            continue;
        }

        printf("Шаг интегрирования принят.\n");
        return h;
    }
}

//метод правых прямоугольников
double right_rectangles(double a, double b, double h)
{
    double left, right, width, sum = 0.0;
    long n = (long)ceil((b - a) / h);

    left = a;

    for (long i = 1; i <= n; i++) {
        right = fmin(a + i*h, b);
        width = right - left;

        sum += initial(right) * width;
        left = right;
    }

    return sum;
}

//точное значение интеграла
double exact_integral(double a, double b)
{
    return primitive(b) - primitive(a);
}

//вычисление абсолютной и относительной погрешности
void show_error(double approximate, double exact)
{
    double mistake = fabs(exact - approximate);

    printf("Абсолютная погрешность = %.10f\n", mistake);

    if (exact != 0.0)
        printf("Относительная погрешность = %.6f %%\n",
               100.0 * mistake / fabs(exact));
    else
        printf("Относительная погрешность не определена.\n");
}

//проверка интерактивной консоли
int interactive_console(void)
{
    DWORD input_mode, output_mode;

    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &input_mode) &&
           GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &output_mode);
}

//считывание клавиш
int read_menu_key(void)
{
    int key = _getch();

    if (key == 0 || key == 224) {
        key = _getch();

        if (key == 72) return KEY_UP;
        if (key == 80) return KEY_DOWN;

        return KEY_NONE;
    }

    return key;
}

//заголовок программы
void show_title(void)
{
    printf("Лабораторная работа №3\n");
    printf("Вариант 17. Метод правых прямоугольников.\n");
    printf("y = x^3 - x^2 + 5x + 8\n\n");
}

void wait_for_enter(void)
{
    if (!interactive_console()) return;
    printf("\nНажмите Enter для возврата в меню.");
    fflush(stdout);
    while (read_menu_key() != '\r') { }
}
//вывод меню
void show_menu(double a, double b, double h,
               int limits_ready, int step_ready, int active)
{
    const char *items[] = {
        "1 - Ввод пределов интегрирования",
        "2 - Ввод шага интегрирования",
        "3 - Информация о функции и корне",
        "4 - Численный расчёт",
        "5 - Точное значение интеграла",
        "6 - Оценка погрешности",
        "7 - Выход"
    };

    for (int i = 0; i < 7; i++)
        printf("%s %s\n", i == active ? ">" : " ", items[i]);

    if (limits_ready)
        printf("Текущие пределы: [%.10g; %.10g]\n", a, b);
    else
        printf("Пределы ещё не введены.\n");

    if (step_ready)
        printf("Текущий шаг: %.10g\n", h);
    else
        printf("Шаг ещё не введён.\n");

    if (active >= 0)
        printf("Стрелки вверх/вниз - перемещение; Enter - выбор.\n");

    fflush(stdout);
}

//выбор пункта меню
int choose_menu(double a, double b, double h,
                int limits_ready, int step_ready, int *active)
{
    int key, number;

    if (!interactive_console()) {
        show_title();
        show_menu(a, b, h, limits_ready, step_ready, -1);
        return (int)read_integer("Пункт меню: ", 1, 7);
    }

    for (;;) {
        system("cls");
        show_title();
        show_menu(a, b, h, limits_ready, step_ready, *active);

        key = read_menu_key();

        if (key >= '1' && key <= '7') {
            number = key - '0';
            *active = number - 1;
            return number;
        }

        if (key == '\r' || key == '\n')
            return *active + 1;

        if (key == KEY_UP)
            *active = (*active + 6) % 7;
        else if (key == KEY_DOWN)
            *active = (*active + 1) % 7;
    }
}

//главная функция программы
int main(void)
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    double root = find_root();
    double a = 0.0, b = 0.0, h = 0.0;
    double approximate = 0.0, exact = 0.0;

    int limits_ready = 0, step_ready = 0;
    int numeric_ready = 0, exact_ready = 0;
    int active = 0, number, running = 1;

    do {
        number = choose_menu(a, b, h, limits_ready,
                             step_ready, &active);

        switch (number) {
        case 1:
            read_limits(root, &a, &b);
            limits_ready = 1;
            step_ready = numeric_ready = exact_ready = 0;
            h = 0.0;
            break;

        case 2:
            if (limits_ready) {
                h = read_step(a, b);
                step_ready = 1;
                numeric_ready = 0;
            }
            else
                printf("Сначала введите пределы (пункт 1).\n");
            break;

        case 3:
            printf("Функция: x^3 - x^2 + 5x + 8\n");
            printf("Первообразная: x^4/4 - x^3/3 + 5x^2/2 + 8x\n");
            printf("Корень функции: %.12f\n", root);
            printf("Производная: 3x^2 - 2x + 5\n");
            printf("Функция возрастает на всей числовой прямой.\n");
            printf("Положительная область: x > %.12f\n", root);
            break;

        case 4:
            if (!limits_ready)
                printf("Сначала введите пределы (пункт 1).\n");
            else if (!step_ready)
                printf("Сначала введите шаг (пункт 2).\n");
            else {
                approximate = right_rectangles(a, b, h);
                numeric_ready = 1;

                printf("Численное значение интеграла: %.10f\n",
                       approximate);
            }
            break;

        case 5:
            if (limits_ready) {
                exact = exact_integral(a, b);
                exact_ready = 1;

                printf("Точное значение интеграла: %.10f\n", exact);
            }
            else
                printf("Сначала введите пределы (пункт 1).\n");
            break;

        case 6:
            if (numeric_ready && exact_ready)
                show_error(approximate, exact);
            else
                printf("Сначала выполните численный и точный расчёт.\n");
            break;

        case 7:
            printf("Работа завершена.\n");
            running = 0;
            break;
        }

        if (running) wait_for_enter();

    } while (running);

    return 0;
}