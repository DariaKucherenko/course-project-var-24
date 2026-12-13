#include "process.h"
#include <math.h>

ReturnCode check_x_range(double x)
{
    if (x < X_MIN || x > X_MAX)
        return RC_RANGE;
    return RC_OK;
}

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

ProcessState check_state(double q, double lcl, double ucl)
{
    if (q < lcl || q > ucl)
        return STATE_ALARM;
    return STATE_NORMAL;
}