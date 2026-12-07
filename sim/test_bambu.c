// Prueba del parser de Bambu en el ordenador:
//   cc -I core -I $IDF_PATH/components/json/cJSON sim/test_bambu.c core/bambu.c \
//      $IDF_PATH/components/json/cJSON/cJSON.c -o /tmp/test_bambu && /tmp/test_bambu
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bambu.h"

int main(void)
{
    printer_state_t st;
    memset(&st, 0, sizeof(st));
    st.state = PRN_OFFLINE;

    // Informe completo (forma del ejemplo de OpenBambuAPI, valores inventados)
    const char *full =
        "{\"print\":{\"command\":\"push_status\",\"gcode_state\":\"RUNNING\","
        "\"subtask_name\":\"Benchy\",\"gcode_file\":\"/data/Metadata/plate_1.gcode\","
        "\"mc_percent\":42,\"mc_remaining_time\":73,\"layer_num\":87,\"total_layer_num\":214,"
        "\"nozzle_temper\":219.8,\"nozzle_target_temper\":220,\"bed_temper\":59.6,"
        "\"bed_target_temper\":60,\"cooling_fan_speed\":\"15\",\"hms\":[]}}";
    assert(bambu_apply_report(&st, full, strlen(full)));
    assert(st.state == PRN_RUNNING && st.percent == 42 && st.remaining_min == 73);
    assert(st.layer == 87 && st.total_layers == 214 && st.nozzle == 220 && st.bed == 60);
    assert(!strcmp(st.name, "Benchy"));

    // Delta de una P1: solo cambian porcentaje y capa; lo demas se conserva
    const char *delta = "{\"print\":{\"mc_percent\":43,\"layer_num\":90,\"command\":\"push_status\"}}";
    assert(bambu_apply_report(&st, delta, strlen(delta)));
    assert(st.percent == 43 && st.layer == 90 && st.nozzle == 220 && st.state == PRN_RUNNING);

    // Mensajes que no son de estado de impresion
    const char *other = "{\"info\":{\"command\":\"get_version\"}}";
    assert(!bambu_apply_report(&st, other, strlen(other)));
    assert(!bambu_apply_report(&st, "{roto", 5));

    // Fin de trabajo y nombre desde gcode_file cuando no hay subtask_name
    printer_state_t s2; memset(&s2, 0, sizeof(s2));
    const char *fin = "{\"print\":{\"gcode_state\":\"FINISH\",\"gcode_file\":\"/sdcard/llavero.gcode.3mf\",\"mc_percent\":100}}";
    assert(bambu_apply_report(&s2, fin, strlen(fin)));
    assert(s2.state == PRN_FINISHED && !strcmp(s2.name, "llavero.gcode.3mf") && s2.percent == 100);

    assert(!strcmp(bambu_model_from_serial("00M09A123456789"), "X1C"));
    assert(!strcmp(bambu_model_from_serial("20P00000000"), "X2D"));
    assert(!strcmp(bambu_model_from_serial("ZZZ"), ""));
    // Informe real de una X2D en reposo (anonimizado): doble cabezal y dos AMS
    FILE *f = fopen("sim/fixtures/x2d_idle.json", "rb");
    assert(f);
    static char buf[16384];
    const size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    printer_state_t x; memset(&x, 0, sizeof(x)); x.chamber = -1; x.active_nozzle = -1;
    assert(bambu_apply_report(&x, buf, n));
    assert(x.state == PRN_IDLE && x.nozzle_count == 2);
    assert(x.noz[0].temp == 27 && x.noz[0].target == 0 && x.noz[1].diameter > 0.39f);
    assert(!strcmp(x.noz[0].type, "HS01") && x.chamber == 25 && x.bed == 25);
    assert(x.ams[0].present && x.ams[0].slots == 4 && x.ams[0].humidity == 26);
    assert(!strcmp(x.ams[0].tray[1].name, "PLA Matte") && x.ams[0].tray[1].rgba == 0x0078BFFFu);
    assert(x.ams[0].tray[0].remain == 63);
    assert(x.ams[1].present && x.ams[1].id == 128 && x.ams[1].slots == 1);
    assert(x.ext.present && !strcmp(x.ext.type, "PLA"));
    assert(x.wifi_dbm == -69 && x.speed_level == 2 && !x.chamber_light && x.hms_count == 0);
    printf("test_bambu: todo OK\n");
    return 0;
}
