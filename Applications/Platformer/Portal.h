// [ADDED FOR OS PROJECT - FEATURE: Portal]
// Portal.h : the thread of the portal (the hazard of the level). Once per
// frame it decides when to throw a ball from the portal, moves the balls,
// and detects when a ball hits one of the two players.

#ifndef PORTAL_H                        // include guard: avoid defining things twice
#define PORTAL_H                        // mark this header as already included

#include <sextant/Activity/Threads.h>     // Threads: base class of every thread (start / run)
#include <sextant/Synchronisation/Mutex/Mutex.h>         // Mutex protecting the game state
#include <sextant/Synchronisation/Semaphore/Semaphore.h> // Semaphore released every frame by the timer
#include <Applications/Random/random.h>   // Random: pseudo-random numbers (kept from the base project)
#include "GameState.h"                    // GameState, Ball

#define BALL_SPEED 3                      // rolling speed: 3 pixels per frame (150 pixels per second)

class PortalThread : public Threads {
	GameState *state;                     // shared game state (protected by state_lock)
	Mutex *state_lock;                    // mutex to take before touching *state
	Semaphore *frame;                     // released by the timer interrupt every 20 ms
	Random random;                        // source of the random delays between two throws
	int frames_until_throw;               // countdown (in frames) before the next ball

public:
	PortalThread(GameState *state, Mutex *state_lock, Semaphore *frame); // stores the shared objects
	void run();                           // body of the thread (called by Threads::start)
};

#endif                                    // end of the include guard
