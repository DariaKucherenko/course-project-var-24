#ifndef PROCESS_H
#define PROCESS_H

// раздел констант

/** @brief (краткое описание) LCL по умолчанию (нижняя граница контроля) **/
#define LCL      35.00

/** @brief (краткое описание) минимальное показание датчика X */
#define X_MIN     0.0

/** @brief (краткое описание) максимальное показание датчика X */
#define X_MAX    21.0

/** @brief (краткое описание) граница 1-й и 2-й формул */
#define X_BREAK1  2.0

/** @brief (краткое описание) граница 2-й и 3-й формул */
#define X_BREAK2  8.0

// раздел кодов возврата

/**
 * @brief (краткое описание) коды возврата функций обработки
 */
typedef enum {
    RC_OK = 0,      // успех 
    RC_RANGE = 1,   // Х вне диапозона
    RC_LOG_DOM = 2  // Х<=0, логарифм не определен
} ReturnCode;


/**
 * @brief (краткое описание) коды состояние процесса
 */
typedef enum {
    STATE_NORMAL = 0, // НОРМА
    STATE_ALARM = 1   // ТРЕВОГА
} ProcessState;



// Прототипы функций 

/**
 * @brief (краткое описание)  функция проверяет, что X в диапазоне [X_MIN; X_MAX]
 * @param (параметр функции) x  - показание датчика
 * @return (возвращаемое значение) RC_OK или RC_RANGE
 */
ReturnCode check_x_range(double x);

/**
 * @brief (краткое описание) считает Q по одной из трех формул и проверяет диапозон логарифма
 * @param (параметр функции) x - входное значение
 * @param (параметр функции) q - указатель для записи Q
 * @return (возвращаемое значение) RC_OK или RC_LOG_DOM
 */
ReturnCode convert_x_to_q(double x, double* q);

/**
 * @brief (краткое описание) функция определяет состояние по Q и порогу LCL
 * @param (параметр функции) q - значение Q
 * @param (параметр функции) lcl - текущий порог
 * @return (возвращаемое значение) STATE_NORMAL или STATE_ALARM
 */
ProcessState check_state(double q, double lcl);

/**
 * @brief (краткое описание) функция проверяет попадаение в диапозон допустимых знаений потом применяет convert_x_to_q
 * @param (параметр функции) x - показание датчика
 * @param (параметр функции) q_out - указатель для записи Q
 * @return(возвращаемое значение)  RC_OK, RC_RANGE или RC_LOG_DOM
 */
ReturnCode process_single_x(double x, double* q_out);

#endif