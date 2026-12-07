// Protocolo local de Bambu Lab (MQTT en la LAN): traduce los informes JSON de
// device/<SERIE>/report al estado de la impresora. C puro + cJSON, sin ESP-IDF,
// para probarlo en el ordenador (sim/test_bambu.c).
//
// Fuente del formato: OpenBambuAPI (github.com/Doridian/OpenBambuAPI, mqtt.md).
// La X1 manda el objeto entero; la A1/P1 mandan solo lo que cambia (deltas): por
// eso solo se tocan los campos que vienen en el mensaje.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "printer.h"

// Aplica un informe sobre el estado. Devuelve true si traia datos de "print".
bool bambu_apply_report(printer_state_t *st, const char *json, size_t len);

// Modelo a partir del prefijo del numero de serie ("X1C", "P1S"...; "" si no se sabe).
const char *bambu_model_from_serial(const char *serial);

// Peticion de estado completo (topic device/<SERIE>/request).
#define BAMBU_PUSHALL "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\",\"version\":1,\"push_target\":1}}"
