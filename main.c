#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "process.h"
#include "detail_stats.h"

/**
 * @brief Точка входа в программу мониторинга кислорода
 * @param argc Количество аргументов командной строки
 * @param argv Массив аргументов командной строки
 * @return 0 при успешном завершении
 */
int main(int argc, char* argv[])
{
    const char* filename = "control.txt";
    int verbose = 1;
    int choice;
    int running = 1;
    double lcl = LCL;
    double ucl = UCL;
    FILE* fp;

    double q_array[MAX_Q];
    int q_count = 0;
    int alarm_count = 0;

    setlocale(LC_ALL, ".UTF8");
    setlocale(LC_NUMERIC, "Russian");

    if (argc > 1)
    {
        filename = argv[1];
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
            clear_input_line();
            printf("Нужно ввести число\n");
            continue;
        }

        switch (choice)
        {
        case 1:
            configure_bound("LCL", &lcl);
            break;

        case 2:
            q_count = 0;
            alarm_count = 0;
            process_stream(stdin, verbose, lcl, ucl, 1,
                q_array, &q_count, MAX_Q, &alarm_count);
            break;

        case 3:
            verbose = !verbose;
            printf("Режим: %s\n", verbose ? "подробный" : "краткий");
            break;

        case 4:
            q_count = 0;
            alarm_count = 0;
            fp = fopen(filename, "r");
            if (fp == NULL)
            {
                printf("Ошибка: не удалось открыть %s\n", filename);
                break;
            }
            printf("Чтение из %s (LCL = %.2f, UCL = %.2f)\n", filename, lcl, ucl);
            process_stream(fp, verbose, lcl, ucl, 0,
                q_array, &q_count, MAX_Q, &alarm_count);
            if (fclose(fp) != 0)
                printf("Ошибка закрытия %s\n", filename);
            break;

        case 5:
            print_detail_stats(q_array, q_count, alarm_count);
            break;

        case 6:
            configure_bound("UCL", &ucl);
            break;

        case 0:
            running = 0;
            printf("Выход.\n");
            break;

        default:
            printf("Неверный пункт меню\n");
            break;
        }
    }
    

    return 0;
}