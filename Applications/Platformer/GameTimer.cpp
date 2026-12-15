#include "GameTimer.h"
#include <sextant/interruptions/irq.h>
#include <sextant/scheduling/preemptive/thread.h>

static Semaphore *player_frame = 0;
static Semaphore *render_frame = 0;
static Semaphore *portal_frame = 0;
static Semaphore *rival_frame = 0;

static volatile unsigned int game_ticks = 0;

static void release_frame(Semaphore *frame) {
	if (frame != 0 && frame->getValue() <= 0)
		frame->V();
}

static void game_tick(int irq) {
	game_ticks = game_ticks + 1;
	if (game_ticks % FRAME_TICKS == 0) {
		release_frame(player_frame);
		release_frame(portal_frame);
		release_frame(rival_frame);
		release_frame(render_frame);
	}
	sched_clk(irq);
}

void game_timer_start(Semaphore *player_tick, Semaphore *portal_tick,
                      Semaphore *rival_tick, Semaphore *render_tick) {
	player_frame = player_tick;
	portal_frame = portal_tick;
	rival_frame = rival_tick;
	render_frame = render_tick;
	irq_set_routine(IRQ_TIMER, game_tick);
}
