/* div.c — Division module */

#include "div.h"
#include <stdio.h>

void calc_div(double a, double b, Reply *rep)
{
    if (b == 0.0) {
        rep->result = 0.0;
        rep->error  = 1;
        snprintf(rep->message, MAX_MSG,
                 "ERROR: Division by zero (%.10g / 0)", a);
        return;
    }
    rep->result = a / b;
    rep->error  = 0;
    snprintf(rep->message, MAX_MSG,
             "%.10g / %.10g = %.10g", a, b, rep->result);
}
