// App Ajustes: tres pestanas (Red, Impresora, Pantalla). Red lleva tambien la
// version y la actualizacion del firmware (una cuarta pestana no cabe con la
// fuente retro de 16 px por letra). Los textos se editan
// con un teclado en pantalla; para la WiFi es mas comodo el movil (QR que une
// el movil al punto de acceso PrintDesk-Setup y portal en 192.168.4.1).
#include "ui_internal.h"
#include "i18n.h"
#include <stdio.h>
#include <string.h>

enum { F_SSID = 0, F_WIFI_PASS, F_IP, F_SERIAL, F_CODE, F_CITY, F_COUNT };

typedef struct {
    str_id_t caption;
    size_t off, size;      // campo dentro de settings_t
    bool secret;
} field_def_t;

#define FD(cap, member, sec) {cap, offsetof(settings_t, member), sizeof(((settings_t *)0)->member), sec}
static const field_def_t FIELDS[F_COUNT] = {
    FD(S_WIFI_NAME, ssid, false),
    FD(S_WIFI_PASS, wifi_pass, true),
    FD(S_PRN_IP, printer_ip, false),
    FD(S_PRN_SERIAL, serial, false),
    FD(S_PRN_CODE, access_code, true),
    FD(S_CITY, city, false),
};

#define WIN_X 16
#define WIN_Y 32
#define WIN_W 448
#define WIN_H 436
#define FIELD_W 404
#ifndef PRINTDESK_PHONE_SETUP
#define PRINTDESK_PHONE_SETUP 0
#endif

#define NTABS 3
static lv_obj_t *lay, *tabs[NTABS], *panels[NTABS], *values[F_COUNT];
static lv_obj_t *upd_ver, *upd_status, *upd_fill, *upd_bar, *upd_btn, *upd_btn_label;
static lv_obj_t *theme_btn[2], *lang_btn[2], *saver_btn[3], *bright_btn[4], *auto_btn[4];
static lv_obj_t *editor, *editor_ta, *phone;
static int cur_tab;

static char *field_ptr(settings_t *s, int f) { return (char *)s + FIELDS[f].off; }

static void refresh_values(void)
{
    const settings_t *s = ui_settings();
    for (int f = 0; f < F_COUNT; f++) {
        if (!values[f]) continue;
        const char *v = (const char *)s + FIELDS[f].off;
        if (!v[0]) lv_label_set_text(values[f], tr(S_EMPTY));
        else if (FIELDS[f].secret) lv_label_set_text(values[f], "********");
        else lv_label_set_text(values[f], v);
    }
    for (int i = 0; i < 2; i++) ui_button_set_selected(theme_btn[i], s->theme == i);
    for (int i = 0; i < 2; i++) ui_button_set_selected(lang_btn[i], s->lang == i);
    static const int SAVER[3] = {1, 5, 15};
    (void)SAVER;
    static const int BRIGHT[4] = {25, 50, 75, 100}, AUTO[4] = {0, 5, 10, 20};
    for (int i = 0; i < 4; i++) ui_button_set_selected(bright_btn[i], s->brightness == BRIGHT[i]);
    for (int i = 0; i < 4; i++) ui_button_set_selected(auto_btn[i], s->autoplay_s == AUTO[i]);
}

// ---------------------------------------------------------------- editor
static void close_editor(void)
{
    if (editor) { lv_obj_delete_async(editor); editor = NULL; editor_ta = NULL; }
}

static void on_kb(lv_event_t *e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    const int f = (int)(intptr_t)lv_event_get_user_data(e);
    if (code == LV_EVENT_READY) {
        settings_t s = *ui_settings();
        char *dst = field_ptr(&s, f);
        strncpy(dst, lv_textarea_get_text(editor_ta), FIELDS[f].size - 1);
        dst[FIELDS[f].size - 1] = 0;
        ui_settings_apply(&s);
        refresh_values();
        close_editor();
    } else if (code == LV_EVENT_CANCEL) {
        close_editor();
    }
}

