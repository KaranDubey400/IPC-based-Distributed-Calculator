
#include "calc.h"
#include "add.h"
#include "sub.h"
#include "mul.h"
#include "div.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int calc_evaluate(const char *expr, Reply *rep)
{
    memset(rep, 0, sizeof(*rep));

    if (!expr || !*expr) {
        rep->error = 1;
        snprintf(rep->message, MAX_MSG, "ERROR: empty expression");
        return -1;
    }

    /* skip leading whitespace */
    const char *p = expr;
    while (*p == ' ' || *p == '\t') p++;

    /* parse first operand */
    char *end;
    double a = strtod(p, &end);
    if (end == p) {
        rep->error = 1;
        snprintf(rep->message, MAX_MSG,
                 "ERROR: expected number near '%s'", p);
        return -1;
    }
    p = end;
    while (*p == ' ' || *p == '\t') p++;

    /* parse operator */
    char op = *p++;
    if (op != '+' && op != '-' && op != '*' && op != '/') {
        rep->error = 1;
        snprintf(rep->message, MAX_MSG,
                 "ERROR: unknown operator '%c'", op ? op : '?');
        return -1;
    }
    while (*p == ' ' || *p == '\t') p++;

    /* parse second operand */
    double b = strtod(p, &end);
    if (end == p) {
        rep->error = 1;
        snprintf(rep->message, MAX_MSG, "ERROR: expected second number");
        return -1;
    }

    /* dispatch to the appropriate calculator module */
    switch (op) {
        case '+': calc_add(a, b, rep); break;
        case '-': calc_sub(a, b, rep); break;
        case '*': calc_mul(a, b, rep); break;
        case '/': calc_div(a, b, rep); break;
    }

    return rep->error ? -1 : 0;
}
