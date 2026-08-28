#ifndef KAPLICKA_CONFIG_STORE_H
#define KAPLICKA_CONFIG_STORE_H

#include "kaplicka.h"

void config_set_defaults(kaplicka_config_t *cfg);
kaplicka_config_t *config_get(void);
bool config_load(void);
bool config_save(void);
void config_sync_time(int64_t unix_ts);
int64_t config_now_unix(void);

#endif
