// [ADDED FOR OS PROJECT - FEATURE: Portal]
// Portal.cpp : decisions of the portal (when to throw), ball movement, hit detection.
// [ADDED FOR OS PROJECT - FEATURE: Rival AI] renamed from AIPlayer.cpp: the
// computer-controlled player is now the red rival (Rival.cpp); the portal is
// the hazard of the level, run by its own thread.

#include "Portal.h"                       // PortalThread, BALL_SPEED, GameState
#include "Player.h"                       // GRAVITY, MAX_FALL_SPEED (balls fall like the player)
#include "Level.h"                        // GIRDERS, PORTAL
#include "Graphics.h"                     // SCREEN_WIDTH
#include <drivers/SerialPort.h>           // debug messages when a player is hit

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// ball_on_girder: true if the bottom of the ball is exactly on top of a
// girder and the middle of the ball is above it.
static bool ball_on_girder(const Ball *b) {
	int middle = b->x + BALL_SIZE / 2;                          // middle column of the ball
	for (int i = 0; i < GIRDER_COUNT; i++) {                    // look at every girder
		const Rect *g = &GIRDERS[i];                            // current girder
		if (b->y + BALL_SIZE == g->y                            // bottom of the ball on its top surface
		    && middle >= g->x && middle < g->x + g->w)          // and middle above it
			return true;                                        // the ball rolls on this girder
	}
	return false;                                               // nothing under the ball: it falls
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// move_ball: one frame of a ball.
//   on a girder : rolls in its direction.
//   otherwise   : falls straight down (gravity); when it lands on a girder it
//                 reverses its direction. With the gaps of the level this
//                 makes it zigzag down: left on the top girder, then right,
//                 left, right, and left on the floor.
// A ball that leaves the screen frees its slot. The "below the screen" test
// matters: at the left end of the floor a ball loses its ground while still
// partly visible, falls forever, and would otherwise never free its slot
// (the pool then fills up and the AI can no longer throw).
static void move_ball(Ball *b) {
	if (ball_on_girder(b)) {                                    // rolling
		b->x += b->dir * BALL_SPEED;                            // move 3 px left or right
	} else {                                                    // falling
		b->vy += GRAVITY;                                       // gravity accelerates downward
		if (b->vy > MAX_FALL_SPEED) b->vy = MAX_FALL_SPEED;     // limit the falling speed
		int middle = b->x + BALL_SIZE / 2;                      // middle column of the ball
		int old_bottom = b->y + BALL_SIZE;                      // bottom before the move
		int new_bottom = old_bottom + b->vy;                    // bottom after the move
		for (int i = 0; i < GIRDER_COUNT; i++) {                // look at every girder
			const Rect *g = &GIRDERS[i];                        // current girder
			if (middle >= g->x && middle < g->x + g->w          // ball above this girder
			    && old_bottom <= g->y && new_bottom >= g->y) {  // bottom crosses its top during this frame
				new_bottom = g->y;                              // put the ball exactly on the girder
				b->vy = 0;                                      // stop falling
				b->dir = -b->dir;                               // roll back the other way
				break;                                          // no need to look further
			}
		}
		b->y = new_bottom - BALL_SIZE;                          // store the new position (top edge)
	}
	if (b->x + BALL_SIZE < 0 || b->x > SCREEN_WIDTH             // completely out of the screen on a side
	    || b->y > SCREEN_HEIGHT)                                // or below it (fell off the end of the floor)
		b->active = false;                                      // free the slot of the pool
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// throw_ball: takes a free slot of the pool and puts a ball at the left of
// the portal, rolling left. MAX_BALLS is sized so a free slot always exists
// (see GameState.h); the check only protects the array if that ever changes.
static void throw_ball(GameState *s) {
	for (int i = 0; i < MAX_BALLS; i++) {                       // look for a free slot
		Ball *b = &s->balls[i];                                 // current slot
		if (b->active) continue;                                // used: try the next one
		b->active = true;                                       // the slot is now used
		b->x = PORTAL.x - BALL_SIZE;                            // just left of the portal
		b->y = PORTAL.y + PORTAL.h - BALL_SIZE;                 // bottom of the ball on the top girder
		b->vy = 0;                                              // not falling
		b->dir = -1;                                            // rolling left (towards the last ladder)
		return;                                                 // one ball per throw
	}
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// ball_hits_player: rectangle overlap between a ball and the character.
// The tips of the arms (2 px on each side) do not count, so a jump started
// a bit late or early still clears the ball (about 8 frames of margin).
#define HIT_INSET 2                                                 // pixels ignored on each side of the character
static bool ball_hits_player(const Ball *b, const Player *p) {
	int left = p->x + HIT_INSET;                                    // left edge of the body
	int right = p->x + PLAYER_WIDTH - HIT_INSET;                    // right edge of the body
	return b->x < right && b->x + BALL_SIZE > left                  // overlap on the columns
	    && b->y < p->y + PLAYER_HEIGHT && b->y + BALL_SIZE > p->y;  // and overlap on the lines
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// next_delay: the decision rule of the portal, in frames (50 frames = 1 second).
// Random delay so the throws cannot be predicted; shorter once the human
// player is on girder 2 or higher (feet at y <= 216), so the portal gets more
// aggressive as the player gets closer to the goal.
static int next_delay(Random *random, const Player *p) {
	if (p->y + PLAYER_HEIGHT <= GIRDERS[2].y)                   // player high up (girder 2, 3 or top)
		return 40 + random->nextInt(50);                        // 0.8 to 1.8 seconds
	return 60 + random->nextInt(90);                            // 1.2 to 3 seconds
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// Constructor: only stores the shared objects (the object is a local of game_main).
PortalThread::PortalThread(GameState *state, Mutex *state_lock, Semaphore *frame) {
	this->state = state;                  // shared game state
	this->state_lock = state_lock;        // mutex protecting it
	this->frame = frame;                  // semaphore released by the timer interrupt
	frames_until_throw = 50;              // first ball after 1 second
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// run: body of the portal thread, same structure as the player thread:
//   1. P(frame): sleep until the timer interrupt gives the next frame.
//   2. lock the mutex; if the game is running: decide to throw, move the
//      balls, check the hits; unlock.
//        - a ball hits the human -> STATUS_LOST (Enter restarts);
//        - a ball hits the red rival -> the rival goes back to its start.
//      Hits are detected only here, so one hit is counted exactly once.
//      While the game is not running, the portal does nothing.
//   3. when the human has won, run() returns and the thread ends.
void PortalThread::run() {
	SerialPort serial;                                          // for the debug messages on a hit
	while (true) {                                              // one iteration = one frame
		frame->P();                                             // wait for the next frame (WAITING until V)

		state_lock->lock();                                     // --- start of the critical section ---
		bool hit = false;                                       // did a ball hit the human this frame?
		bool rival_hit = false;                                 // [ADDED FOR OS PROJECT - FEATURE: Rival AI] did a ball hit the rival?
		if (state->status == STATUS_PLAYING) {                  // the portal only plays while the game runs
			frames_until_throw = frames_until_throw - 1;        // one frame closer to the next throw
			if (frames_until_throw <= 0) {                      // time to throw
				throw_ball(state);                              // a new ball comes out of the portal
				frames_until_throw = next_delay(&random, &state->player); // choose the next delay
			}
			for (int i = 0; i < MAX_BALLS; i++) {               // for each slot of the pool
				Ball *b = &state->balls[i];                     // current ball
				if (!b->active) continue;                       // free slot: nothing to move
				move_ball(b);                                   // roll or fall for one frame
				if (b->active && ball_hits_player(b, &state->player)) // the ball touches the human
					hit = true;                                 // the human is dead
				if (b->active && ball_hits_player(b, &state->rival))  // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the ball touches the rival
					rival_hit = true;                           // the rival will restart
			}
			if (rival_hit) {                                    // [ADDED FOR OS PROJECT - FEATURE: Rival AI] rival hit: back to its start
				state->rival.x = RIVAL_START_X;                 // start column of the rival
				state->rival.y = PLAYER_START_Y;                // feet on the floor
				state->rival.vy = 0;                            // not moving vertically
				state->rival.mode = MODE_ON_GROUND;             // standing
			}
			if (hit)                                            // at least one ball hit the human
				state->status = STATUS_LOST;                    // the game is lost (Enter restarts)
		}
		bool won = (state->status == STATUS_WON);               // copy the result before unlocking
		state_lock->unlock();                                   // --- end of the critical section ---

		if (hit)                                                // traces outside the critical section
			serial.writeString("game: player hit by a ball\n"); // message on the serial port
		if (rival_hit)                                          // [ADDED FOR OS PROJECT - FEATURE: Rival AI]
			serial.writeString("game: rival hit by a ball, back to start\n"); // message on the serial port
		if (won) {                                              // the game is over for good
			serial.writeString("game: portal thread ends\n");   // trace on the serial port
			return;                                             // end of run(): the thread terminates
		}
	}
}
