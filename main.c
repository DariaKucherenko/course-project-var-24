#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifdef _WIN32
#include <windows.h>
#endif

#include <stdio.h>
#include <locale.h>
#include "process.h"

/**
 * @brief Точка входа в программу мониторинга кислорода
 * @param argc Количество аргументов командной строки
 * @param argv Массив аргументов командной строки
 * @return 0 при успешном завершении
 */
int main(int argc, char* argv[])
{
    char filename[256] = "control.txt";
    int verbose = 1;  //режим вывода
    int choice;  //выбранный пункт меню
    int running = 1;  //флаг работы глав цикла
    double lcl = LCL;
    double ucl = UCL;
    double temp_val;  //для записи новой границы ULC/LCL
    Stats stats;
    FILE* fp;

    setlocale(LC_ALL, ".UTF8");

    stats_reset(&stats);

    /*проверяет отправленное argc (сколько слов в консоле), и если больше 1, то берет имя файл из консоли */
    if (argc > 1)
    {
        snprintf(filename, sizeof(filename), "%s", argv[1]);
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

    /* running-флаг работы глав цикла*/
    while (running)
    {
        printf("\nВыбор: ");
        if (scanf("%d", &choice) != 1)
        {
            clear_input_line();
            fprintf(stderr, "Нужно ввести число\n");
            continue;
        }

        switch (choice)
        {
        case 1:
            printf("Текущий LCL = %.2f. ", lcl);
            if (read_double("Введите новое значение LCL: ", &temp_val))
            {
                lcl = temp_val;
                printf("Новый LCL = %.2f\n", lcl);
            }
            else
            {
                fprintf(stderr, "Нужно ввести число. LCL не изменён (остался %.2f).\n", lcl);
            }
            break;

        case 2:
            stats_reset(&stats);
            clear_input_line();
            process_stream(stdin, verbose, lcl, ucl, 1, &stats);
            break;

        case 3:
            verbose = !verbose;
            printf("Режим: %s\n", verbose ? "подробный" : "краткий");
            break;

        case 4:
            stats_reset(&stats);
            fp = fopen(filename, "r");
            if (fp == NULL)
            {
                fprintf(stderr, "Ошибка: не удалось открыть %s\n", filename);
                break;
            }
            printf("Чтение из %s (LCL = %.2f, UCL = %.2f)\n", filename, lcl, ucl);
            process_stream(fp, verbose, lcl, ucl, 0, &stats);
            fclose(fp);
            break;

        case 5:
            stats_print(&stats);
            break;

        case 6:
            printf("Текущий UCL = %.2f. ", ucl);
            if (read_double("Введите новое значение UCL: ", &temp_val))
            {
                ucl = temp_val;
                printf("Новый UCL = %.2f\n", ucl);
            }
            else
            {
                fprintf(stderr, "Нужно ввести число. UCL не изменён (остался %.2f).\n", ucl);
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
