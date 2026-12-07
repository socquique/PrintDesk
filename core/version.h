// Versiones «A.B.C» del firmware (PROJECT_VER y manifest.json del instalador).
#pragma once
#include <stdbool.h>
#include <stddef.h>

// <0, 0 o >0 como strcmp. Lo que no es numero cuenta como 0 («0.3» == «0.3.0»).
int version_cmp(const char *a, const char *b);

// Lee del manifest.json la version publicada (false si no la hay) y el fichero
// de la imagen OTA (campo "ota", solo app; "" si falta o no es un nombre simple).
// El instalador web usa "builds", la imagen fusionada: no confundirlas.
bool version_parse_manifest(const char *json, char *ver, size_t ver_sz, char *ota, size_t ota_sz);
