#include "Level.h"

#define GIRDER_THICKNESS 10
#define RAIL_WIDTH 3
#define RUNG_THICKNESS 2
#define RUNG_SPACING 10

const Rect GIRDERS[GIRDER_COUNT] = {
	{   0, 376, 640, GIRDER_THICKNESS },
	{   0, 296, 560, GIRDER_THICKNESS },
	{  80, 216, 560, GIRDER_THICKNESS },
	{   0, 136, 560, GIRDER_THICKNESS },
	{ 200,  72, 280, GIRDER_THICKNESS },
};

const Rect LADDERS[LADDER_COUNT] = {
	{ 460, 296, 20, 80 },
	{ 140, 216, 20, 80 },
	{ 460, 136, 20, 80 },
	{ 300,  72, 20, 64 },
};

const Rect GOAL = { 400, 44, 28, 28 };

const Rect PORTAL = { 448, 40, 24, 32 };

static void draw_ladder(GameScreen *screen, const Rect *ladder) {
	fill_rect(screen, ladder->x, ladder->y, RAIL_WIDTH, ladder->h, COLOR_LADDER);
	fill_rect(screen, ladder->x + ladder->w - RAIL_WIDTH, ladder->y,
	          RAIL_WIDTH, ladder->h, COLOR_LADDER);
	for (int y = ladder->y + RUNG_SPACING; y < ladder->y + ladder->h; y += RUNG_SPACING)
		fill_rect(screen, ladder->x, y, ladder->w, RUNG_THICKNESS, COLOR_LADDER);
}

void draw_level(GameScreen *screen) {
	for (int i = 0; i < LADDER_COUNT; i++)
		draw_ladder(screen, &LADDERS[i]);

	for (int i = 0; i < GIRDER_COUNT; i++)
		fill_rect(screen, GIRDERS[i].x, GIRDERS[i].y,
		          GIRDERS[i].w, GIRDERS[i].h, COLOR_GIRDER);

	fill_rect(screen, GOAL.x, GOAL.y, GOAL.w, GOAL.h, COLOR_GOAL);

	fill_rect(screen, PORTAL.x, PORTAL.y, PORTAL.w, PORTAL.h, COLOR_PORTAL);
	fill_rect(screen, PORTAL.x + 4, PORTAL.y + 4,
	          PORTAL.w - 8, PORTAL.h - 4, COLOR_PORTAL_INSIDE);
}
