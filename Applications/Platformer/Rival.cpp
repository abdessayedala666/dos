#include "Rival.h"
#include "Player.h"
#include "Level.h"

#define DANGER_MIN 6
#define DANGER_MAX 30
#define JUMP_CHANCE 10

static int girder_under(const Player *p) {
	int middle = p->x + PLAYER_WIDTH / 2;
	for (int i = 0; i < GIRDER_COUNT; i++) {
		const Rect *g = &GIRDERS[i];
		if (p->y + PLAYER_HEIGHT == g->y
		    && middle >= g->x && middle < g->x + g->w)
			return i;
	}
	return -1;
}

static bool ball_coming(const GameState *s, const Player *me) {
	for (int i = 0; i < MAX_BALLS; i++) {
		const Ball *b = &s->balls[i];
		if (!b->active || b->y + BALL_SIZE != me->y + PLAYER_HEIGHT)
			continue;
		int gap;
		if (b->dir < 0)
			gap = b->x - (me->x + PLAYER_WIDTH);
		else
			gap = me->x - (b->x + BALL_SIZE);
		if (gap >= DANGER_MIN && gap <= DANGER_MAX)
			return true;
	}
	return false;
}

static void decide(const GameState *s, const Player *me, Random *random, PlayerInput *in) {
	in->left = false;
	in->right = false;
	in->up = false;
	in->down = false;
	in->jump = false;

	if (me->mode == MODE_ON_LADDER) {
		in->up = true;
		return;
	}
	int level = girder_under(me);
	if (level < 0)
		return;

	if (ball_coming(s, me)) {
		if (random->nextInt(JUMP_CHANCE) == 0)
			in->jump = true;
		return;
	}

	int target;
	if (level < LADDER_COUNT)
		target = LADDERS[level].x + LADDERS[level].w / 2;
	else
		target = GOAL.x + GOAL.w / 2;
	int middle = me->x + PLAYER_WIDTH / 2;
	if (middle < target - 2)
		in->right = true;
	else if (middle > target + 2)
		in->left = true;
	else if (level < LADDER_COUNT)
		in->up = true;
}

RivalThread::RivalThread(GameState *state, Mutex *state_lock, Semaphore *frame) {
	this->state = state;
	this->state_lock = state_lock;
	this->frame = frame;
}

void RivalThread::run() {
	while (true) {
		frame->P();

		state_lock->lock();
		if (state->status == STATUS_PLAYING) {
			PlayerInput in;
			decide(state, &state->rival, &random, &in);
			update_player(&state->rival, &in);
			if (touches_goal(&state->rival))
				state->status = STATUS_RIVAL_WON;
		}
		bool won = (state->status == STATUS_WON);
		state_lock->unlock();

		if (won)
			return;
	}
}
