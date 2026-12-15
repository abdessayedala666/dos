#include "Game.h"
#include "Graphics.h"
#include "Level.h"
#include <drivers/SerialPort.h>
#include <sextant/sprite.h>
#include "GameState.h"
#include "GameTimer.h"
#include "Player.h"
#include <sextant/Synchronisation/Mutex/Mutex.h>
#include <sextant/Synchronisation/Semaphore/Semaphore.h>
#include "Portal.h"
#include "Rival.h"

void game_reset(GameState *state) {
	state->player.x = PLAYER_START_X;
	state->player.y = PLAYER_START_Y;
	state->player.vy = 0;
	state->player.mode = MODE_ON_GROUND;
	state->rival.x = RIVAL_START_X;
	state->rival.y = PLAYER_START_Y;
	state->rival.vy = 0;
	state->rival.mode = MODE_ON_GROUND;
	for (int i = 0; i < MAX_BALLS; i++)
		state->balls[i].active = false;
	state->status = STATUS_PLAYING;
}

static void draw_ball(GameScreen *screen, const Ball *b) {
	fill_rect(screen, b->x + 2, b->y, BALL_SIZE - 4, BALL_SIZE, COLOR_BALL);
	fill_rect(screen, b->x, b->y + 2, BALL_SIZE, BALL_SIZE - 4, COLOR_BALL);
}

static void draw_lose_banner(GameScreen *screen) {
	fill_rect(screen, 160, 150, 320, 110, COLOR_LOSE);
	draw_text(screen, "YOU LOSE", 176, 165, 6, COLOR_TEXT);
	draw_text(screen, "PRESS ENTER", 221, 220, 3, COLOR_TEXT);
}

static void draw_player(GameScreen *screen, const Player *p, PaletteColor color) {
	int x = p->x;
	int y = p->y;
	fill_rect(screen, x + 3, y, 6, 6, color);
	fill_rect(screen, x + 5, y + 6, 2, 10, color);
	fill_rect(screen, x + 1, y + 9, 10, 2, color);
	fill_rect(screen, x + 3, y + 16, 2, 4, color);
	fill_rect(screen, x + 1, y + 20, 2, 4, color);
	fill_rect(screen, x + 7, y + 16, 2, 4, color);
	fill_rect(screen, x + 9, y + 20, 2, 4, color);
}

static void draw_win_banner(GameScreen *screen) {
	fill_rect(screen, 170, 160, 300, 70, COLOR_GOAL);
	draw_text(screen, "YOU WIN", 194, 180, 6, COLOR_TEXT);
}

static void draw_rival_won_banner(GameScreen *screen) {
	fill_rect(screen, 160, 150, 320, 110, COLOR_RIVAL);
	draw_text(screen, "RED WINS", 176, 165, 6, COLOR_TEXT);
	draw_text(screen, "PRESS ENTER", 221, 220, 3, COLOR_TEXT);
}

void game_main() {
	GameScreen screen(SCREEN_WIDTH, SCREEN_HEIGHT);
	SerialPort serial;

	if (!screen.init()) {
		serial.writeString("game: graphics mode unavailable\n");
		while (true)
			asm volatile("hlt");
	}

	palette_vga[COLOR_RIVAL][0] = RIVAL_RED_R;
	palette_vga[COLOR_RIVAL][1] = RIVAL_RED_G;
	palette_vga[COLOR_RIVAL][2] = RIVAL_RED_B;
	screen.set_palette(palette_vga);
	serial.writeString("game: level displayed\n");

	GameState state;
	game_reset(&state);

	Mutex state_lock;
	Semaphore player_frame(0);
	Semaphore portal_frame(0);
	Semaphore rival_frame(0);
	Semaphore render_frame(0);

	PlayerThread player(&state, &state_lock, &player_frame);
	PortalThread portal(&state, &state_lock, &portal_frame);
	RivalThread rival(&state, &state_lock, &rival_frame);
	player.start();
	portal.start();
	rival.start();
	game_timer_start(&player_frame, &portal_frame, &rival_frame, &render_frame);
	serial.writeString("game: player, portal and rival threads started\n");

	while (true) {
		render_frame.P();

		state_lock.lock();
		Player player_copy = state.player;
		Player rival_copy = state.rival;
		GameStatus status_copy = state.status;
		Ball balls_copy[MAX_BALLS];
		for (int i = 0; i < MAX_BALLS; i++)
			balls_copy[i] = state.balls[i];
		state_lock.unlock();

		screen.clear(COLOR_BACKGROUND);
		draw_level(&screen);
		draw_player(&screen, &rival_copy, COLOR_RIVAL);
		draw_player(&screen, &player_copy, COLOR_PLAYER);
		for (int i = 0; i < MAX_BALLS; i++)
			if (balls_copy[i].active)
				draw_ball(&screen, &balls_copy[i]);
		if (status_copy == STATUS_WON)
			draw_win_banner(&screen);
		if (status_copy == STATUS_LOST)
			draw_lose_banner(&screen);
		if (status_copy == STATUS_RIVAL_WON)
			draw_rival_won_banner(&screen);
		screen.swapBuffer();
	}
}
