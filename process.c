#include "process.h"
#include <math.h>

// проверка диапозона х от 0 до 21
ReturnCode check_x_range(double x)
{
    if (x < X_MIN || x > X_MAX)
        return RC_RANGE;
    return RC_OK;
}

// подсчет значения q и передача его по адресу через принимаемое х
ReturnCode convert_x_to_q(double x, double* q)
{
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

// сравнивает посчитанное q с LCL
ProcessState check_state(double q, double lcl)
{
    if (q < lcl)
        return STATE_ALARM;
    return STATE_NORMAL;
}

// вызывает две функции: 1- проверка попадания х в диапозон допустммых значений, 2 - расчет q по х
ReturnCode process_single_x(double x, double* q_out)
{
    ReturnCode rc = check_x_range(x);
    if (rc != RC_OK)
        return rc;
    return convert_x_to_q(x, q_out);
}