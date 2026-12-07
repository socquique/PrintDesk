#include "pomodoro.h"

int pomo_phase_len(pomo_phase_t ph)
{
    return ph == POMO_WORK ? POMO_WORK_S : ph == POMO_BREAK ? POMO_BREAK_S : POMO_LONG_S;
}

void pomo_init(pomodoro_t *p)
{
    p->phase = POMO_WORK;
    p->running = false;
    p->remaining_s = POMO_WORK_S;
    p->done = 0;
}

void pomo_toggle(pomodoro_t *p) { p->running = !p->running; }

void pomo_reset(pomodoro_t *p)
{
    p->running = false;
    p->remaining_s = pomo_phase_len(p->phase);
}

static void next_phase(pomodoro_t *p)
{
    if (p->phase == POMO_WORK) {
        p->done++;
        p->phase = (p->done % 4 == 0) ? POMO_LONG_BREAK : POMO_BREAK;
    } else {
        p->phase = POMO_WORK;
    }
    p->remaining_s = pomo_phase_len(p->phase);
}

void pomo_skip(pomodoro_t *p)
{
    next_phase(p);
    p->running = false;
}

bool pomo_tick(pomodoro_t *p, int dt)
{
    if (!p->running) return false;
    p->remaining_s -= dt;
    if (p->remaining_s > 0) return false;
    next_phase(p);              // sigue corriendo: el descanso empieza solo
    return true;
}
