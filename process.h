#ifndef PROCESS_H
#define PROCESS_H

#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>

/** @brief LCL по умолчанию (нижняя граница контроля) */
#define LCL      35.00

/** @brief UCL по умолчанию (верхняя граница контроля) */
#define UCL      80.00

/** @brief Минимальное показание датчика X */
#define X_MIN     0.0

/** @brief Максимальное показание датчика X */
#define X_MAX    21.0

/** @brief Граница 1-й и 2-й формул */
#define X_BREAK1  2.0

/** @brief Граница 2-й и 3-й формул */
#define X_BREAK2  8.0

/**
 * @brief Коды возврата функций обработки
 */
typedef enum {
    RC_OK = 0,      /** Успех */
    RC_RANGE = 1,   /** X вне диапазона [X_MIN; X_MAX] */
    RC_LOG_DOM = 2  /** X <= 0, логарифм не определён */
} ReturnCode;

/**
 * @brief Состояние процесса
 */
typedef enum {
    STATE_NORMAL = 0, /**< НОРМА */
    STATE_ALARM = 1   /**< ТРЕВОГА */
} ProcessState;

/**
 * @brief Структура для хранения потоковой статистики по показателю Q
 */
typedef struct {
    double sum;
    double min;
    double max;
    int count;
    int alarms;
} Stats;

/**
 * @brief Проверяет корректность X и вычисляет приведённый показатель Q
 * @param x Показание датчика, %
 * @param q Указатель для записи вычисленного значения Q
 * @return RC_OK при успехе, RC_RANGE или RC_LOG_DOM при ошибке
 */
ReturnCode evaluate_x(double x, double* q);

/**
 * @brief Определяет состояние процесса по Q, нижней и верхней границам
 * @param q Значение Q
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @return STATE_NORMAL если lcl <= Q <= ucl, иначе STATE_ALARM
 */
ProcessState check_state(double q, double lcl, double ucl);

/**
 * @brief Возвращает текстовое представление состояния процесса
 * @param state Состояние процесса (ProcessState)
 * @return Строка "НОРМА" или "ТРЕВОГА"
 */
const char* state_to_string(ProcessState state);

/* Потоковая статистика  */

/**
 * @brief Обнуляет накопленную статистику
 * @param st Указатель на структуру статистики
 */
void stats_reset(Stats* st);

/**
 * @brief Добавляет одно значение Q в статистику
 * @param st Указатель на структуру статистики
 * @param q Значение Q
 * @param state Состояние процесса (ProcessState)
 */
void stats_add(Stats* st, double q, ProcessState state);

/**
 * @brief Печатает накопленную статистику
 * @param st Указатель на структуру статистики (только чтение)
 */
void stats_print(const Stats* st);

/*  Ввод и потоковая обработка  */

/**
 * @brief Очищает входной буфер stdin до символа новой строки
 */
void clear_input_line(void);

/**
 * @brief Проверяет токен как число с поддержкой точки и запятой и без лишних символов в конце
 * @param token Входная строка-токен
 * @param out Указатель для записи числа
 * @return 1 при корректном числе, 0 при ошибке
 */
int parse_token_double(const char* token, double* out);


/**
 * @brief Обрабатывает одно значение X: расчёт Q, контроль, статистика и вывод
 * @param x Показание датчика, %
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param st Указатель на структуру статистики
 */
void handle_record(double x, double lcl, double ucl, int verbose, Stats* st);

/**
 * @brief Обрабатывает поток: читает значения, считает Q, контролирует границы, выводит результат
 * @param in Входной поток (файл или stdin)
 * @param verbose 1 — подробный вывод, 0 — только тревоги
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @param from_keyboard 1 — ввод с клавиатуры, 0 — чтение из файла
 * @param st Указатель на структуру статистики
 */
void process_stream(FILE* in, int verbose, double lcl, double ucl, int from_keyboard, Stats* st);

/**
 * @brief Настраивает границу контроля (LCL или UCL) через меню
 * @param name Название границы ("LCL" или "UCL")
 * @param bound Указатель на изменяемую границу
 */
 void configure_bound(const char* name, double* bound);

#endif