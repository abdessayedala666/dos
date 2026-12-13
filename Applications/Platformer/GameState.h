// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// GameState.h : the data shared between the threads of the game.
// Every access to a GameState must be done while holding the game mutex
// (see Game.cpp), because the threads can be preempted at any instruction.

#ifndef GAMESTATE_H                       // include guard: avoid defining things twice
#define GAMESTATE_H                       // mark this header as already included

#define PLAYER_WIDTH  12                  // width of the stick character in pixels
#define PLAYER_HEIGHT 24                  // height of the stick character in pixels
#define PLAYER_START_X 20                 // starting column: left of the floor
#define PLAYER_START_Y (376 - PLAYER_HEIGHT) // starting line: feet on the floor (floor top is y = 376)
#define RIVAL_START_X 0                   // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the red rival starts 20 px behind the human

// What the player is doing; it decides which movements are allowed.
enum PlayerMode {
	MODE_ON_GROUND,                       // standing or walking on a girder
	MODE_IN_AIR,                          // jumping or falling: gravity applies
	MODE_ON_LADDER                        // climbing: no gravity, only up and down
};

// State of the human player.
struct Player {
	int x;                                // column of the left edge of the character
	int y;                                // line of the top edge (the feet are at y + PLAYER_HEIGHT)
	int vy;                               // vertical speed in pixels per frame (negative = going up)
	PlayerMode mode;                      // current mode, see PlayerMode
};

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// Fixed pool of balls (no dynamic allocation during the game). Sized so it
// never fills up: a ball lives ~15.5 s (its whole path down the level) and
// the AI throws at most every 0.8 s, so at most 15.5 / 0.8 = ~20 balls exist.
#define MAX_BALLS 20
#define BALL_SIZE 10                      // a ball fits in a 10x10 box

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// A ball thrown by the AI. Inactive balls are free slots of the pool.
struct Ball {
	bool active;                          // true = on screen, false = free slot
	int x;                                // column of the left edge
	int y;                                // line of the top edge
	int vy;                               // vertical speed in pixels per frame (falling)
	int dir;                              // rolling direction: +1 = right, -1 = left
};

// Global status of the game.
enum GameStatus {
	STATUS_PLAYING,                       // the game is running
	STATUS_WON,                           // the player reached the goal: the game is over
	STATUS_LOST,                          // [ADDED FOR OS PROJECT - FEATURE: Portal] hit by a ball: Enter restarts
	STATUS_RIVAL_WON                      // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the red rival reached the goal first: Enter restarts
};

// Everything the threads share.
struct GameState {
	Player player;                        // the human player
	Player rival;                         // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the red player controlled by the computer
	GameStatus status;                    // playing, won or lost
	Ball balls[MAX_BALLS];                // [ADDED FOR OS PROJECT - FEATURE: Portal] balls of the AI
};

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// Puts the game back to its starting point: both players on the floor, no
// ball, status PLAYING. Used at start-up and when Enter is pressed after a loss.
// The caller must hold the mutex (except at start-up, before the threads exist).
void game_reset(GameState *state);

#endif                                    // end of the include guard
