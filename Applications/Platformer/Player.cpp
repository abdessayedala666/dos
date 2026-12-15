#include "Player.h"
#include "Level.h"
#include "Graphics.h"
#include <drivers/SerialPort.h>

static int center_x(const Player *p) {
	return p->x + PLAYER_WIDTH / 2;
}

static int feet_y(const Player *p) {
	return p->y + PLAYER_HEIGHT;
}

static bool standing_on_girder(const Player *p) {
	for (int i = 0; i < GIRDER_COUNT; i++) {
		const Rect *g = &GIRDERS[i];
		if (feet_y(p) == g->y
		    && center_x(p) >= g->x && center_x(p) < g->x + g->w)
			return true;
	}
	return false;
}

static int ladder_at(const Player *p) {
	for (int i = 0; i < LADDER_COUNT; i++) {
		const Rect *l = &LADDERS[i];
		if (center_x(p) >= l->x && center_x(p) < l->x + l->w
		    && feet_y(p) >= l->y && feet_y(p) <= l->y + l->h)
			return i;
	}
	return -1;
}

static void walk(Player *p, const PlayerInput *in) {
	if (in->left) p->x -= WALK_SPEED;
	if (in->right) p->x += WALK_SPEED;
	if (p->x < 0) p->x = 0;
	if (p->x > SCREEN_WIDTH - PLAYER_WIDTH) p->x = SCREEN_WIDTH - PLAYER_WIDTH;
}

static void fall(Player *p) {
	p->vy += GRAVITY;
	if (p->vy > MAX_FALL_SPEED) p->vy = MAX_FALL_SPEED;
	int old_feet = feet_y(p);
	int new_feet = old_feet + p->vy;
	if (p->vy > 0) {
		for (int i = 0; i < GIRDER_COUNT; i++) {
			const Rect *g = &GIRDERS[i];
			if (center_x(p) >= g->x && center_x(p) < g->x + g->w
			    && old_feet <= g->y && new_feet >= g->y) {
				new_feet = g->y;
				p->vy = 0;
				p->mode = MODE_ON_GROUND;
				break;
			}
		}
	}
	p->y = new_feet - PLAYER_HEIGHT;
}

void update_player(Player *p, const PlayerInput *in) {
	int ladder = ladder_at(p);

	if (p->mode == MODE_ON_LADDER && ladder < 0)
		p->mode = MODE_IN_AIR;

	if (p->mode == MODE_ON_LADDER) {
		const Rect *l = &LADDERS[ladder];
		if (in->up) p->y -= CLIMB_SPEED;
		if (in->down) p->y += CLIMB_SPEED;
		if (feet_y(p) <= l->y) {
			p->y = l->y - PLAYER_HEIGHT;
			p->mode = MODE_ON_GROUND;
		} else if (feet_y(p) >= l->y + l->h) {
			p->y = l->y + l->h - PLAYER_HEIGHT;
			p->mode = MODE_ON_GROUND;
		}
		return;
	}

	if (p->mode == MODE_ON_GROUND) {
		if (ladder >= 0) {
			const Rect *l = &LADDERS[ladder];
			bool can_go_up = in->up && feet_y(p) > l->y;
			bool can_go_down = in->down && feet_y(p) < l->y + l->h;
			if (can_go_up || can_go_down) {
				p->x = l->x + l->w / 2 - PLAYER_WIDTH / 2;
				p->mode = MODE_ON_LADDER;
				return;
			}
		}
		if (in->jump) {
			p->vy = -JUMP_SPEED;
			p->mode = MODE_IN_AIR;
			return;
		}
		walk(p, in);
		if (!standing_on_girder(p)) {
			p->vy = 0;
			p->mode = MODE_IN_AIR;
		}
		return;
	}

	walk(p, in);
	fall(p);
}

bool touches_goal(const Player *p) {
	return p->x < GOAL.x + GOAL.w && p->x + PLAYER_WIDTH > GOAL.x
	    && p->y < GOAL.y + GOAL.h && p->y + PLAYER_HEIGHT > GOAL.y;
}

PlayerThread::PlayerThread(GameState *state, Mutex *state_lock, Semaphore *frame) {
	this->state = state;
	this->state_lock = state_lock;
	this->frame = frame;
	jump_was_held = false;
}

void PlayerThread::run() {
	SerialPort serial;
	while (true) {
		frame->P();

		PlayerInput in;
		in.left = keyboard.is_pressed(AZERTY::K_Q);
		in.right = keyboard.is_pressed(AZERTY::K_D);
		in.up = keyboard.is_pressed(AZERTY::K_Z);
		in.down = keyboard.is_pressed(AZERTY::K_S);
		bool jump_held = in.up || keyboard.is_pressed(AZERTY::K_SPACE);
		in.jump = jump_held && !jump_was_held;
		jump_was_held = jump_held;
		bool enter = keyboard.is_pressed(AZERTY::K_RETURN);

		state_lock->lock();
		if (state->status == STATUS_PLAYING) {
			update_player(&state->player, &in);
			if (touches_goal(&state->player))
				state->status = STATUS_WON;
		} else if ((state->status == STATUS_LOST
		            || state->status == STATUS_RIVAL_WON)
		           && enter) {
			game_reset(state);
		}
		bool won = (state->status == STATUS_WON);
		state_lock->unlock();

		if (won) {
			serial.writeString("game: goal reached, player thread ends\n");
			return;
		}
	}
}
