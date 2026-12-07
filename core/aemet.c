#include "aemet.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Tabla de feeds de provincia de AEMET (leida de www.aemet.es/es/rss_info/avisos,
// 7-dic-2026). En Baleares y Canarias no hay feed de provincia sino de isla:
// esas filas llevan el grupo y las coordenadas de la isla para elegir la cercana.
typedef struct { int code; const char *names; const char *group; float lat, lon; } prov_t;

static void scopy(char *dst, size_t size, const char *src)
{
    size_t n = strlen(src);
    if (n >= size) n = size - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}
static const prov_t PROV[] = {
    {6104, "almeria", NULL, 0, 0}, {6111, "cadiz", NULL, 0, 0}, {6114, "cordoba", NULL, 0, 0}, {6118, "granada", NULL, 0, 0},
    {6121, "huelva", NULL, 0, 0}, {6123, "jaen", NULL, 0, 0}, {6129, "malaga", NULL, 0, 0}, {6141, "sevilla", NULL, 0, 0},
    {6222, "huesca", NULL, 0, 0}, {6244, "teruel", NULL, 0, 0}, {6250, "zaragoza", NULL, 0, 0},
    {6333, "asturias|principado de asturias", NULL, 0, 0},
    {6453, "", "baleares", 38.91f, 1.43f},   // Ibiza y Formentera
    {6454, "", "baleares", 39.57f, 2.65f},   // Mallorca
    {6455, "", "baleares", 39.89f, 4.26f},   // Menorca
    {6592, "", "palmas", 28.50f, -13.86f},   // Fuerteventura
    {6590, "", "palmas", 28.10f, -15.41f},   // Gran Canaria
    {6591, "", "palmas", 28.96f, -13.55f},   // Lanzarote
    {6595, "", "tenerife", 27.81f, -17.92f}, // El Hierro
    {6594, "", "tenerife", 28.09f, -17.11f}, // La Gomera
    {6593, "", "tenerife", 28.68f, -17.76f}, // La Palma
    {6596, "", "tenerife", 28.47f, -16.25f}, // Tenerife
    {6639, "cantabria", NULL, 0, 0},
    {6802, "albacete", NULL, 0, 0}, {6813, "ciudad real", NULL, 0, 0}, {6816, "cuenca", NULL, 0, 0}, {6819, "guadalajara", NULL, 0, 0}, {6845, "toledo", NULL, 0, 0},
    {6705, "avila", NULL, 0, 0}, {6709, "burgos", NULL, 0, 0}, {6724, "leon", NULL, 0, 0}, {6734, "palencia", NULL, 0, 0}, {6737, "salamanca", NULL, 0, 0},
    {6740, "segovia", NULL, 0, 0}, {6742, "soria", NULL, 0, 0}, {6747, "valladolid", NULL, 0, 0}, {6749, "zamora", NULL, 0, 0},
    {6908, "barcelona", NULL, 0, 0}, {6917, "girona|gerona", NULL, 0, 0}, {6925, "lleida|lerida", NULL, 0, 0}, {6943, "tarragona", NULL, 0, 0},
    {7851, "ceuta", NULL, 0, 0}, {7952, "melilla", NULL, 0, 0},
    {7228, "madrid", NULL, 0, 0}, {7431, "navarra|nafarroa", NULL, 0, 0},
    {7703, "alicante|alacant", NULL, 0, 0}, {7712, "castellon|castello", NULL, 0, 0}, {7746, "valencia", NULL, 0, 0},
    {7006, "badajoz", NULL, 0, 0}, {7010, "caceres", NULL, 0, 0},
    {7115, "a coruna|la coruna|coruna", NULL, 0, 0}, {7127, "lugo", NULL, 0, 0}, {7132, "ourense|orense", NULL, 0, 0}, {7136, "pontevedra", NULL, 0, 0},
    {7501, "araba|alava", NULL, 0, 0}, {7548, "bizkaia|vizcaya", NULL, 0, 0}, {7520, "gipuzkoa|guipuzcoa", NULL, 0, 0},
    {7330, "murcia|region de murcia", NULL, 0, 0}, {7626, "la rioja|rioja", NULL, 0, 0},
};
#define NPROV (int)(sizeof(PROV) / sizeof(PROV[0]))

