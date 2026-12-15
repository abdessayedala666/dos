#ifndef PLAYER_H
#define PLAYER_H

#include <sextant/Activity/Threads.h>
#include <sextant/Synchronisation/Mutex/Mutex.h>
#include <sextant/Synchronisation/Semaphore/Semaphore.h>
#include <drivers/Keyboard.h>
#include "GameState.h"

#define WALK_SPEED  2
#define CLIMB_SPEED 2
#define JUMP_SPEED  9
#define GRAVITY     1
#define MAX_FALL_SPEED 6

struct PlayerInput {
	bool left;
	bool right;
	bool up;
	bool down;
	bool jump;
};

void update_player(Player *p, const PlayerInput *in);
bool touches_goal(const Player *p);

class PlayerThread : public Threads {
	GameState *state;
	Mutex *state_lock;
	Semaphore *frame;
	Keyboard keyboard;
	bool jump_was_held;

public:
	PlayerThread(GameState *state, Mutex *state_lock, Semaphore *frame);
	void run();
};

#endif
