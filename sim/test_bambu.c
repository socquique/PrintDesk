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
    printf("test_bambu: todo OK\n");
    return 0;
}
