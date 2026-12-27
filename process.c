#include "process.h"
#include <math.h>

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
 * @return STATE_NORMAL если lcl <= Q <= ucl,
 *         STATE_ALARM_LOW если Q < lcl,
 *         STATE_ALARM_HIGH если Q > ucl
 */
ProcessState check_state(double q, double lcl, double ucl)
{
    if (q < lcl)
        return STATE_ALARM_LOW;
    if (q > ucl)
        return STATE_ALARM_HIGH;
    return STATE_NORMAL;
}

/**
 * @brief Возвращает текстовое представление состояния процесса
 * @param state Состояние процесса (ProcessState)
 * @return Строка с описанием состояния и причины тревоги
 */
const char* state_to_string(ProcessState state)
{
    if (state == STATE_NORMAL)
        return "НОРМА";
    if (state == STATE_ALARM_LOW)
        return "ТРЕВОГА: значение Q < LCL";
    return "ТРЕВОГА: значение Q > UCL";
}


/**
 * @brief Очищает входной буфер stdin до символа новой строки
 */
void clear_input_line(void)
{
    int ch;
    while (1) {
        ch = getchar();
        if (ch == '\n' || ch == EOF)
            break;
    }
}

/**
 * @brief Обрабатывает одно значение X: расчёт Q, контроль, запись в массив
 * @param x Показание датчика, %
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param q_array Массив накопления значений Q
 * @param q_count Указатель на счётчик фактического количества элементов массива
 * @param max_q Ёмкость массива q_array
 * @param alarm_count Указатель на счётчик тревог
 */
void handle_record(double x, double lcl, double ucl, int verbose, double* q_array, int* q_count, int max_q, int* alarm_count)
{
    double q = 0.0;
    ReturnCode rc;
    ProcessState state = STATE_NORMAL;

    rc = evaluate_x(x, &q);
    if (rc == RC_OK)
    {
        state = check_state(q, lcl, ucl);

        if (*q_count < max_q)
        {
            q_array[*q_count] = q;
            (*q_count)++;
        }
        else
        {
            printf("Предупреждение: массив Q переполнен, последующие значения не будут в него внесены\n");
        }

        if (state != STATE_NORMAL)
            (*alarm_count)++;
    }

    print_record(rc, x, q, state, lcl, ucl, verbose);
}

/**
 * @brief Печатает результат обработки одного значения X
 * @param rc Код возврата evaluate_x (RC_OK / RC_RANGE / RC_LOG_DOM)
 * @param x Показание датчика, %
 * @param q Вычисленное значение Q (имеет смысл только при rc == RC_OK)
 * @param state Состояние процесса (имеет смысл только при rc == RC_OK)
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 */
void print_record(ReturnCode rc, double x, double q, ProcessState state,double lcl, double ucl, int verbose)
{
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

    if (verbose)
    {
        printf("X = %.2f  Q = %.2f  %s (LCL=%.2f, UCL=%.2f)\n",
            x, q, state_to_string(state), lcl, ucl);
    }
    else if (state != STATE_NORMAL)
    {
        printf("%s: X = %.2f  Q = %.2f (LCL=%.2f, UCL=%.2f)\n",
            state_to_string(state), x, q, lcl, ucl);
    }
}

/**
 * @brief Обрабатывает поток: читает токены, проверяет формат, вызывает handle_record
 * @param in Входной поток (файл или stdin)
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param from_keyboard 1 — ввод с клавиатуры, 0 — чтение из файла
 * @param q_array Массив накопления значений Q
 * @param q_count Указатель на счётчик фактического количества элементов массива
 * @param max_q Ёмкость массива q_array
 * @param alarm_count Указатель на счётчик тревог
 */
void process_stream(FILE* in, int verbose, double lcl, double ucl,int from_keyboard, double* q_array, int* q_count,int max_q, int* alarm_count)
{
    double x;
    char token[16];
    char tail;
    int count = 0;
    int res;

    if (from_keyboard)
        printf("\nВводите числа через запятую (например 6,32). Для завершения введите stop.\n\n");
    else
        printf("----------------------------------------\n");

    while ((res = fscanf(in, "%15s", token)) == 1)
    {
        int n = 0;
        sscanf(token, "stop%n", &n);
        if (from_keyboard && n == 4)
        {
            printf("Ввод с клавиатуры завершён.\n");
            break;
        }

        if (sscanf(token, "%lf%c", &x, &tail) != 1)
        {
            printf("Ошибка: неверный формат '%s'. Введите число через запятую%s.\n",token, from_keyboard ? " или stop" : "");
            continue;
        }

        count++;
        handle_record(x, lcl, ucl, verbose, q_array, q_count, max_q, alarm_count);
    }

    if (from_keyboard)
    {
        if (count > 0)
            printf("Обработано записей: %d\n", count);
        else
            printf("Числа не введены\n");
    }
    else if (count == 0)
    {
        printf("Предупреждение: не прочитано ни одной записи\n");
    }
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
        printf("Нужно ввести число. %s не изменён (остался %.2f).\n", name, *bound);
    }
    else
    {
        *bound = temp_val;
        printf("Новый %s = %.2f\n", name, *bound);
    }
}