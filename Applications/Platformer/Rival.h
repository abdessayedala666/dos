// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// Rival.h : the thread of the red rival, the second player of the game,
// controlled by the computer. It races the human to the goal with the same
// movement rules: each frame it chooses "virtual keys" (a PlayerInput) and
// gives them to update_player, exactly like the human's real keys.

#ifndef RIVAL_H                           // include guard: avoid defining things twice
#define RIVAL_H                           // mark this header as already included

#include <sextant/Activity/Threads.h>     // Threads: base class of every thread (start / run)
#include <sextant/Synchronisation/Mutex/Mutex.h>         // Mutex protecting the game state
#include <sextant/Synchronisation/Semaphore/Semaphore.h> // Semaphore released every frame by the timer
#include <Applications/Random/random.h>   // Random: pseudo-random numbers (kept from the base project)
#include "GameState.h"                    // GameState, Player

class RivalThread : public Threads {
	GameState *state;                     // shared game state (protected by state_lock)
	Mutex *state_lock;                    // mutex to take before touching *state
	Semaphore *frame;                     // released by the timer interrupt every 20 ms
	Random random;                        // randomness of the jump decisions

public:
	RivalThread(GameState *state, Mutex *state_lock, Semaphore *frame); // stores the shared objects
	void run();                           // body of the thread (called by Threads::start)
};

#endif                                    // end of the include guard
