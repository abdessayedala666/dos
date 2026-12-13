// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// Player.h : the thread of the human player. Once per frame it reads the
// keyboard, moves the character (walk, jump, gravity, ladders) in the shared
// game state, and detects when the goal is reached.

#ifndef PLAYER_H                          // include guard: avoid defining things twice
#define PLAYER_H                          // mark this header as already included

#include <sextant/Activity/Threads.h>     // Threads: base class of every thread (start / run)
#include <sextant/Synchronisation/Mutex/Mutex.h>         // Mutex protecting the game state
#include <sextant/Synchronisation/Semaphore/Semaphore.h> // Semaphore released every frame by the timer
#include <drivers/Keyboard.h>             // Keyboard::is_pressed and AZERTY scancodes
#include "GameState.h"                    // GameState, Player

#define WALK_SPEED  2                     // horizontal speed: 2 pixels per frame (100 pixels per second)
#define CLIMB_SPEED 2                     // ladder speed: 2 pixels per frame
#define JUMP_SPEED  9                     // initial upward speed of a jump (pixels per frame): ~36 px high, enough to jump over a ball
#define GRAVITY     1                     // speed added downward every frame while in the air
#define MAX_FALL_SPEED 6                  // maximum downward speed (smaller than a girder: no tunnelling)

// Keys read at the beginning of a frame (read outside the mutex).
// [ADDED FOR OS PROJECT - FEATURE: Rival AI] moved here from Player.cpp: the
// red rival fills the same structure with "virtual keys" it decides itself.
struct PlayerInput {
	bool left;                            // Q held: walk left
	bool right;                           // D held: walk right
	bool up;                              // Z held: climb up
	bool down;                            // S held: climb down
	bool jump;                            // Z or Space just pressed (not held since the last frame)
};

// [ADDED FOR OS PROJECT - FEATURE: Rival AI] shared with the rival thread
// (same movement rules for both players): one frame of movement, and the goal test.
void update_player(Player *p, const PlayerInput *in);
bool touches_goal(const Player *p);

class PlayerThread : public Threads {
	GameState *state;                     // shared game state (protected by state_lock)
	Mutex *state_lock;                    // mutex to take before touching *state
	Semaphore *frame;                     // released by the timer interrupt every 20 ms
	Keyboard keyboard;                    // access to the keys currently held down
	bool jump_was_held;                   // jump key state at the previous frame (to jump once per press)

public:
	PlayerThread(GameState *state, Mutex *state_lock, Semaphore *frame); // stores the shared objects
	void run();                           // body of the thread (called by Threads::start)
};

#endif                                    // end of the include guard
