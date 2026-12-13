// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// Player.cpp : movement rules of the human player and body of its thread.

#include "Player.h"                       // PlayerThread, speeds, GameState
#include "Level.h"                        // GIRDERS, LADDERS, GOAL tables
#include "Graphics.h"                     // SCREEN_WIDTH
#include <drivers/SerialPort.h>           // debug message when the goal is reached

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// center_x / feet_y: reference points of the character used by every rule.
static int center_x(const Player *p) {
	return p->x + PLAYER_WIDTH / 2;       // middle column of the character
}

static int feet_y(const Player *p) {
	return p->y + PLAYER_HEIGHT;          // line just under the feet
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// standing_on_girder: true if the feet are exactly on top of a girder and
// the middle of the character is above it (so it falls when it walks past an edge).
static bool standing_on_girder(const Player *p) {
	for (int i = 0; i < GIRDER_COUNT; i++) {                    // look at every girder
		const Rect *g = &GIRDERS[i];                            // current girder
		if (feet_y(p) == g->y                                   // feet on its top surface
		    && center_x(p) >= g->x && center_x(p) < g->x + g->w) // and middle above it
			return true;                                        // the player stands on it
	}
	return false;                                               // no girder under the feet
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// ladder_at: index of the ladder the character can use right now, or -1.
// The middle of the character must be inside the ladder width and the feet
// between the top and the bottom of the ladder (both ends included).
static int ladder_at(const Player *p) {
	for (int i = 0; i < LADDER_COUNT; i++) {                    // look at every ladder
		const Rect *l = &LADDERS[i];                            // current ladder
		if (center_x(p) >= l->x && center_x(p) < l->x + l->w    // horizontally inside the ladder
		    && feet_y(p) >= l->y && feet_y(p) <= l->y + l->h)   // feet between its top and its bottom
			return i;                                           // this ladder can be used
	}
	return -1;                                                  // no ladder here
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// walk: horizontal move, kept inside the screen.
static void walk(Player *p, const PlayerInput *in) {
	if (in->left) p->x -= WALK_SPEED;                           // Q: move left
	if (in->right) p->x += WALK_SPEED;                          // D: move right
	if (p->x < 0) p->x = 0;                                     // stop at the left edge of the screen
	if (p->x > SCREEN_WIDTH - PLAYER_WIDTH) p->x = SCREEN_WIDTH - PLAYER_WIDTH; // stop at the right edge
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// fall: one frame of gravity. If the feet cross the top of a girder while
// going down, the character lands on it. Going up never collides: a jump
// (~36 pixels high) cannot reach the girder above (70 pixels of free space).
static void fall(Player *p) {
	p->vy += GRAVITY;                                           // gravity accelerates downward
	if (p->vy > MAX_FALL_SPEED) p->vy = MAX_FALL_SPEED;         // limit the falling speed
	int old_feet = feet_y(p);                                   // feet before the move
	int new_feet = old_feet + p->vy;                            // feet after the move
	if (p->vy > 0) {                                            // only when going down
		for (int i = 0; i < GIRDER_COUNT; i++) {                // look at every girder
			const Rect *g = &GIRDERS[i];                        // current girder
			if (center_x(p) >= g->x && center_x(p) < g->x + g->w // character above this girder
			    && old_feet <= g->y && new_feet >= g->y) {      // feet cross its top during this frame
				new_feet = g->y;                                // put the feet exactly on the girder
				p->vy = 0;                                      // stop falling
				p->mode = MODE_ON_GROUND;                       // the character has landed
				break;                                          // no need to look further
			}
		}
	}
	p->y = new_feet - PLAYER_HEIGHT;                            // store the new position (top edge)
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// update_player: applies one frame of movement depending on the mode.
//   ON_LADDER : only Z / S, until one end of the ladder is reached.
//   ON_GROUND : Z / S grab a ladder if there is one, else Z jumps; Q / D walk.
//   IN_AIR    : Q / D still move (air control), gravity applies.
void update_player(Player *p, const PlayerInput *in) { // not static: also used by the rival thread
	int ladder = ladder_at(p);                                  // ladder under the character, or -1

	if (p->mode == MODE_ON_LADDER && ladder < 0)                // safety: climbing but no ladder found
		p->mode = MODE_IN_AIR;                                  // let gravity take over instead of crashing

	if (p->mode == MODE_ON_LADDER) {                            // --- climbing ---
		const Rect *l = &LADDERS[ladder];                       // the ladder being climbed
		if (in->up) p->y -= CLIMB_SPEED;                        // Z: climb up
		if (in->down) p->y += CLIMB_SPEED;                      // S: climb down
		if (feet_y(p) <= l->y) {                                // top of the ladder reached
			p->y = l->y - PLAYER_HEIGHT;                        // feet exactly on the upper girder
			p->mode = MODE_ON_GROUND;                           // standing again
		} else if (feet_y(p) >= l->y + l->h) {                  // bottom of the ladder reached
			p->y = l->y + l->h - PLAYER_HEIGHT;                 // feet exactly on the lower girder
			p->mode = MODE_ON_GROUND;                           // standing again
		}
		return;                                                 // no walking or gravity on a ladder
	}

	if (p->mode == MODE_ON_GROUND) {                            // --- standing ---
		if (ladder >= 0) {                                      // a ladder is reachable
			const Rect *l = &LADDERS[ladder];                   // that ladder
			bool can_go_up = in->up && feet_y(p) > l->y;        // Z and not already at its top
			bool can_go_down = in->down && feet_y(p) < l->y + l->h; // S and not already at its bottom
			if (can_go_up || can_go_down) {                     // the player wants to climb
				p->x = l->x + l->w / 2 - PLAYER_WIDTH / 2;      // center the character on the ladder
				p->mode = MODE_ON_LADDER;                       // start climbing
				return;                                         // the climbing starts next frame
			}
		}
		if (in->jump) {                                         // jump key just pressed
			p->vy = -JUMP_SPEED;                                // start going up
			p->mode = MODE_IN_AIR;                              // gravity will bring it back
			return;                                             // the jump movement starts next frame
		}
		walk(p, in);                                            // Q / D: walk
		if (!standing_on_girder(p)) {                           // walked past the edge of a girder
			p->vy = 0;                                          // start falling from speed 0
			p->mode = MODE_IN_AIR;                              // gravity applies from the next frame
		}
		return;                                                 // done for this frame
	}

	walk(p, in);                                                // --- in the air: Q / D still move ---
	fall(p);                                                    // gravity and landing
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// touches_goal: true if the rectangle of the character overlaps the goal.
bool touches_goal(const Player *p) {      // not static: also used by the rival thread
	return p->x < GOAL.x + GOAL.w && p->x + PLAYER_WIDTH > GOAL.x   // overlap on the columns
	    && p->y < GOAL.y + GOAL.h && p->y + PLAYER_HEIGHT > GOAL.y; // and overlap on the lines
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// Constructor: only stores the shared objects. It runs because the thread
// object is a local variable of game_main (not a global object).
PlayerThread::PlayerThread(GameState *state, Mutex *state_lock, Semaphore *frame) {
	this->state = state;                  // shared game state
	this->state_lock = state_lock;        // mutex protecting it
	this->frame = frame;                  // semaphore released by the timer interrupt
	jump_was_held = false;                // no key held at the start
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// run: body of the player thread.
//   1. P(frame): sleep until the timer interrupt gives the next frame
//      (passive waiting: the thread uses no CPU while it waits).
//   2. read the keyboard (outside the critical section: it is not shared state).
//   3. lock the mutex, move the character, check the goal, unlock:
//      the critical section is short, so the render loop is never blocked long.
//      [ADDED FOR OS PROJECT - FEATURE: Portal] the character moves only
//      while the game is running; after a loss, Enter resets the game.
//   4. when the goal is reached, run() returns and the thread ends
//      (Threads::startme calls thread_exit: state ZOMBIE, then slot EMPTY).
void PlayerThread::run() {
	SerialPort serial;                                          // for the debug message at the end
	while (true) {                                              // one iteration = one frame
		frame->P();                                             // wait for the next frame (WAITING until V)

		PlayerInput in;                                         // keys for this frame
		in.left = keyboard.is_pressed(AZERTY::K_Q);             // Q held
		in.right = keyboard.is_pressed(AZERTY::K_D);            // D held
		in.up = keyboard.is_pressed(AZERTY::K_Z);               // Z held
		in.down = keyboard.is_pressed(AZERTY::K_S);             // S held
		bool jump_held = in.up || keyboard.is_pressed(AZERTY::K_SPACE); // Z or Space held now
		in.jump = jump_held && !jump_was_held;                  // jump only on a new press
		jump_was_held = jump_held;                              // remember for the next frame
		bool enter = keyboard.is_pressed(AZERTY::K_RETURN);     // [ADDED FOR OS PROJECT - FEATURE: Portal] Enter held

		state_lock->lock();                                     // --- start of the critical section ---
		if (state->status == STATUS_PLAYING) {                  // [ADDED FOR OS PROJECT - FEATURE: Portal] move only while playing
			update_player(&state->player, &in);                 // move the character
			if (touches_goal(&state->player))                   // the goal is reached
				state->status = STATUS_WON;                     // the game is over
		} else if ((state->status == STATUS_LOST                // [ADDED FOR OS PROJECT - FEATURE: Portal] lost (hit by a ball)
		            || state->status == STATUS_RIVAL_WON)       // [ADDED FOR OS PROJECT - FEATURE: Rival AI] or the red rival won
		           && enter) {                                  // and Enter pressed
			game_reset(state);                                  // redo the stage: players back on the floor, no ball
		}
		bool won = (state->status == STATUS_WON);               // copy the result before unlocking
		state_lock->unlock();                                   // --- end of the critical section ---

		if (won) {                                              // the game is over
			serial.writeString("game: goal reached, player thread ends\n"); // trace on the serial port
			return;                                             // end of run(): the thread terminates
		}
	}
}
