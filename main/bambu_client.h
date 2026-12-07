#pragma once
#include "settings.h"
#include "printer.h"
// Cliente MQTT local de la impresora Bambu (mqtts://IP:8883, usuario bblp,
// contrasena = codigo de acceso). Arranca solo cuando hay IP y datos.
void bambu_tick(const settings_t *s);            // llamar cada segundo
void bambu_get_state(printer_state_t *out);      // copia segura del estado
