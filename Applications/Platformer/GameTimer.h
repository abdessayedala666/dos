#ifndef GAMETIMER_H
#define GAMETIMER_H

#include <sextant/Synchronisation/Semaphore/Semaphore.h>

#define FRAME_TICKS 20

void game_timer_start(Semaphore *player_tick, Semaphore *portal_tick,
                      Semaphore *rival_tick, Semaphore *render_tick);

#endif
