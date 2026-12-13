// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// GameTimer.h : paces the game threads with the timer interrupt (IRQ0).
// Every FRAME_TICKS ticks the timer handler releases one semaphore per
// thread; each thread waits on its semaphore (passive waiting) between frames.

#ifndef GAMETIMER_H                       // include guard: avoid defining things twice
#define GAMETIMER_H                       // mark this header as already included

#include <sextant/Synchronisation/Semaphore/Semaphore.h> // Semaphore class (P / V)

#define FRAME_TICKS 20                    // timer ticks per frame: 20 x 1 ms = 20 ms = 50 frames per second

// Installs the game timer handler on IRQ0. From then on, every 20 ms,
// 'player_tick', 'portal_tick', 'rival_tick' and 'render_tick' are released
// (V). The scheduler keeps being called on every tick, so preemption still works.
// [ADDED FOR OS PROJECT - FEATURE: Portal] 'portal_tick' added for the portal thread.
// [ADDED FOR OS PROJECT - FEATURE: Rival AI] 'rival_tick' added for the rival thread.
void game_timer_start(Semaphore *player_tick, Semaphore *portal_tick,
                      Semaphore *rival_tick, Semaphore *render_tick);

#endif                                    // end of the include guard
