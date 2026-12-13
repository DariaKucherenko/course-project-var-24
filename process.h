#ifndef PROCESS_H
#define PROCESS_H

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
    RC_OK = 0,      /**< Успех */
    RC_RANGE = 1,   /**< X вне диапазона */
    RC_LOG_DOM = 2  /**< X <= 0, логарифм не определён */
} ReturnCode;

/**
 * @brief Состояние процесса
 */
typedef enum {
    STATE_NORMAL = 0, /**< НОРМА */
    STATE_ALARM = 1   /**< ТРЕВОГА */
} ProcessState;

/**
 * @brief Проверяет, что показание X лежит в [X_MIN; X_MAX]
 * @param x Показание датчика, %
 * @return RC_OK при успехе, RC_RANGE если X вне диапазона
 */
ReturnCode check_x_range(double x);

/**
 * @brief Считает Q по X и проверяет область определения логарифма
 * @param x Входное значение (должно быть > 0 для логарифма)
 * @param q Указатель для записи Q (не NULL)
 * @return RC_OK при успехе, RC_LOG_DOM если X <= 0
 */
ReturnCode convert_x_to_q(double x, double* q);

/**
 * @brief Определяет состояние по Q, нижней и верхней границам
 * @param q Значение Q
 * @param lcl Текущая нижняя граница LCL
 * @param ucl Текущая верхняя граница UCL
 * @return STATE_NORMAL если lcl <= Q <= ucl, иначе STATE_ALARM
 */
ProcessState check_state(double q, double lcl, double ucl);

#endif