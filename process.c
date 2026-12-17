#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "process.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

ReturnCode evaluate_x(double x, double* q)
{
    if (x < X_MIN || x > X_MAX)
        return RC_RANGE;

    if (x < X_BREAK1)
    {
        if (x <= 0.0)
            return RC_LOG_DOM;
        *q = 4.0 * log(x) + 15.0;
    }
    else if (x <= X_BREAK2)
    {
        *q = (x - 5.0) * (x - 5.0) + 45.0;
    }
    else
    {
        *q = 2.0 * (x - 8.0) + 60.0;
    }

    return RC_OK;
}

ProcessState check_state(double q, double lcl, double ucl)
{
    if (q < lcl || q > ucl)
        return STATE_ALARM;
    return STATE_NORMAL;
}

void stats_reset(Stats* st)
{
    st->sum = 0.0;
    st->min = 0.0;
    st->max = 0.0;
    st->count = 0;
    st->alarms = 0;
}

void stats_add(Stats* st, double q, ProcessState state)
{
    if (st->count == 0)
    {
        st->min = q;
        st->max = q;
    }
    else
    {
        if (q < st->min) st->min = q;
        if (q > st->max) st->max = q;
    }

    st->sum += q;
    if (state == STATE_ALARM)
        st->alarms++;
    st->count++;
}

void stats_print(const Stats* st)
{
    if (st->count == 0)
    {
        printf("Статистика: нет данных.\n\n");
        return;
    }
    printf("--- Статистика ---\n");
    printf("Обработано Q : %d\n", st->count);
    printf("Среднее Q    : %.2f\n", st->sum / st->count);
    printf("Минимум Q    : %.2f\n", st->min);
    printf("Максимум Q   : %.2f\n", st->max);
    printf("Тревог       : %d\n\n", st->alarms);
}

/* очищает входной буфер клавиатуры (stdin) от оставшихся символов до конца строки */
void clear_input_line(void)
{
    //int, а не char используется специально, чтобы функция могла корректно распознать специальный код конца файла EOF
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

int read_double(const char* prompt, double* out)
{
    printf("%s", prompt);
    if (scanf("%lf", out) != 1)
    {
        clear_input_line();
        return 0;
    }
    return 1;
}

double parse_x(const char* s)
{
    char buf[64];
    char dec_point = localeconv()->decimal_point[0];
    int i = 0;

    while (s[i] != '\0' && i < 63)
    {
        if (s[i] == ',' || s[i] == '.')
            buf[i] = dec_point;
        else
            buf[i] = s[i];
        i++;
    }
    buf[i] = '\0';

    return atof(buf);
}

void process_stream(FILE* in, int verbose, double lcl, double ucl, int from_keyboard, Stats* st)
{
    char line[256];
    double x, q;
    ReturnCode rc;
    ProcessState state;
    int count = 0;
    int line_no = 0;

    if (from_keyboard)
    {
        printf("\nВводите числа через запятую или точку (например 6,32).\n");
        printf("Для остановки введите stop и нажмите Enter.\n\n");
    }

    while (1)
    {
        if (from_keyboard)
            printf("X = ");

        if (fgets(line, sizeof(line), in) == NULL)
            break;

        line_no++;

        if (from_keyboard && strncmp(line, "stop", 4) == 0)
        {
            printf("Ввод с клавиатуры завершён.\n");
            break;
        }
        /*пустые строки пропускаются*/
        if (line[0] == '\n' || line[0] == '\0')
            continue;
        /*проверяет схожесть начала строки с числом*/
        if (!((line[0] >= '0' && line[0] <= '9') || line[0] == '-' || line[0] == '+' || line[0] == '.' || line[0] == ','))
        {
            if (from_keyboard)
                fprintf(stderr, "Это не число. Введите число или stop.\n");
            else
                fprintf(stderr, "Строка %d: не число, пропущено\n", line_no);
            continue;
        }

        x = parse_x(line);
        count++;

        /*расчет х*/
        rc = evaluate_x(x, &q);
        if (rc == RC_RANGE)
        {
            fprintf(stderr, "X = %.2f — ошибка: вне диапазона [%.1f; %.1f]\n",
                x, X_MIN, X_MAX);
            continue;
        }
        if (rc == RC_LOG_DOM)
        {
            fprintf(stderr, "X = %.2f — ошибка: логарифм не определён\n", x);
            continue;
        }
        /*определение статуса посчитаного значения*/
        state = check_state(q, lcl, ucl);
        stats_add(st, q, state);

        /*выбор режима (подробно/кратко)*/
        if (verbose)
        {
            printf("X = %.2f  Q = %.2f  %s (LCL=%.2f, UCL=%.2f)\n",
                x, q, state == STATE_NORMAL ? "НОРМА" : "ТРЕВОГА", lcl, ucl);
        }
        else if (state == STATE_ALARM)
        {
            printf("ТРЕВОГА: X = %.2f  Q = %.2f (LCL=%.2f, UCL=%.2f)\n", x, q, lcl, ucl);
        }
    }

    if (!from_keyboard && count == 0)
        fprintf(stderr, "Предупреждение: не прочитано ни одной записи\n");

    if (from_keyboard)
        printf("\nВыберите пункт меню.\n");
    else
        printf("\n");
}
