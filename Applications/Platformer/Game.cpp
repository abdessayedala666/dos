// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Game.cpp : game entry point. Switches to graphics mode, creates the shared
// objects and the threads (player, portal, rival), then runs the render loop.

#include "Game.h"                         // game_main prototype
#include "Graphics.h"                     // GameScreen, screen size, colours, fill_rect, draw_text
#include "Level.h"                        // draw_level
#include <drivers/SerialPort.h>           // debug messages on COM1 (visible in QEMU: View > serial0)
#include <sextant/sprite.h>               // palette_vga: the 256 colour palette of the project
// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
#include "GameState.h"                    // GameState, Player, PLAYER_* constants
#include "GameTimer.h"                    // game_timer_start: frames released by the timer interrupt
#include "Player.h"                       // PlayerThread
#include <sextant/Synchronisation/Mutex/Mutex.h>         // Mutex protecting the game state
#include <sextant/Synchronisation/Semaphore/Semaphore.h> // Semaphore: one per paced thread
// [ADDED FOR OS PROJECT - FEATURE: Portal]
#include "Portal.h"                       // PortalThread: the portal that throws balls
// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
#include "Rival.h"                        // RivalThread: the red player controlled by the computer

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// game_reset: starting point of the stage (declared in GameState.h).
// Called by game_main before the threads exist, and by the player thread
// (mutex held) when Enter is pressed after a loss.
void game_reset(GameState *state) {
	state->player.x = PLAYER_START_X;             // start on the left...
	state->player.y = PLAYER_START_Y;             // ...with the feet on the floor
	state->player.vy = 0;                         // not moving vertically
	state->player.mode = MODE_ON_GROUND;          // standing
	state->rival.x = RIVAL_START_X;               // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the rival starts just behind the human...
	state->rival.y = PLAYER_START_Y;              // ...on the same floor
	state->rival.vy = 0;                          // not moving vertically
	state->rival.mode = MODE_ON_GROUND;           // standing
	for (int i = 0; i < MAX_BALLS; i++)           // for each slot of the ball pool
		state->balls[i].active = false;           // no ball on screen
	state->status = STATUS_PLAYING;               // the game is running
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// draw_ball: a 10x10 ball drawn as a cross of two rectangles (rounded look).
static void draw_ball(GameScreen *screen, const Ball *b) {
	fill_rect(screen, b->x + 2, b->y, BALL_SIZE - 4, BALL_SIZE, COLOR_BALL); // tall part
	fill_rect(screen, b->x, b->y + 2, BALL_SIZE, BALL_SIZE - 4, COLOR_BALL); // wide part
}

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// draw_lose_banner: red box in the middle of the screen with "YOU LOSE" and
// "PRESS ENTER". Text positions: (640 - text width) / 2, letter width = 6 x scale.
static void draw_lose_banner(GameScreen *screen) {
	fill_rect(screen, 160, 150, 320, 110, COLOR_LOSE);          // banner background, centered on 640x400
	draw_text(screen, "YOU LOSE", 176, 165, 6, COLOR_TEXT);     // 8 letters x 36 px = 288 px wide
	draw_text(screen, "PRESS ENTER", 221, 220, 3, COLOR_TEXT);  // 11 letters x 18 px = 198 px wide
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// draw_player: a stick character in the 12x24 box whose top-left corner is (x, y).
// [ADDED FOR OS PROJECT - FEATURE: Rival AI] 'color' added: yellow for the human, red for the rival.
static void draw_player(GameScreen *screen, const Player *p, PaletteColor color) {
	int x = p->x;                                               // left edge of the character box
	int y = p->y;                                               // top edge of the character box
	fill_rect(screen, x + 3, y, 6, 6, color);                   // head: 6x6 square
	fill_rect(screen, x + 5, y + 6, 2, 10, color);              // body: vertical line
	fill_rect(screen, x + 1, y + 9, 10, 2, color);              // arms: horizontal line
	fill_rect(screen, x + 3, y + 16, 2, 4, color);              // left leg, upper part
	fill_rect(screen, x + 1, y + 20, 2, 4, color);              // left leg, lower part (spread outward)
	fill_rect(screen, x + 7, y + 16, 2, 4, color);              // right leg, upper part
	fill_rect(screen, x + 9, y + 20, 2, 4, color);              // right leg, lower part (spread outward)
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// draw_win_banner: green box in the middle of the screen with "YOU WIN".
static void draw_win_banner(GameScreen *screen) {
	fill_rect(screen, 170, 160, 300, 70, COLOR_GOAL);           // banner background, centered on 640x400
	draw_text(screen, "YOU WIN", 194, 180, 6, COLOR_TEXT);      // 7 letters x 36 px = 252 px wide, 30 px high
}

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// draw_rival_won_banner: red box with "RED WINS" and "PRESS ENTER".
static void draw_rival_won_banner(GameScreen *screen) {
	fill_rect(screen, 160, 150, 320, 110, COLOR_RIVAL);         // banner background, centered on 640x400
	draw_text(screen, "RED WINS", 176, 165, 6, COLOR_TEXT);     // 8 letters x 36 px = 288 px wide
	draw_text(screen, "PRESS ENTER", 221, 220, 3, COLOR_TEXT);  // 11 letters x 18 px = 198 px wide
}

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// game_main: the screen is a local variable on purpose. Sextant does not run
// the constructors of global objects, so a global BochsScreen would keep a
// width and height of 0. game_main never returns, so 'screen' stays valid.
// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// The same rule applies to the mutex, the semaphores and the thread object:
// they are created here, and stay alive because game_main never returns.
// game_main runs in thread 0 (the boot thread) and becomes the render loop.
void game_main() {
	GameScreen screen(SCREEN_WIDTH, SCREEN_HEIGHT); // Bochs screen object, 640x400, 8 bits
	SerialPort serial;                              // serial port object for debug messages

	if (!screen.init()) {                           // switch the card to graphics mode; false on failure
		serial.writeString("game: graphics mode unavailable\n"); // explain the failure on the serial port
		while (true)                                // nothing else we can do without a screen
			asm volatile("hlt");                    // sleep the CPU until the next interrupt, forever
	}

	palette_vga[COLOR_RIVAL][0] = RIVAL_RED_R;      // [ADDED FOR OS PROJECT - FEATURE: Rival AI] entry 255 becomes bright red: red part
	palette_vga[COLOR_RIVAL][1] = RIVAL_RED_G;      // green part
	palette_vga[COLOR_RIVAL][2] = RIVAL_RED_B;      // blue part (done before set_palette so the card gets it)
	screen.set_palette(palette_vga);                // load our 256 colours into the graphics card
	serial.writeString("game: level displayed\n");  // tell the serial console that we reached this point

	// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
	GameState state;                                // the shared game state
	game_reset(&state);                             // [ADDED FOR OS PROJECT - FEATURE: Portal] both players on the floor, no ball, playing

	Mutex state_lock;                               // protects 'state' (a semaphore initialised to 1)
	Semaphore player_frame(0);                      // frames for the player thread (0: wait for the first one)
	Semaphore portal_frame(0);                      // [ADDED FOR OS PROJECT - FEATURE: Portal] frames for the portal thread
	Semaphore rival_frame(0);                       // [ADDED FOR OS PROJECT - FEATURE: Rival AI] frames for the rival thread
	Semaphore render_frame(0);                      // frames for this render loop

	PlayerThread player(&state, &state_lock, &player_frame); // the human player thread
	PortalThread portal(&state, &state_lock, &portal_frame); // [ADDED FOR OS PROJECT - FEATURE: Portal] the thread that throws balls
	RivalThread rival(&state, &state_lock, &rival_frame);    // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the red computer player thread
	player.start();                                 // create the kernel thread: READY, runs at its turn
	portal.start();                                 // [ADDED FOR OS PROJECT - FEATURE: Portal] create the portal kernel thread
	rival.start();                                  // [ADDED FOR OS PROJECT - FEATURE: Rival AI] create the rival kernel thread
	game_timer_start(&player_frame, &portal_frame, &rival_frame, &render_frame); // the timer interrupt now releases a frame every 20 ms
	serial.writeString("game: player, portal and rival threads started\n"); // trace on the serial port

	// Render loop, one iteration per frame.
	while (true) {
		render_frame.P();                           // wait for the next frame (passive waiting)

		state_lock.lock();                          // --- start of the critical section ---
		Player player_copy = state.player;          // copy of the player (5 integers, no memcpy needed)
		Player rival_copy = state.rival;            // [ADDED FOR OS PROJECT - FEATURE: Rival AI] copy of the rival
		GameStatus status_copy = state.status;      // copy of the status
		Ball balls_copy[MAX_BALLS];                 // [ADDED FOR OS PROJECT - FEATURE: Portal] copy of the balls
		for (int i = 0; i < MAX_BALLS; i++)         // one ball at a time (small struct, no memcpy needed)
			balls_copy[i] = state.balls[i];         // copy this ball
		state_lock.unlock();                        // --- end of the critical section ---
		// Drawing takes much longer than copying: it is done on the copy,
		// outside the lock, so the player thread is never blocked by it.

		screen.clear(COLOR_BACKGROUND);             // fill the hidden page with the background colour
		draw_level(&screen);                        // draw ladders, girders and goal in the hidden page
		draw_player(&screen, &rival_copy, COLOR_RIVAL);   // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the red rival, drawn first so the human stays on top
		draw_player(&screen, &player_copy, COLOR_PLAYER); // draw the stick character at its current position
		for (int i = 0; i < MAX_BALLS; i++)         // [ADDED FOR OS PROJECT - FEATURE: Portal] for each slot of the pool
			if (balls_copy[i].active)               // only the balls on screen
				draw_ball(&screen, &balls_copy[i]); // draw it
		if (status_copy == STATUS_WON)              // the player reached the goal
			draw_win_banner(&screen);               // show the end of the game
		if (status_copy == STATUS_LOST)             // [ADDED FOR OS PROJECT - FEATURE: Portal] hit by a ball
			draw_lose_banner(&screen);              // show "YOU LOSE / PRESS ENTER"
		if (status_copy == STATUS_RIVAL_WON)        // [ADDED FOR OS PROJECT - FEATURE: Rival AI] the rival reached the goal first
			draw_rival_won_banner(&screen);         // show "RED WINS / PRESS ENTER"
		screen.swapBuffer();                        // show the hidden page (double buffering, no flicker)
	}
}
