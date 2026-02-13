#ifndef LOGGER_H
#define LOGGER_H

#include "protocol.h"

void log_init(void);
void log_entry(const char *method, const char *expr, const Reply *rep);
void log_close(void);

#endif
