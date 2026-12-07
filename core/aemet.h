// Avisos OFICIALES de AEMET (Espana): RSS por provincia, sin clave, ~3 KB.
//   https://www.aemet.es/documentos_d/eltiempo/prediccion/avisos/rss/CAP_AFAP<codigo>_RSS.xml
// Reutilizacion permitida citando «Fuente: AEMET» (https://www.aemet.es/es/nota_legal).
// C puro (prueba en sim/test_core.c con sim/fixtures/aemet_*.xml).
#pragma once
#include <stdbool.h>
#include <stddef.h>

#define AEMET_MAX 6

typedef struct {
    int level;              // 1 amarillo, 2 naranja, 3 rojo
    char phen[28];          // fenomeno en ASCII, en espanol ("Lluvias")
    char zone[44];          // "Litoral sur de Alicante"
    long long start, end;   // AAAAMMDDHHMM en hora local de Espana
} aemet_alert_t;

// Codigo del feed (p. ej. 7703 Alicante) a partir de lo que da el geocoding de
// Open-Meteo. 0 si no esta en Espana o no se reconoce la provincia.
int aemet_code_for(const char *country_code, const char *admin1, const char *admin2, double lat, double lon);
void aemet_url(char *out, size_t size, int code);
// Lee el RSS. Descarta los avisos ya terminados (end < now, mismo formato
// AAAAMMDDHHMM; now = 0 no descarta nada) y junta los repetidos. Devuelve cuantos.
int aemet_parse(const char *xml, size_t len, long long now, aemet_alert_t *out, int max);
// Nombre del fenomeno en ingles si se conoce (si no, el original).
const char *aemet_phen_en(const char *es);
// Quita tildes y enies de un texto UTF-8 (las fuentes de la placa son ASCII).
void aemet_ascii(char *dst, size_t size, const char *src, size_t n);
