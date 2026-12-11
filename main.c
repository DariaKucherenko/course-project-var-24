#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include "process.h"

/* переменные для статистики */
double stat_sum = 0.0;  //сумма всех значений
double stat_min = 0.0;  //минимальное значение массива
double stat_max = 0.0;  //максимальное значение массива
int    stat_count = 0;  //сколько значений обработано
int    stat_alarms = 0; //сколько тревог обработано

/**
 * @brief (краткое описание) функция обнуляет статистику
 * функция нужна для обнуления статистика перед вводом с клавиатуры и обработкой файла
 * выносится в отдельную функцию, что бы дважды не прописывать обнуление в case 2 и case 4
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
 * @brief (краткое описание) добавляет одно Q в статистику
 * @param (параметр функции) q Значение Q
 * @param (параметр функции) state Состояние (STATE_NORMAL / STATE_ALARM)
 */
void stats_add(double q, int state)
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
 * @brief (краткое описание) Печатает статистику
 */
void stats_print(void)
{
    if (stat_count == 0)
    {
        printf("Статистика: нет данных.\n\n");
        return;
    }
    printf("*/*/*/*/ Статистика \*\*\*\* \n");
    printf("Обработано Q : %d\n", stat_count);
    printf("Среднее Q    : %.2f\n", stat_sum / stat_count);
    printf("Минимум Q    : %.2f\n", stat_min);
    printf("Максимум Q   : %.2f\n", stat_max);
    printf("Тревог       : %d\n\n", stat_alarms);
}

/**
 * @brief (краткое описание) превращает введенные значения Х в число
 * @param (параметр функции) s  - входная строка
 * @return (возвращаемое значение) число double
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
 * @brief (краткое описание) читает файл и обрабатывает все значения
 * @param (параметр функции) in  - файловый поток
 * @param (параметр функции) verbose 1 — подробно, 0 — только тревоги
 * @param (параметр функции) lcl  - текущий порог LCL
 */
void process_stream(FILE* in, int verbose, double lcl)
{
    char line[256];
    double x, q;
    int rc, state;
    int count = 0;
    int line_no = 0;
    //fscanf с %lf не понимает запятую в русской локали поэтому fgets
    while (fgets(line, sizeof(line), in) != NULL)
    {
        line_no++;
        //пропуск пустых строк
        if (line[0] == '\n' || line[0] == '\0')
            continue;
        //проверка является ли полученное значение числом
        if (!((line[0] >= '0' && line[0] <= '9') || line[0] == '-' || line[0] == '+' || line[0] == '.' || line[0] == ','))
        {
            fprintf(stderr, "Строка %d: не число, пропущено\n", line_no);
            continue;
        }
        //вызов функции превращающей полученое значение в число и функции двойной обертки
        x = parse_number(line);
        count++;
        rc = process_single_x(x, &q);
        //обработка ошибок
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
        //определяет состояние и добавляет в статистику
        state = check_state(q, lcl);
        stats_add(q, state);
        //выбор режима отображения - подробно/кратко
        if (verbose)
        {
            printf("X = %.2f  Q = %.2f  %s (LCL=%.2f)\n",
                x, q, state == STATE_NORMAL ? "НОРМА" : "ТРЕВОГА", lcl);
        }
        else if (state == STATE_ALARM)
        {
            printf("ТРЕВОГА: X = %.2f  Q = %.2f (LCL=%.2f)\n", x, q, lcl);
        }
    }
    //если файл пустой
    if (count == 0)
        fprintf(stderr, "Предупреждение: не прочитано ни одной записи\n");
    printf("\n");
}

/**
 * @brief (краткое описание) функция ввод чисел с клавиатуры до команды stop
 * @param (параметр функции) verbose 1 — подробно, 0 — только тревоги
 * @param (параметр функции) lcl  - текущий порог LCL
 * создается отдельная функция так как разная причина остановки обработки потока данных
 */
void input_from_keyboard(int verbose, double lcl)
{
    char line[256];
    double x, q;
    int rc, state;

    printf("\nВводите числа через запятую (например 6,32).\n");
    printf("Для остановки введите stop и нажмите Enter.\n\n");

    //единица в скобках говорит о том что цикл выполняется пока не попросят выйти, нет крайней точки ввода значений кроме решения пользователя
    while (1)
    {
        printf("X = ");
        if (fgets(line, sizeof(line), stdin) == NULL)
            break;
        //если строка начинается с stop выходим с цикла (число-длина слова)
        if (strncmp(line, "stop", 4) == 0)
        {
            printf("Ввод с клавиатуры завершён.\n");
            break;
        }
        // проверка на пустую строку, потом на то является ли числом , потом диапозоны и расчет по формулам, вывод ошибки
        if (line[0] == '\n' || line[0] == '\0')
            continue;

        if (!((line[0] >= '0' && line[0] <= '9') || line[0] == '-' || line[0] == '+' || line[0] == '.' || line[0] == ','))
        {
            fprintf(stderr, "Это не число. Введите число или stop.\n");
            continue;
        }

        x = parse_number(line);
        rc = process_single_x(x, &q);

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

        state = check_state(q, lcl);
        stats_add(q, state);

        if (verbose)
        {
            printf("X = %.2f  Q = %.2f  %s (LCL=%.2f)\n",
                x, q, state == STATE_NORMAL ? "НОРМА" : "ТРЕВОГА", lcl);
        }
        else if (state == STATE_ALARM)
        {
            printf("ТРЕВОГА: X = %.2f  Q = %.2f (LCL=%.2f)\n", x, q, lcl);
        }
    }

    printf("\nВыберите пункт меню.\n");
}

/**
 * @brief (краткое описание) печатает меню
 */
void print_menu(void)
{
    printf("\n===== МЕНЮ =====\n");
    printf("1. Настроить LCL\n");
    printf("2. Ввод с клавиатуры\n");
    printf("3. Переключить режим (подробный/краткий)\n");
    printf("4. Обработать файл\n");
    printf("5. Показать статистику\n");
    printf("0. Выход\n");
}

/**
 * @brief (краткое описание) основная часть
 * @param (параметр функции) argc  - количество аргументов
 * @param (параметр функции) argv  - аргументы
 * @return (возвращаемое значение) 0 при успехе
 */
int main(int argc, char* argv[])
{
    char filename[256] = "control.txt";
    int verbose = 1;  //режим подробный/краткий
    int choice; // выбор пункта меню
    int running = 1;  //флаг цикла меню 1-работаем 0-выходим
    double lcl = LCL;
    FILE* fp;
    int i;

    setlocale(LC_ALL, ".UTF8");

    /* если имя файла передано аргументом — копируем его вручную */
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

    printf("Мониторинг кислорода. LCL = %.2f, X в [%.1f; %.1f]\n",
        lcl, X_MIN, X_MAX);

    print_menu();

    //цикл выбора пункта меню повторяется пока не станет 0
    while (running)
    {
        printf("\nВыбор: ");
        if (scanf("%d", &choice) != 1)
        {
            while (getchar() != '\n');
            fprintf(stderr, "Нужно ввести число\n");
            continue;
        }
        //кейс выбора пункта меню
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
            input_from_keyboard(verbose, lcl);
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
            printf("Чтение из %s (LCL = %.2f)\n", filename, lcl);
            process_stream(fp, verbose, lcl);
            fclose(fp);
            break;

        case 5:
            stats_print();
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