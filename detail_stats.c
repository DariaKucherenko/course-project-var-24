#include "detail_stats.h"
#include <stdio.h>

/**
 * @brief Среднее арифметическое всего массива Q
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Среднее (0.0 при пустом массиве)
 */
double mean_all(const double* q, int n)
{
    if (n == 0)
        return 0.0;

    double sum = 0.0;
    for (int i = 0; i < n; i++)
        sum += q[i];

    return sum / n;
}

/**
 * @brief Минимальное значение Q во всём массиве
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Минимум (0.0 при пустом массиве)
 */
double min_all(const double* q, int n)
{
    if (n == 0)
        return 0.0;

    double min = q[0];
    for (int i = 1; i < n; i++)
        if (q[i] < min) min = q[i];

    return min;
}

/**
 * @brief Максимальное значение Q во всём массиве
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Максимум (0.0 при пустом массиве)
 */
double max_all(const double* q, int n)
{
    if (n == 0)
        return 0.0;

    double max = q[0];
    for (int i = 1; i < n; i++)
        if (q[i] > max) max = q[i];

    return max;
}

/**
 * @brief Среднее арифметическое первой половины массива Q
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Среднее первой половины (0.0 при пустой половине)
 */
double mean_first_half(const double* q, int n)
{
    int half = n / 2;
    if (half == 0)
        return 0.0;

    double sum = 0.0;
    for (int i = 0; i < half; i++)
        sum += q[i];

    return sum / half;
}

/**
 * @brief Среднее арифметическое второй половины массива Q
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Среднее второй половины (0.0 при пустой половине)
 */
double mean_second_half(const double* q, int n)
{
    int half = n / 2;
    if (half == n)
        return 0.0;

    double sum = 0.0;
    for (int i = half; i < n; i++)
        sum += q[i];

    return sum / (n - half);
}

/**
 * @brief Разность средних: первая половина минус вторая половина
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Разность средних половин
 */
double difference_of_means(const double* q, int n)
{
    return mean_first_half(q, n) - mean_second_half(q, n);
}

/**
 * @brief Размах значений Q: max(Q) - min(Q)
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @return Размах (0.0 при пустом массиве)
 */
double range_of_q(const double* q, int n)
{
    if (n == 0)
        return 0.0;

    return max_all(q, n) - min_all(q, n);
}

/**
 * @brief Печатает статистику и подробную статистику по массиву Q
 * @param q Массив значений Q (только чтение)
 * @param n Фактическое количество элементов в массиве
 * @param alarms Количество тревог, зафиксированных при мониторинге
 */
void print_detail_stats(const double* q, int n, int alarms)
{
    if (n == 0)
    {
        printf("Статистика: нет данных.\n\n");
        return;
    }

    printf("--- Статистика ---\n");
    printf("Обработано Q : %d\n", n);
    printf("Среднее Q    : %.2f\n", mean_all(q, n));
    printf("Минимум Q    : %.2f\n", min_all(q, n));
    printf("Максимум Q   : %.2f\n", max_all(q, n));
    printf("Тревог       : %d\n\n", alarms);

    double m1 = mean_first_half(q, n);
    double m2 = mean_second_half(q, n);
    double diff = difference_of_means(q, n);
    double rng = range_of_q(q, n);

    printf("--- Подробная статистика ---\n");
    printf("Среднее первой половины: %.2f\n", m1);
    printf("Среднее второй половины: %.2f\n", m2);
    printf("Разность средних      : %.2f\n", diff);
    printf("Размах (max - min)    : %.2f\n", rng);
}