#include "process.h"
#include <math.h>
#include <string.h>

/**
 * @brief Проверяет корректность X и вычисляет приведённый показатель Q
 * @param x Показание датчика, %
 * @param q Указатель для записи вычисленного значения Q
 * @return RC_OK при успехе, RC_RANGE или RC_LOG_DOM при ошибке
 */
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

/**
 * @brief Определяет состояние процесса по Q, нижней и верхней границам
 * @param q Значение Q
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @return STATE_NORMAL если lcl <= Q <= ucl, иначе STATE_ALARM
 */
ProcessState check_state(double q, double lcl, double ucl)
{
    if (q < lcl || q > ucl)
        return STATE_ALARM;
    return STATE_NORMAL;
}

/**
 * @brief Возвращает текстовое представление состояния процесса
 * @param state Состояние процесса (ProcessState)
 * @return Строка "НОРМА" или "ТРЕВОГА"
 */
const char* state_to_string(ProcessState state)
{
    if (state == STATE_NORMAL)
        return "НОРМА";
    return "ТРЕВОГА";
}

/**
 * @brief Обнуляет накопленную статистику
 * @param st Указатель на структуру статистики
 */
void stats_reset(Stats* st)
{
    st->sum = 0.0;
    st->min = 0.0;
    st->max = 0.0;
    st->count = 0;
    st->alarms = 0;
}

/**
 * @brief Добавляет одно значение Q в статистику
 * @param st Указатель на структуру статистики
 * @param q Значение Q
 * @param state Состояние процесса (ProcessState)
 */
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

/**
 * @brief Печатает накопленную статистику
 * @param st Указатель на структуру статистики (только чтение)
 */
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

/**
 * @brief Очищает входной буфер stdin до символа новой строки
 */
 /* очищает входной буфер клавиатуры (stdin) от оставшихся символов до конца строки */
void clear_input_line(void)
{
    //int, а не char используется специально, чтобы функция могла корректно распознать специальный код конца файла EOF
    int ch;
    while (1) {
        ch = getchar();
        if (ch == '\n' || ch == EOF)
            break;
    }
}


/**
 * @brief Проверяет токен как число с поддержкой точки и запятой и без лишних символов в конце
 * @param token Входная строка-токен
 * @param out Указатель для записи числа
 * @return 1 при корректном числе, 0 при ошибке
 */
int parse_token_double(const char* token, double* out)
{
    double val;
    char tail;
    char alt[32];
    int i;

    if (sscanf(token, "%lf %c", &val, &tail) == 1)
    {
        *out = val;
        return 1;
    }

    for (i = 0; token[i] != '\0' && i < 31; i++)
    {
        if (token[i] == '.')
            alt[i] = ',';
        else if (token[i] == ',')
            alt[i] = '.';
        else
            alt[i] = token[i];
    }
    alt[i] = '\0';

    if (sscanf(alt, "%lf %c", &val, &tail) == 1)
    {
        *out = val;
        return 1;
    }

    return 0;
}

/**
 * @brief Обрабатывает одно значение X: расчёт Q, контроль, статистика и вывод
 * @param x Показание датчика, %
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param st Указатель на структуру статистики
 */
void handle_record(double x, double lcl, double ucl, int verbose, Stats* st)
{
    double q;
    ReturnCode rc;
    ProcessState state;

    /*расчет х*/
    rc = evaluate_x(x, &q);
    if (rc == RC_RANGE)
    {
        printf("X = %.2f — ошибка: вне диапазона [%.1f; %.1f]\n", x, X_MIN, X_MAX);
        return;
    }
    if (rc == RC_LOG_DOM)
    {
        printf("X = %.2f — ошибка: логарифм не определён\n", x);
        return;
    }
    /*определение статуса посчитаного значения*/
    state = check_state(q, lcl, ucl);
    stats_add(st, q, state);

    /*выбор режима (подробно/кратко)*/
    if (verbose)
    {
        printf("X = %.2f  Q = %.2f  %s (LCL=%.2f, UCL=%.2f)\n", x, q, state_to_string(state), lcl, ucl);
    }
    else if (state == STATE_ALARM)
    {
        printf("ТРЕВОГА: X = %.2f  Q = %.2f (LCL=%.2f, UCL=%.2f)\n", x, q, lcl, ucl);
    }
}

/**
 * @brief Обрабатывает поток: читает значения, считает Q, контролирует границы, выводит результат
 * @param in Входной поток (файл или stdin)
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param from_keyboard 1 — ввод с клавиатуры, 0 — чтение из файла
 * @param st Указатель на структуру статистики
 */
void process_stream(FILE* in, int verbose, double lcl, double ucl, int from_keyboard, Stats* st)
{
    double x;
    char token[16];
    int count = 0;
    int res;

    if (from_keyboard)
    {
        printf("\nВводите числа (например 6,32 или 6.32).\n");
        printf("Для остановки введите stop и нажмите Enter.\n\n");

        while (1)
        {
            printf("X = ");
            res = scanf("%15s", token);
            if (res != 1)
                break;

            if (strcmp(token, "stop") == 0)
            {
                printf("Ввод с клавиатуры завершён.\n");
                break;
            }

            if (!parse_token_double(token, &x))
            {
                printf("Ошибка: некорректный ввод. Введите число или stop.\n");
                continue;
            }

            count++;
            handle_record(x, lcl, ucl, verbose, st);
        }

        clear_input_line();

        if (count > 0)
            printf("Обработано записей: %d\n", count);
        else
            printf("Числа не введены\n");

        return;
    }

    while ((res = fscanf(in, "%15s", token)) == 1)
    {
        if (!parse_token_double(token, &x))
        {
            printf("Ошибка чтения: некорректное значение '%s'\n", token);
            break;
        }
        count++;
        handle_record(x, lcl, ucl, verbose, st);
    }

    if (count == 0)
        printf("Предупреждение: не прочитано ни одной записи\n");
}

/**
 * @brief Настраивает границу контроля (LCL или UCL) через меню
 * @param name Название границы ("LCL" или "UCL")
 * @param bound Указатель на изменяемую границу
 */
void configure_bound(const char* name, double* bound)
{
    double temp_val;
    printf("Текущий %s = %.2f. ", name, *bound);
    printf("Введите новое значение: ");

    if (scanf("%lf", &temp_val) != 1)
    {
        clear_input_line();
        printf("Нужно ввести число. %s не изменён (остался %.2f).\n",name, *bound);
    }
    else
    {
        *bound = temp_val;
        printf("Новый %s = %.2f\n", name, *bound);
    }
}