// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// GameTimer.cpp : timer interrupt handler of the game.

#include "GameTimer.h"                    // FRAME_TICKS, Semaphore, game_timer_start prototype
#include <sextant/interruptions/irq.h>    // irq_set_routine, IRQ_TIMER
#include <sextant/scheduling/preemptive/thread.h> // sched_clk: the scheduler tick (preemption)

// Pointers to the semaphores created by game_main. Plain pointers set to 0 at
// build time: no constructor needed (Sextant does not run global constructors).
static Semaphore *player_frame = 0;       // released for the player thread every frame
static Semaphore *render_frame = 0;       // released for the render loop every frame
static Semaphore *portal_frame = 0;       // [ADDED FOR OS PROJECT - FEATURE: Portal] released for the portal thread every frame
static Semaphore *rival_frame = 0;        // [ADDED FOR OS PROJECT - FEATURE: Rival AI] released for the rival thread every frame

// Number of timer interrupts since game_timer_start. volatile: it is modified
// inside an interrupt handler, so the compiler must not keep it in a register.
static volatile unsigned int game_ticks = 0;

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// release_frame: gives one frame to the thread waiting on 'frame'.
// If the thread has not consumed the previous frame yet (value already 1),
// nothing is added: a late thread then runs once instead of several frames
// in a row. Called only from the interrupt handler, where interrupts are
// disabled, so reading the value and calling V() cannot be interleaved.
static void release_frame(Semaphore *frame) {
	if (frame != 0 && frame->getValue() <= 0)  // semaphore exists and no frame is pending
		frame->V();                            // wake the waiting thread (V never blocks: allowed in a handler)
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// game_tick: the IRQ0 routine, called 1000 times per second.
// Only one routine can be installed per IRQ, so this handler does the game
// work and then calls sched_clk itself to keep the preemptive scheduler.
static void game_tick(int irq) {
	game_ticks = game_ticks + 1;               // count this timer interrupt
	if (game_ticks % FRAME_TICKS == 0) {       // every 20 ticks = every 20 ms
		release_frame(player_frame);           // one more frame for the player thread
		release_frame(portal_frame);           // [ADDED FOR OS PROJECT - FEATURE: Portal] one more frame for the portal thread
		release_frame(rival_frame);            // [ADDED FOR OS PROJECT - FEATURE: Rival AI] one more frame for the rival thread
		release_frame(render_frame);           // one more frame for the render loop
	}
	sched_clk(irq);                            // let the scheduler switch thread (Round Robin, 1 ms quantum)
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// game_timer_start: remembers the semaphores, then replaces sched_clk by
// game_tick as the IRQ0 routine (the semaphores are set before, so the
// handler never sees half-initialised pointers).
void game_timer_start(Semaphore *player_tick, Semaphore *portal_tick,
                      Semaphore *rival_tick, Semaphore *render_tick) {
	player_frame = player_tick;                // semaphore of the player thread
	portal_frame = portal_tick;                // [ADDED FOR OS PROJECT - FEATURE: Portal] semaphore of the portal thread
	rival_frame = rival_tick;                  // [ADDED FOR OS PROJECT - FEATURE: Rival AI] semaphore of the rival thread
	render_frame = render_tick;                // semaphore of the render loop
	irq_set_routine(IRQ_TIMER, game_tick);     // from now on, IRQ0 calls game_tick
}