void aemet_ascii(char *dst, size_t size, const char *s, size_t n)
{
    // Pares UTF-8 de 2 bytes (C3 xx) -> letra sin tilde
    static const char *from = "\xA1\xA9\xAD\xB3\xBA\xB1\x81\x89\x8D\x93\x9A\x91\xBC\x9C\xA0\xA8\xB2\xA7\x87\xA4\xAF\xB6\xBB";
    static const char *to   = "aeiounAEIOUNuUaeocCaiou";
    size_t j = 0;
    for (size_t i = 0; i < n && s[i] && j + 1 < size; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == 0xC3 && i + 1 < n) {
            const char *p = strchr(from, s[i + 1]);
            dst[j++] = p ? to[p - from] : '?';
            i++;
        } else if (c == 0xC2 && i + 1 < n) {         // nbsp, ordinales...
            i++;
            dst[j++] = ' ';
        } else if (c >= 0x80) {
            // otro caracter multibyte: se salta entero
            while (i + 1 < n && ((unsigned char)s[i + 1] & 0xC0) == 0x80) i++;
        } else {
            dst[j++] = (char)c;
        }
    }
    dst[j] = 0;
}

// minusculas, sin tildes, sin prefijos administrativos
static void norm(char *out, size_t size, const char *in)
{
    char a[96];
    aemet_ascii(a, sizeof(a), in ? in : "", strlen(in ? in : ""));
    for (char *p = a; *p; p++) *p = (char)tolower((unsigned char)*p);
    static const char *pre[] = {"provincia de las ", "provincia de la ", "provincia de ", "province of ",
                                "ciudad autonoma de ", "comunidad autonoma de la ", "comunidad autonoma de ",
                                "comunidad foral de ", "region de "};
    const char *s = a;
    for (size_t k = 0; k < sizeof(pre) / sizeof(pre[0]); k++)
        if (!strncmp(s, pre[k], strlen(pre[k]))) { s += strlen(pre[k]); break; }
    scopy(out, size, s);
}

static bool name_match(const char *names, const char *n)
{
    if (!names[0] || !n[0]) return false;
    char buf[64];
    scopy(buf, sizeof(buf), names);
    for (char *tok = strtok(buf, "|"); tok; tok = strtok(NULL, "|"))
        if (!strcmp(tok, n)) return true;
    return false;
}

static int nearest_in_group(const char *group, double lat, double lon)
{
    int best = 0;
    double bd = 1e9;
    for (int i = 0; i < NPROV; i++) {
        if (!PROV[i].group || strcmp(PROV[i].group, group)) continue;
        const double d = (PROV[i].lat - lat) * (PROV[i].lat - lat) + (PROV[i].lon - lon) * (PROV[i].lon - lon);
        if (d < bd) { bd = d; best = PROV[i].code; }
    }
    return best;
}

int aemet_code_for(const char *cc, const char *admin1, const char *admin2, double lat, double lon)
{
    if (!cc || strcmp(cc, "ES")) return 0;
    char n2[64], n1[64];
    norm(n2, sizeof(n2), admin2);
    norm(n1, sizeof(n1), admin1);
    // Islas: AEMET publica por isla, se coge la mas cercana a la ciudad
    if (strstr(n2, "baleares") || strstr(n2, "balears") || strstr(n1, "baleares")) return nearest_in_group("baleares", lat, lon);
    if (strstr(n2, "palmas")) return nearest_in_group("palmas", lat, lon);
    if (strstr(n2, "tenerife")) return nearest_in_group("tenerife", lat, lon);
    if (strstr(n1, "canarias")) {
        const int a = nearest_in_group("palmas", lat, lon), b = nearest_in_group("tenerife", lat, lon);
        return lon > -15.0 ? a : b;    // aproximado: provincia oriental u occidental
    }
    for (int i = 0; i < NPROV; i++) if (name_match(PROV[i].names, n2)) return PROV[i].code;
    for (int i = 0; i < NPROV; i++) if (name_match(PROV[i].names, n1)) return PROV[i].code;   // uniprovinciales
    return 0;
}

void aemet_url(char *out, size_t size, int code)
{
    snprintf(out, size, "https://www.aemet.es/documentos_d/eltiempo/prediccion/avisos/rss/CAP_AFAP%d_RSS.xml", code);
}

