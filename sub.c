/* sub.c — Subtraction module */

#include "sub.h"
#include <stdio.h>

void calc_sub(double a, double b, Reply *rep)
{
    rep->result = a - b;
    rep->error  = 0;
    snprintf(rep->message, MAX_MSG,
             "%.10g - %.10g = %.10g", a, b, rep->result);
}
