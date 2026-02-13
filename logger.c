#define _POSIX_C_SOURCE 200809L
#include "logger.h"
#include <stdio.h>
#include <time.h>

static FILE *fp = NULL;

static void timestamp(char *buf, size_t len)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", tm);
}

void log_init(void)
{
    fp = fopen(LOG_FILE, "a");
    if (!fp) { perror("log_init"); return; }
    char ts[32];
    timestamp(ts, sizeof(ts));
    fprintf(fp, "\n---session started %s ----\n", ts);
    fflush(fp);
}

void log_entry(const char *method, const char *expr, const Reply *rep)
{
    if (!fp) return;
    char ts[32];
    timestamp(ts, sizeof(ts));
    if (rep->error)
        fprintf(fp, "[%s] [%-6s] %-28s => %s\n",
                ts, method, expr, rep->message);
    else
        fprintf(fp, "[%s] [%-6s] %-28s => %.10g\n",
                ts, method, expr, rep->result);
    fflush(fp);
}

void log_close(void)
{
    if (!fp) return;
    char ts[32];
    timestamp(ts, sizeof(ts));
    fprintf(fp, "---session endes   %s --\n", ts);
    fclose(fp);
    fp = NULL;
}
