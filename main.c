#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include "process.h"

/* статистика */
double stat_sum = 0.0;
double stat_min = 0.0;
double stat_max = 0.0;
int    stat_count = 0;
int    stat_alarms = 0;

/**
 * @brief обнуляет накопленную статистику
 */
void stats_reset(void)
{
    stat_sum = 0.0;
    stat_min = 0.0;
    stat_max = 0.0;
    stat_count = 0;
    stat_alarms = 0;
}

/**
 * @brief добавляет одно значение Q в статистику
 * @param q Значение Q
 * @param state состояние процесса (ProcessState)
 */
void stats_add(double q, ProcessState state)
{
    if (stat_count == 0)
    {
        stat_min = q;
        stat_max = q;
    }
    else
    {
        if (q < stat_min) stat_min = q;
        if (q > stat_max) stat_max = q;
    }
    stat_sum += q;
    if (state == STATE_ALARM)
        stat_alarms++;
    stat_count++;
}

/**
 * @brief печатает накопленную статистику
 */
void stats_print(void)
{
    if (stat_count == 0)
    {
        printf("Статистика: нет данных.\n\n");
        return;
    }
    printf("--- Статистика ---\n");
    printf("Обработано Q : %d\n", stat_count);
    printf("Среднее Q    : %.2f\n", stat_sum / stat_count);
    printf("Минимум Q    : %.2f\n", stat_min);
    printf("Максимум Q   : %.2f\n", stat_max);
    printf("Тревог       : %d\n\n", stat_alarms);
}

/**
 * @brief преобразует строку в число, заменяя запятую на точку
 *
 * нужна, потому что atof в локали.UTF8 не понимает запятую
 * @param s входная строка
 * @return число типа double
 */
double parse_number(const char* s)
{
    char buf[64];
    int i = 0;
    while (s[i] != '\0' && i < 63)
    {
        buf[i] = s[i];
        i++;
    }
    buf[i] = '\0';
    return atof(buf);
}

/**
 * @brief обрабатывает поток: читает строки, считает Q, контролирует, выводит
 *
 * Одна функция и для файла, и для stdin. Если from_keyboard == 1,
 * строки "stop" и пустые строки завершают/пропускаются, и печатается
 * приглашение "X = ". Если 0 — обычное чтение файла
 *
 * @param in входной поток (файл или stdin)
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param lcl текущая нижняя граница LCL
 * @param ucl текущая верхняя граница UCL
 * @param from_keyboard 1 — ввод с клавиатуры, 0 — файл
 */
void process_stream(FILE* in, int verbose, double lcl, double ucl, int from_keyboard)
{
    char line[256];
    double x, q;
    ReturnCode rc;
    ProcessState state;
    int count = 0;
    int line_no = 0;

    if (from_keyboard)
    {
        printf("\nВводите числа через запятую (например 6,32).\n");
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

        if (line[0] == '\n' || line[0] == '\0')
            continue;

        if (!((line[0] >= '0' && line[0] <= '9') || line[0] == '-' || line[0] == '+' || line[0] == '.' || line[0] == ','))
        {
            if (from_keyboard)
                fprintf(stderr, "Это не число. Введите число или stop.\n");
            else
                fprintf(stderr, "Строка %d: не число, пропущено\n", line_no);
            continue;
        }

        x = parse_number(line);
        count++;

        rc = check_x_range(x);
        if (rc == RC_RANGE)
        {
            fprintf(stderr, "X = %.2f — ошибка: вне диапазона [%.1f; %.1f]\n",
                x, X_MIN, X_MAX);
            continue;
        }

        rc = convert_x_to_q(x, &q);
        if (rc == RC_LOG_DOM)
        {
            fprintf(stderr, "X = %.2f — ошибка: логарифм не определён\n", x);
            continue;
        }

        state = check_state(q, lcl, ucl);
        stats_add(q, state);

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

/**
 * @brief точка входа
 * @param argc количество аргументов
 * @param argv аргументы
 * @return 0 при успехе
 */
int main(int argc, char* argv[])
{
    char filename[256] = "control.txt";
    int verbose = 1;
    int choice;
    int running = 1;
    double lcl = LCL;
    double ucl = UCL;
    FILE* fp;
    int i;

    setlocale(LC_ALL, ".UTF8");

    if (argc > 1)
    {
        i = 0;
        while (argv[1][i] != '\0' && i < 255)
        {
            filename[i] = argv[1][i];
            i++;
        }
        filename[i] = '\0';
        printf("Имя файла из аргумента: %s\n", filename);
    }

    printf("Мониторинг кислорода. LCL = %.2f, UCL = %.2f, X в [%.1f; %.1f]\n",
        lcl, ucl, X_MIN, X_MAX);

    printf("\n===== МЕНЮ =====\n");
    printf("1. Настроить LCL (нижняя граница)\n");
    printf("2. Ввод значений с клавиатуры\n");
    printf("3. Переключить режим (подробный/краткий)\n");
    printf("4. Обработать файл\n");
    printf("5. Показать статистику\n");
    printf("6. Настроить UCL (верхняя граница)\n");
    printf("0. Выход\n");

    while (running)
    {
        printf("\nВыбор: ");
        if (scanf("%d", &choice) != 1)
        {
            while (getchar() != '\n');
            fprintf(stderr, "Нужно ввести число\n");
            continue;
        }

        switch (choice)
        {
        case 1:
            printf("Текущий LCL = %.2f. Введите новое значение LCL: ", lcl);
            if (scanf("%lf", &lcl) != 1)
            {
                while (getchar() != '\n');
                fprintf(stderr, "Нужно ввести число. LCL не изменён (остался %.2f).\n", lcl);
            }
            else
            {
                printf("Новый LCL = %.2f\n", lcl);
            }
            break;

        case 2:
            stats_reset();
            /* сбрасываем перевод строки после scanf, чтобы fgets не прочитал пустоту */
            while (getchar() != '\n');
            process_stream(stdin, verbose, lcl, ucl, 1);
            break;

        case 3:
            verbose = !verbose;
            printf("Режим: %s\n", verbose ? "подробный" : "краткий");
            break;

        case 4:
            stats_reset();
            fp = fopen(filename, "r");
            if (fp == NULL)
            {
                fprintf(stderr, "Ошибка: не удалось открыть %s\n", filename);
                break;
            }
            printf("Чтение из %s (LCL = %.2f, UCL = %.2f)\n", filename, lcl, ucl);
            process_stream(fp, verbose, lcl, ucl, 0);
            fclose(fp);
            break;

        case 5:
            stats_print();
            break;

        case 6:
            printf("Текущий UCL = %.2f. Введите новое значение UCL: ", ucl);
            if (scanf("%lf", &ucl) != 1)
            {
                while (getchar() != '\n');
                fprintf(stderr, "Нужно ввести число. UCL не изменён (остался %.2f).\n", ucl);
            }
            else
            {
                printf("Новый UCL = %.2f\n", ucl);
            }
            break;

        case 0:
            running = 0;
            printf("Выход.\n");
            break;

        default:
            fprintf(stderr, "Неверный пункт меню\n");
            break;
        }
    }
    return 0;
}