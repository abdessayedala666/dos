// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Game.h : entry point of the game, called by Sextant_main once the kernel
// (interrupts, memory, threads, scheduler, PCI) is initialised.

#ifndef GAME_H                            // include guard: avoid defining things twice
#define GAME_H                            // mark this header as already included

// Starts the game. Never returns: the objects it creates on its stack must
// stay alive as long as the game runs.
void game_main();

#endif                                    // end of the include guard
