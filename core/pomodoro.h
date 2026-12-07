// Temporizador Pomodoro: 25 min de trabajo, 5 de descanso y 15 de descanso
// largo cada 4 pomodoros. C puro (prueba en sim/test_core.c).
#pragma once
#include <stdbool.h>

typedef enum { POMO_WORK = 0, POMO_BREAK, POMO_LONG_BREAK } pomo_phase_t;

typedef struct {
    pomo_phase_t phase;
    bool running;
    int remaining_s;
    int done;            // pomodoros de trabajo completados hoy
} pomodoro_t;

#define POMO_WORK_S (25 * 60)
#define POMO_BREAK_S (5 * 60)
#define POMO_LONG_S (15 * 60)

void pomo_init(pomodoro_t *p);
void pomo_toggle(pomodoro_t *p);           // empezar / pausar
void pomo_reset(pomodoro_t *p);            // vuelve al inicio de la fase actual
void pomo_skip(pomodoro_t *p);             // pasa a la fase siguiente
// Avanza dt segundos. Devuelve true si la fase acaba de terminar (para avisar).
bool pomo_tick(pomodoro_t *p, int dt);
int pomo_phase_len(pomo_phase_t ph);
