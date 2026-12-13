// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// Rival.cpp : decision rules of the red rival and body of its thread.
//
// The rules, in order of priority (decided again every frame):
//   1. on a ladder           -> keep climbing up;
//   2. in the air            -> no key (gravity does the rest);
//   3. a ball rolls towards me and is close -> stop, and each frame jump with
//      a 1 in 3 chance. Usually it jumps in time, but sometimes it jumps too
//      late (or too early) and gets hit: the rival is good, not perfect;
//   4. otherwise walk to the ladder of my girder and climb it, or, on the top
//      girder, walk to the goal.

#include "Rival.h"                        // RivalThread, GameState
#include "Player.h"                       // PlayerInput, update_player, touches_goal
#include "Level.h"                        // GIRDERS, LADDERS, GOAL

#define DANGER_MIN 6                      // a ball closer than this is too close to jump over in time
#define DANGER_MAX 30                     // a ball farther than this is not a threat yet
#define JUMP_CHANCE 10                    // when a ball is in danger range: 1 chance in 3 per frame to jump

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// girder_under: index of the girder the rival stands on, or -1 (in the air
// or on a ladder). Ladder i joins girder i to girder i + 1, so this index is
// also the index of the ladder to take next.
static int girder_under(const Player *p) {
	int middle = p->x + PLAYER_WIDTH / 2;                       // middle column of the rival
	for (int i = 0; i < GIRDER_COUNT; i++) {                    // look at every girder
		const Rect *g = &GIRDERS[i];                            // current girder
		if (p->y + PLAYER_HEIGHT == g->y                        // feet on its top surface
		    && middle >= g->x && middle < g->x + g->w)          // and middle above it
			return i;                                           // the rival stands on girder i
	}
	return -1;                                                  // not standing on a girder
}

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// ball_coming: true if a ball rolls on the same girder towards the rival and
// is between DANGER_MIN and DANGER_MAX pixels away.
static bool ball_coming(const GameState *s, const Player *me) {
	for (int i = 0; i < MAX_BALLS; i++) {                       // look at every ball
		const Ball *b = &s->balls[i];                           // current ball
		if (!b->active || b->y + BALL_SIZE != me->y + PLAYER_HEIGHT) // free slot, or not on my girder line
			continue;                                           // not a threat
		int gap;                                                // free space between the ball and the rival
		if (b->dir < 0)                                         // ball rolling left: a threat if it is on my right
			gap = b->x - (me->x + PLAYER_WIDTH);                // from my right edge to its left edge
		else                                                    // ball rolling right: a threat if it is on my left
			gap = me->x - (b->x + BALL_SIZE);                   // from its right edge to my left edge
		if (gap >= DANGER_MIN && gap <= DANGER_MAX)             // close enough to react
			return true;                                        // danger
	}
	return false;                                               // no ball coming
}

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// decide: fills 'in' with the virtual keys of this frame (rules at the top of the file).
static void decide(const GameState *s, const Player *me, Random *random, PlayerInput *in) {
	in->left = false;                                           // start with no key pressed
	in->right = false;
	in->up = false;
	in->down = false;
	in->jump = false;

	if (me->mode == MODE_ON_LADDER) {                           // rule 1: on a ladder
		in->up = true;                                          // keep climbing
		return;
	}
	int level = girder_under(me);                               // girder under the feet, or -1
	if (level < 0)                                              // rule 2: in the air
		return;                                                 // no key

	if (ball_coming(s, me)) {                                   // rule 3: a ball is coming
		if (random->nextInt(JUMP_CHANCE) == 0)                  // 1 chance in 3 this frame
			in->jump = true;                                    // jump over it
		return;                                                 // otherwise wait (do not walk into it)
	}

	int target;                                                 // rule 4: column to walk to
	if (level < LADDER_COUNT)                                   // not on the top girder yet
		target = LADDERS[level].x + LADDERS[level].w / 2;       // middle of the ladder of this girder
	else                                                        // on the top girder
		target = GOAL.x + GOAL.w / 2;                           // middle of the goal
	int middle = me->x + PLAYER_WIDTH / 2;                      // middle column of the rival
	if (middle < target - 2)                                    // target on the right
		in->right = true;                                       // walk right
	else if (middle > target + 2)                               // target on the left
		in->left = true;                                        // walk left
	else if (level < LADDER_COUNT)                              // at the ladder
		in->up = true;                                          // start climbing
}

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// Constructor: only stores the shared objects (the object is a local of game_main).
RivalThread::RivalThread(GameState *state, Mutex *state_lock, Semaphore *frame) {
	this->state = state;                  // shared game state
	this->state_lock = state_lock;        // mutex protecting it
	this->frame = frame;                  // semaphore released by the timer interrupt
}

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// run: body of the rival thread, same structure as the player thread:
//   1. P(frame): sleep until the timer interrupt gives the next frame.
//   2. lock the mutex; if the game is running: decide the virtual keys
//      (this reads the balls, so it must be inside the critical section),
//      move with the same rules as the human, check the goal; unlock.
//   3. when the human has won, run() returns and the thread ends.
void RivalThread::run() {
	while (true) {                                              // one iteration = one frame
		frame->P();                                             // wait for the next frame (WAITING until V)

		state_lock->lock();                                     // --- start of the critical section ---
		if (state->status == STATUS_PLAYING) {                  // the rival only plays while the game runs
			PlayerInput in;                                     // virtual keys of this frame
			decide(state, &state->rival, &random, &in);         // choose them
			update_player(&state->rival, &in);                  // move exactly like the human would
			if (touches_goal(&state->rival))                    // the rival reached the goal first
				state->status = STATUS_RIVAL_WON;               // the human loses (Enter restarts)
		}
		bool won = (state->status == STATUS_WON);               // copy the result before unlocking
		state_lock->unlock();                                   // --- end of the critical section ---

		if (won)                                                // the human won: the game is over
			return;                                             // end of run(): the thread terminates
	}
}
