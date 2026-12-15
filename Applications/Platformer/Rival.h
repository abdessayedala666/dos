#ifndef RIVAL_H
#define RIVAL_H

#include <sextant/Activity/Threads.h>
#include <sextant/Synchronisation/Mutex/Mutex.h>
#include <sextant/Synchronisation/Semaphore/Semaphore.h>
#include <Applications/Random/random.h>
#include "GameState.h"

class RivalThread : public Threads {
	GameState *state;
	Mutex *state_lock;
	Semaphore *frame;
	Random random;

public:
	RivalThread(GameState *state, Mutex *state_lock, Semaphore *frame);
	void run();
};

#endif
