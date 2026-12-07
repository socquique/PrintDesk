#pragma once
#include "settings.h"
// Tiempo de Open-Meteo por HTTPS (sin clave). Llamar cada segundo desde la
// tarea principal: casi siempre vuelve al momento; cada 15 min hace la peticion.
void weather_client_tick(const settings_t *s);
