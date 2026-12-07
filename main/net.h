#pragma once
#include <stdbool.h>
#include "settings.h"
// WiFi en modo estacion con los ajustes del usuario + hora por SNTP.
void net_start(const settings_t *s);
void net_apply(const settings_t *s);      // si cambian red o clave, reconecta
bool net_has_ip(void);
bool net_time_ok(void);                   // hora sincronizada
