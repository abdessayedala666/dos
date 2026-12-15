#include "Portal.h"
#include "Player.h"
#include "Level.h"
#include "Graphics.h"
#include <drivers/SerialPort.h>

static bool ball_on_girder(const Ball *b) {
	int middle = b->x + BALL_SIZE / 2;
	for (int i = 0; i < GIRDER_COUNT; i++) {
		const Rect *g = &GIRDERS[i];
		if (b->y + BALL_SIZE == g->y
		    && middle >= g->x && middle < g->x + g->w)
			return true;
	}
	return false;
}

static void move_ball(Ball *b) {
	if (ball_on_girder(b)) {
		b->x += b->dir * BALL_SPEED;
	} else {
		b->vy += GRAVITY;
		if (b->vy > MAX_FALL_SPEED) b->vy = MAX_FALL_SPEED;
		int middle = b->x + BALL_SIZE / 2;
		int old_bottom = b->y + BALL_SIZE;
		int new_bottom = old_bottom + b->vy;
		for (int i = 0; i < GIRDER_COUNT; i++) {
			const Rect *g = &GIRDERS[i];
			if (middle >= g->x && middle < g->x + g->w
			    && old_bottom <= g->y && new_bottom >= g->y) {
				new_bottom = g->y;
				b->vy = 0;
				b->dir = -b->dir;
				break;
			}
		}
		b->y = new_bottom - BALL_SIZE;
	}
	if (b->x + BALL_SIZE < 0 || b->x > SCREEN_WIDTH
	    || b->y > SCREEN_HEIGHT)
		b->active = false;
}

static void throw_ball(GameState *s) {
	for (int i = 0; i < MAX_BALLS; i++) {
		Ball *b = &s->balls[i];
		if (b->active) continue;
		b->active = true;
		b->x = PORTAL.x - BALL_SIZE;
		b->y = PORTAL.y + PORTAL.h - BALL_SIZE;
		b->vy = 0;
		b->dir = -1;
		return;
	}
}

#define HIT_INSET 2
static bool ball_hits_player(const Ball *b, const Player *p) {
	int left = p->x + HIT_INSET;
	int right = p->x + PLAYER_WIDTH - HIT_INSET;
	return b->x < right && b->x + BALL_SIZE > left
	    && b->y < p->y + PLAYER_HEIGHT && b->y + BALL_SIZE > p->y;
}

static int next_delay(Random *random, const Player *p) {
	if (p->y + PLAYER_HEIGHT <= GIRDERS[2].y)
		return 40 + random->nextInt(50);
	return 60 + random->nextInt(90);
}

PortalThread::PortalThread(GameState *state, Mutex *state_lock, Semaphore *frame) {
	this->state = state;
	this->state_lock = state_lock;
	this->frame = frame;
	frames_until_throw = 50;
}

void PortalThread::run() {
	SerialPort serial;
	while (true) {
		frame->P();

		state_lock->lock();
		bool hit = false;
		bool rival_hit = false;
		if (state->status == STATUS_PLAYING) {
			frames_until_throw = frames_until_throw - 1;
			if (frames_until_throw <= 0) {
				throw_ball(state);
				frames_until_throw = next_delay(&random, &state->player);
			}
			for (int i = 0; i < MAX_BALLS; i++) {
				Ball *b = &state->balls[i];
				if (!b->active) continue;
				move_ball(b);
				if (b->active && ball_hits_player(b, &state->player))
					hit = true;
				if (b->active && ball_hits_player(b, &state->rival))
					rival_hit = true;
			}
			if (rival_hit) {
				state->rival.x = RIVAL_START_X;
				state->rival.y = PLAYER_START_Y;
				state->rival.vy = 0;
				state->rival.mode = MODE_ON_GROUND;
			}
			if (hit)
				state->status = STATUS_LOST;
		}
		bool won = (state->status == STATUS_WON);
		state_lock->unlock();

		if (hit)
			serial.writeString("game: player hit by a ball\n");
		if (rival_hit)
			serial.writeString("game: rival hit by a ball, back to start\n");
		if (won) {
			serial.writeString("game: portal thread ends\n");
			return;
		}
	}
}
