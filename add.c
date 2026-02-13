
#include "add.h"
#include <stdio.h>

// it doesnt return anything, instead it updates the reply structure
//directly to the memory 
void calc_add(double a, double b, Reply *rep)
{
    rep->result = a + b;
    rep->error  = 0;
    snprintf(rep->message, MAX_MSG,
             "%.10g + %.10g = %.10g", a, b, rep->result);
}
