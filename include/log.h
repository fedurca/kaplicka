#ifndef KAPLICKA_LOG_H
#define KAPLICKA_LOG_H

#include <stdbool.h>

void log_init(void);
void log_printf(const char *fmt, ...);
void log_stage(const char *stage);
void log_flush(void);

#endif