void ui_settings_edit(int f)
{
    if (f < 0) { close_editor(); return; }
    if (f >= F_COUNT || editor) return;
    editor = ui_plain(lay);                       // tapa la ventana de ajustes
    lv_obj_set_size(editor, UI_W, UI_H);
    ui_desk_bg(editor);
    lv_obj_add_flag(editor, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *w = ui_window(editor, 16, 40, 448, 130, tr(FIELDS[f].caption), NULL);
    editor_ta = lv_textarea_create(w);
    lv_obj_set_pos(editor_ta, 14, UI_TITLE_H + 18);
    lv_obj_set_size(editor_ta, FIELD_W + 2, 46);
    lv_textarea_set_one_line(editor_ta, true);
    lv_textarea_set_max_length(editor_ta, (uint32_t)FIELDS[f].size - 1);
    lv_textarea_set_password_mode(editor_ta, FIELDS[f].secret);
    lv_textarea_set_text(editor_ta, field_ptr((settings_t *)ui_settings(), f));
    lv_obj_set_style_text_font(editor_ta, th->font, 0);
    lv_obj_set_style_text_color(editor_ta, th->ink, 0);
    lv_obj_set_style_bg_color(editor_ta, th->paper, 0);
    lv_obj_set_style_border_color(editor_ta, th->ink, 0);
    lv_obj_set_style_border_width(editor_ta, ui_line(), 0);
    lv_obj_set_style_radius(editor_ta, 0, 0);
    lv_obj_set_style_bg_color(editor_ta, th->ink, LV_PART_CURSOR);
    lv_obj_add_state(editor_ta, LV_STATE_FOCUSED);   // cursor visible

    lv_obj_t *kb = lv_keyboard_create(editor);
    lv_obj_set_size(kb, UI_W, 280);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(kb, editor_ta);
    lv_obj_set_style_bg_color(kb, th->win_bg, 0);
    lv_obj_set_style_border_color(kb, th->win_border, 0);
    lv_obj_set_style_border_width(kb, ui_line(), 0);
    lv_obj_set_style_border_side(kb, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_radius(kb, 0, 0);
    lv_obj_set_style_pad_all(kb, 6, 0);
    lv_obj_set_style_pad_gap(kb, 5, 0);
    // Teclas: blancas con borde, invertidas al pulsar. La fuente de las teclas
    // es Montserrat porque trae los simbolos (borrar, OK...); unscii no.
    lv_obj_set_style_bg_color(kb, th->paper, LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(kb, LV_OPA_COVER, LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb, th->ink, LV_PART_ITEMS);
    lv_obj_set_style_border_width(kb, ui_line(), LV_PART_ITEMS);
    lv_obj_set_style_radius(kb, 6, LV_PART_ITEMS);
    lv_obj_set_style_shadow_width(kb, 0, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, th->ink, LV_PART_ITEMS);
    lv_obj_set_style_text_font(kb, &lv_font_montserrat_14, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, th->mono ? th->ink : lv_color_hex(0x5C8FE0), LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_text_color(kb, th->mono ? th->paper : lv_color_white(), LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(kb, th->mono ? th->paper : lv_color_hex(0xD4D4D4), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(kb, th->ink, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_add_event_cb(kb, on_kb, LV_EVENT_ALL, (void *)(intptr_t)f);
}

// ---------------------------------------------------------------- movil
static void on_phone_close(lv_event_t *e) { (void)e; ui_settings_phone(false); }

void ui_settings_phone(bool show)
{
    if (!show) { if (phone) { lv_obj_delete_async(phone); phone = NULL; } return; }
    if (phone) return;
    phone = ui_plain(lay);
    lv_obj_set_size(phone, UI_W, UI_H);
    ui_desk_bg(phone);
    lv_obj_add_flag(phone, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *w = ui_window(phone, 40, 50, 400, 400, tr(S_FROM_PHONE), NULL);
    // Une el movil a la red abierta del aparato. El firmware levanta ese punto
    // de acceso mientras esta ventana esta abierta y sirve el portal.
    lv_obj_t *qr = lv_qrcode_create(w);
    lv_qrcode_set_size(qr, 180);
    lv_qrcode_set_dark_color(qr, lv_color_black());
    lv_qrcode_set_light_color(qr, lv_color_white());
    const char *data = "WIFI:T:nopass;S:PrintDesk-Setup;;";
    lv_qrcode_update(qr, data, (uint32_t)strlen(data));
    lv_obj_set_style_border_color(qr, lv_color_white(), 0);
    lv_obj_set_style_border_width(qr, 8, 0);
    lv_obj_align(qr, LV_ALIGN_TOP_MID, 0, UI_TITLE_H + 12);
    lv_obj_t *l1 = ui_label(w, tr(S_PHONE_STEP1), NULL);
    lv_obj_align(l1, LV_ALIGN_TOP_MID, 0, 248);
    lv_obj_t *l2 = ui_label(w, tr(S_PHONE_STEP2), NULL);
    lv_obj_align(l2, LV_ALIGN_TOP_MID, 0, 274);
    lv_obj_t *b = ui_button(w, tr(S_CLOSE), on_phone_close, NULL);
    lv_obj_align(b, LV_ALIGN_BOTTOM_MID, 0, -16);
}

// ---------------------------------------------------------------- sistema
// El estado vive aqui (no en los objetos) para sobrevivir a un cambio de tema.
static ui_update_cb_t upd_cb;
static char upd_cur[24] = "-", upd_new[24];
static upd_state_t upd_st;
static int upd_pct;

bool app_settings_update_ready(void) { return upd_st == UPD_AVAILABLE; }

#define UPD_BAR_W 300
static void refresh_update(void)
{
    if (!upd_status) return;
    static const str_id_t MSG[] = {
        [UPD_IDLE] = S_UPD_IDLE, [UPD_CHECKING] = S_UPD_CHECKING, [UPD_LATEST] = S_UPD_LATEST,
        [UPD_AVAILABLE] = S_UPD_AVAILABLE, [UPD_DOWNLOADING] = S_UPD_DOWNLOADING,
        [UPD_RESTARTING] = S_UPD_RESTARTING, [UPD_ERROR] = S_UPD_ERROR, [UPD_NO_NET] = S_UPD_NO_NET,
    };
    lv_label_set_text_fmt(upd_ver, "Firmware %s", upd_cur);
    if (upd_st == UPD_AVAILABLE) lv_label_set_text_fmt(upd_status, "%s%s", tr(MSG[upd_st]), upd_new);
    else lv_label_set_text(upd_status, tr(MSG[upd_st]));

    const bool busy = upd_st == UPD_CHECKING || upd_st == UPD_DOWNLOADING || upd_st == UPD_RESTARTING;
    if (upd_st == UPD_DOWNLOADING || upd_st == UPD_RESTARTING) {
        lv_obj_remove_flag(upd_bar, LV_OBJ_FLAG_HIDDEN);
        const int pct = upd_st == UPD_RESTARTING ? 100 : upd_pct;
        lv_obj_set_width(upd_fill, (UPD_BAR_W - 2 * ui_line() - 4) * pct / 100);
    } else {
        lv_obj_add_flag(upd_bar, LV_OBJ_FLAG_HIDDEN);
    }
    if (busy) lv_obj_add_flag(upd_btn, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(upd_btn, LV_OBJ_FLAG_HIDDEN);
    if (upd_st == UPD_AVAILABLE) lv_label_set_text_fmt(upd_btn_label, "%s %s", tr(S_UPD_INSTALL), upd_new);
    else lv_label_set_text(upd_btn_label, tr(upd_st == UPD_ERROR ? S_UPD_RETRY : S_UPD_CHECK));
}

static void on_update_btn(lv_event_t *e)
{
    (void)e;
    if (!upd_cb) return;
    upd_cb(upd_st == UPD_AVAILABLE ? UPD_ACT_INSTALL : UPD_ACT_CHECK);
}

void ui_set_update_handler(const char *version, ui_update_cb_t cb)
{
    snprintf(upd_cur, sizeof(upd_cur), "%s", version ? version : "-");
    upd_cb = cb;
    refresh_update();
}

void ui_set_update_status(upd_state_t st, const char *new_version, int pct)
{
    const bool badge = (st == UPD_AVAILABLE) != (upd_st == UPD_AVAILABLE);
    upd_st = st;
    upd_pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
    if (new_version) snprintf(upd_new, sizeof(upd_new), "%s", new_version);
    refresh_update();
    if (badge) ui_desktop_refresh_badge();
}

// ---------------------------------------------------------------- pestanas
static lv_obj_t *note(lv_obj_t *parent, const char *txt);
static void on_field(lv_event_t *e) { ui_settings_edit((int)(intptr_t)lv_event_get_user_data(e)); }
static void on_phone(lv_event_t *e) { (void)e; ui_settings_phone(true); }
static void on_tab(lv_event_t *e) { ui_settings_tab((int)(intptr_t)lv_event_get_user_data(e)); }

static void on_choice(lv_event_t *e)
{
    const int v = (int)(intptr_t)lv_event_get_user_data(e);
    settings_t s = *ui_settings();
    // grupo*1000 + valor
    const int g = v / 1000, val = v % 1000;
    if (g == 0) s.theme = (uint8_t)val;
    else if (g == 1) s.lang = (uint8_t)val;
    else if (g == 2) s.saver_min = (uint8_t)val;
    else if (g == 3) s.brightness = (uint8_t)val;
    else s.autoplay_s = (uint8_t)val;
    ui_settings_apply(&s);
    refresh_values();
}

// Campo: titulo y caja blanca con el valor; al tocarla se abre el teclado.
static void field(lv_obj_t *parent, int y, int f)
{
    lv_obj_t *cap = ui_label(parent, tr(FIELDS[f].caption), NULL);
    lv_obj_set_pos(cap, 0, y);
    lv_obj_t *box = ui_plain(parent);
    lv_obj_set_pos(box, 0, y + 22);
    lv_obj_set_size(box, FIELD_W, 32);
    lv_obj_set_style_bg_color(box, th->paper, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(box, th->ink, 0);
    lv_obj_set_style_border_width(box, ui_line(), 0);
    lv_obj_set_style_pad_hor(box, 8, 0);
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(box, on_field, LV_EVENT_CLICKED, (void *)(intptr_t)f);
    values[f] = ui_label(box, "", NULL);
    lv_obj_set_width(values[f], FIELD_W - 20);
    lv_label_set_long_mode(values[f], LV_LABEL_LONG_MODE_DOTS);
    lv_obj_align(values[f], LV_ALIGN_LEFT_MID, 0, 0);
}

static lv_obj_t *choice_row(lv_obj_t *parent, int y, str_id_t caption, const char *const *opts,
                            int n, int group, const int *vals, lv_obj_t **out)
{
    lv_obj_t *cap = ui_label(parent, tr(caption), NULL);
    lv_obj_set_pos(cap, 0, y);
    lv_obj_t *r = ui_plain(parent);
    lv_obj_set_pos(r, 0, y + 22);
    lv_obj_set_size(r, FIELD_W, 34);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(r, 10, 0);
    for (int i = 0; i < n; i++)
        out[i] = ui_button(r, opts[i], on_choice, (void *)(intptr_t)(group * 1000 + vals[i]));
    return r;
}

// Nota de ayuda: parte las lineas a lo ancho del panel.
static lv_obj_t *note(lv_obj_t *parent, const char *txt)
{
    lv_obj_t *l = ui_label(parent, txt, NULL);
    lv_obj_set_width(l, FIELD_W);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_line_space(l, 5, 0);
    return l;
}

static lv_obj_t *panel(lv_obj_t *win, int i)
{
    lv_obj_t *p = ui_plain(win);
    lv_obj_set_pos(p, 20, UI_TITLE_H + 54);
    lv_obj_set_size(p, FIELD_W + 4, WIN_H - UI_TITLE_H - 60);
    panels[i] = p;
    return p;
}

void app_settings_build(void)
{
    lay = ui_layer(SCREEN_SETTINGS);
    lv_obj_t *w = ui_window(lay, WIN_X, WIN_Y, WIN_W, WIN_H, tr(S_APP_SETTINGS), NULL);

    lv_obj_t *tr_row = ui_plain(w);
    lv_obj_set_pos(tr_row, 20, UI_TITLE_H + 10);
    lv_obj_set_size(tr_row, FIELD_W, 34);
    lv_obj_set_flex_flow(tr_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(tr_row, 8, 0);
    const str_id_t TABS[NTABS] = {S_TAB_NET, S_TAB_PRINTER, S_TAB_DISPLAY};
    for (int i = 0; i < NTABS; i++) tabs[i] = ui_button(tr_row, tr(TABS[i]), on_tab, (void *)(intptr_t)i);

    lv_obj_t *p = panel(w, 0);                    // Red
    field(p, 0, F_SSID);
    field(p, 66, F_WIFI_PASS);
    lv_obj_t *hint;
#if PRINTDESK_PHONE_SETUP   // el portal web del movil aun no existe en el firmware
    hint = note(p, tr(S_PHONE_HINT));
    lv_obj_set_pos(hint, 0, 146);
    lv_obj_t *b = ui_button(p, tr(S_FROM_PHONE), on_phone, NULL);
    lv_obj_set_pos(b, 0, 196);
    const int fy = 240;          // firmware debajo del movil
#else
    (void)on_phone;
    const int fy = 146;
#endif
    // Firmware: version, estado, barra de descarga o boton, y nota.
    upd_ver = ui_label(p, "", NULL);
    lv_obj_set_pos(upd_ver, 0, fy);
    upd_status = note(p, "");
    lv_obj_set_pos(upd_status, 0, fy + 28);
    upd_bar = ui_plain(p);                        // contenedor para ocultar la barra entera
    lv_obj_set_pos(upd_bar, 0, fy + 84);
    lv_obj_set_size(upd_bar, UPD_BAR_W + 4, 26);
    upd_fill = ui_progress_bar(upd_bar, 0, 0, UPD_BAR_W, 22);
    upd_btn = ui_button(p, tr(S_UPD_CHECK), on_update_btn, NULL);
    lv_obj_set_pos(upd_btn, 0, fy + 80);
    upd_btn_label = lv_obj_get_child(upd_btn, 0);
#if !PRINTDESK_PHONE_SETUP
    hint = note(p, tr(S_UPD_NOTE));
    lv_obj_set_pos(hint, 0, fy + 126);
#endif
    refresh_update();

    p = panel(w, 1);                              // Impresora
    field(p, 0, F_IP);
    field(p, 66, F_SERIAL);
    field(p, 132, F_CODE);
    hint = note(p, tr(S_PRN_HINT));
    lv_obj_set_pos(hint, 0, 212);

    p = panel(w, 2);                              // Pantalla
    static const char *THEMES[2] = {"1984", "Platinum"};
    static const char *LANGS[2] = {"English", "Espanol"};
    static const char *SAVERS[3] = {"1 min", "5 min", "15 min"};
    static const int V01[2] = {0, 1}, VS[3] = {1, 5, 15};
    static const char *BRIGHTS[4] = {"25%", "50%", "75%", "100%"};
    static const char *AUTOS[4] = {"-", "5 s", "10 s", "20 s"};
    static const int VB[4] = {25, 50, 75, 100}, VA[4] = {0, 5, 10, 20};
    AUTOS[0] = tr(S_NO);
    choice_row(p, 0, S_THEME, THEMES, 2, 0, V01, theme_btn);
    choice_row(p, 62, S_LANG, LANGS, 2, 1, V01, lang_btn);
    field(p, 124, F_CITY);
    choice_row(p, 186, S_BRIGHTNESS, BRIGHTS, 4, 3, VB, bright_btn);
    choice_row(p, 248, S_AUTOPLAY, AUTOS, 4, 4, VA, auto_btn);
    (void)SAVERS; (void)VS;   // salvapantallas retirado (Quique, 7-dic-2026); saver_min se queda en settings_t


    refresh_values();
    ui_settings_tab(cur_tab);
}

void app_settings_reset(void)
{
    // Los objetos ya los ha borrado lv_obj_clean; solo se olvidan los punteros.
    lay = editor = editor_ta = phone = NULL;
    upd_ver = upd_status = upd_fill = upd_bar = upd_btn = upd_btn_label = NULL;
    memset(tabs, 0, sizeof(tabs));
    memset(panels, 0, sizeof(panels));
    memset(values, 0, sizeof(values));
}

void ui_settings_tab(int tab)
{
    if (tab < 0 || tab >= NTABS) return;
    cur_tab = tab;
    for (int i = 0; i < NTABS; i++) {
        ui_button_set_selected(tabs[i], i == tab);
        if (i == tab) lv_obj_remove_flag(panels[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(panels[i], LV_OBJ_FLAG_HIDDEN);
    }
}
