#ifndef GAMESTATE_H
#define GAMESTATE_H

#define PLAYER_WIDTH  12
#define PLAYER_HEIGHT 24
#define PLAYER_START_X 20
#define PLAYER_START_Y (376 - PLAYER_HEIGHT)
#define RIVAL_START_X 0

enum PlayerMode {
	MODE_ON_GROUND,
	MODE_IN_AIR,
	MODE_ON_LADDER
};

struct Player {
	int x;
	int y;
	int vy;
	PlayerMode mode;
};

#define MAX_BALLS 20
#define BALL_SIZE 10

struct Ball {
	bool active;
	int x;
	int y;
	int vy;
	int dir;
};

enum GameStatus {
	STATUS_PLAYING,
	STATUS_WON,
	STATUS_LOST,
	STATUS_RIVAL_WON
};

struct GameState {
	Player player;
	Player rival;
	GameStatus status;
	Ball balls[MAX_BALLS];
};

void game_reset(GameState *state);

#endif
