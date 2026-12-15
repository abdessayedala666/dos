#ifndef PORTAL_H
#define PORTAL_H

#include <sextant/Activity/Threads.h>
#include <sextant/Synchronisation/Mutex/Mutex.h>
#include <sextant/Synchronisation/Semaphore/Semaphore.h>
#include <Applications/Random/random.h>
#include "GameState.h"

#define BALL_SPEED 3

class PortalThread : public Threads {
	GameState *state;
	Mutex *state_lock;
	Semaphore *frame;
	Random random;
	int frames_until_throw;

public:
	PortalThread(GameState *state, Mutex *state_lock, Semaphore *frame);
	void run();
};

#endif
