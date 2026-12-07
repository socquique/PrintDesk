#pragma once
#include "settings.h"
// Actualizacion por WiFi desde Ajustes > Red, comprobacion diaria y rollback.
// Llamar despues de ui_init y net_start. live: ajustes vigentes (se leen la red).
void ota_client_start(const settings_t *live);