// Contenido de la siguiente <tag>...</tag> a partir de p (sin pasar de end)
static const char *tag(const char *p, const char *end, const char *name, size_t *len)
{
    char open[24], close[24];
    snprintf(open, sizeof(open), "<%s>", name);
    snprintf(close, sizeof(close), "</%s>", name);
    const char *a = strstr(p, open);
    if (!a || a >= end) return NULL;
    a += strlen(open);
    const char *b = strstr(a, close);
    if (!b || b > end) return NULL;
    *len = (size_t)(b - a);
    return a;
}

// "08:00 07-12-2026" -> 202612070800. Busca la n-esima fecha (0 o 1) del texto.
static long long stamp(const char *s, size_t n, int which)
{
    for (size_t i = 0; i + 16 <= n; i++) {
        int hh, mm, d, m, y;
        if (isdigit((unsigned char)s[i]) && s[i + 2] == ':' &&
            sscanf(s + i, "%2d:%2d %2d-%2d-%4d", &hh, &mm, &d, &m, &y) == 5) {
            if (which-- == 0) return (((y * 100LL + m) * 100 + d) * 100 + hh) * 100 + mm;
            i += 15;
        }
    }
    return 0;
}

int aemet_parse(const char *xml, size_t len, long long now, aemet_alert_t *out, int max)
{
    int n = 0;
    const char *end = xml + len;
    const char *p = strstr(xml, "<item>");
    while (p && p < end && n < max) {
        const char *ie = strstr(p, "</item>");
        if (!ie || ie > end) break;
        size_t tl, dl;
        const char *t = tag(p, ie, "title", &tl);
        const char *d = tag(p, ie, "description", &dl);
        char title[160];
        if (t) aemet_ascii(title, sizeof(title), t, tl);
        // "Aviso. Nivel amarillo. Lluvias. Litoral sur de Alicante"
        if (t && !strncmp(title, "Aviso. Nivel ", 13)) {
            aemet_alert_t a;
            memset(&a, 0, sizeof(a));
            char lvl[16] = "";
            char *f1 = title + 13, *dot1 = strstr(f1, ". ");
            if (dot1) {
                *dot1 = 0;
                scopy(lvl, sizeof(lvl), f1);
                char *f2 = dot1 + 2, *dot2 = strstr(f2, ". ");
                if (dot2) {
                    *dot2 = 0;
                    scopy(a.phen, sizeof(a.phen), f2);
                    scopy(a.zone, sizeof(a.zone), dot2 + 2);
                } else {
                    scopy(a.phen, sizeof(a.phen), f2);
                }
            }
            a.level = !strcmp(lvl, "rojo") ? 3 : !strcmp(lvl, "naranja") ? 2 : 1;
            if (d) { a.start = stamp(d, dl, 0); a.end = stamp(d, dl, 1); }
            bool keep = !(now && a.end && a.end < now);
            // mismo fenomeno, nivel y zona (p. ej. lluvia en 1 h y en 12 h): uno solo
            for (int k = 0; keep && k < n; k++) {
                if (out[k].level == a.level && !strcmp(out[k].phen, a.phen) && !strcmp(out[k].zone, a.zone)) {
                    if (a.start && (!out[k].start || a.start < out[k].start)) out[k].start = a.start;
                    if (a.end > out[k].end) out[k].end = a.end;
                    keep = false;
                }
            }
            if (keep) out[n++] = a;
        }
        p = strstr(ie, "<item>");
    }
    // Los mas graves primero
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (out[j].level > out[i].level) { aemet_alert_t x = out[i]; out[i] = out[j]; out[j] = x; }
    return n;
}

const char *aemet_phen_en(const char *es)
{
    static const struct { const char *es, *en; } M[] = {
        {"Lluvias", "Rain"}, {"Tormentas", "Storms"}, {"Vientos", "Wind"}, {"Viento", "Wind"},
        {"Nevadas", "Snow"}, {"Nieve", "Snow"}, {"Costeros", "Coastal"}, {"Fenomenos costeros", "Coastal"},
        {"Temperaturas maximas", "High temperatures"}, {"Temperaturas minimas", "Low temperatures"},
        {"Nieblas", "Fog"}, {"Niebla", "Fog"}, {"Polvo en suspension", "Dust"}, {"Aludes", "Avalanches"},
        {"Galernas", "Squalls"}, {"Rissagues", "Rissaga"}, {"Deshielos", "Thaw"},
    };
    for (size_t i = 0; i < sizeof(M) / sizeof(M[0]); i++) if (!strcmp(es, M[i].es)) return M[i].en;
    return es;
}
