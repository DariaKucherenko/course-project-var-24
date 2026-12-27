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
    STATE_NORMAL = 0,      /**< НОРМА: LCL <= Q <= UCL */
    STATE_ALARM_LOW = 1,   /**< ТРЕВОГА: Q < LCL (ниже нижней границы) */
    STATE_ALARM_HIGH = 2   /**< ТРЕВОГА: Q > UCL (выше верхней границы) */
} ProcessState;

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
 * @return STATE_NORMAL если lcl <= Q <= ucl,
 *         STATE_ALARM_LOW если Q < lcl,
 *         STATE_ALARM_HIGH если Q > ucl
 */
ProcessState check_state(double q, double lcl, double ucl);

/**
 * @brief Возвращает текстовое представление состояния процесса
 * @param state Состояние процесса (ProcessState)
 * @return Строка с описанием состояния и причины тревоги
 */
const char* state_to_string(ProcessState state);

/**
 * @brief Очищает входной буфер stdin до символа новой строки
 */
void clear_input_line(void);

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
void handle_record(double x, double lcl, double ucl, int verbose, double* q_array, int* q_count, int max_q, int* alarm_count);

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
void print_record(ReturnCode rc, double x, double q, ProcessState state, double lcl, double ucl, int verbose);

/**
 * @brief Обрабатывает поток: читает числа, отбрасывает некорректные токены,
 *        для клавиатуры распознаёт команду stop, вызывает handle_record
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
void process_stream(FILE* in, int verbose, double lcl, double ucl, int from_keyboard, double* q_array, int* q_count, int max_q, int* alarm_count);

/**
 * @brief Настраивает границу контроля (LCL или UCL) через меню
 * @param name Название границы ("LCL" или "UCL")
 * @param bound Указатель на изменяемую границу
 */
void configure_bound(const char* name, double* bound);

#endif