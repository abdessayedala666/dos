// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Level.cpp : level data and level drawing.

#include "Level.h"                        // Rect, tables declarations, draw_level prototype

#define GIRDER_THICKNESS 10               // height of a girder in pixels
#define RAIL_WIDTH 3                      // width of a vertical side rail of a ladder
#define RUNG_THICKNESS 2                  // height of a horizontal ladder rung
#define RUNG_SPACING 10                   // vertical distance between two rungs

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Girders, from the bottom to the top. Each level is 80 pixels above the
// previous one, and the gaps alternate right / left so that obstacles can
// later fall from one girder to the next.
const Rect GIRDERS[GIRDER_COUNT] = {
	{   0, 376, 640, GIRDER_THICKNESS },  // 0: floor, full width
	{   0, 296, 560, GIRDER_THICKNESS },  // 1: gap on the right (x 560..640)
	{  80, 216, 560, GIRDER_THICKNESS },  // 2: gap on the left  (x 0..80)
	{   0, 136, 560, GIRDER_THICKNESS },  // 3: gap on the right (x 560..640)
	{ 200,  72, 280, GIRDER_THICKNESS },  // 4: short top girder holding the goal and the portal (x 200..480)
};

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Ladders: y = top of the upper girder, h = distance down to the top of the
// lower girder, so the player climbs from one walking surface to the next.
const Rect LADDERS[LADDER_COUNT] = {
	{ 460, 296, 20, 80 },                 // 0: floor (376) -> girder 1 (296)
	{ 140, 216, 20, 80 },                 // 1: girder 1 (296) -> girder 2 (216)
	{ 460, 136, 20, 80 },                 // 2: girder 2 (216) -> girder 3 (136)
	{ 300,  72, 20, 64 },                 // 3: girder 3 (136) -> top girder (72)
};

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Goal: a 28x28 square standing on the top girder (its bottom edge is y = 72).
const Rect GOAL = { 400, 44, 28, 28 };

// [ADDED FOR OS PROJECT - FEATURE: Portal]
// Portal: 24x32 frame standing on the top girder (its bottom edge is y = 72),
// just behind the green door. Balls come out of its left side, roll left
// past the door and the top of the last ladder, fall off the top girder,
// then zigzag down through the gaps (right, left, right) and off the floor.
const Rect PORTAL = { 448, 40, 24, 32 };

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// draw_ladder: one ladder = two vertical rails + horizontal rungs.
static void draw_ladder(GameScreen *screen, const Rect *ladder) {
	fill_rect(screen, ladder->x, ladder->y, RAIL_WIDTH, ladder->h, COLOR_LADDER);   // left rail
	fill_rect(screen, ladder->x + ladder->w - RAIL_WIDTH, ladder->y,                // right rail, x position
	          RAIL_WIDTH, ladder->h, COLOR_LADDER);                                 // right rail, size and colour
	for (int y = ladder->y + RUNG_SPACING; y < ladder->y + ladder->h; y += RUNG_SPACING) // one rung every RUNG_SPACING pixels
		fill_rect(screen, ladder->x, y, ladder->w, RUNG_THICKNESS, COLOR_LADDER);   // horizontal rung across the ladder
}

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// draw_level: ladders are drawn first, then the girders on top of them, so
// a ladder looks like it goes through the girder it leads to.
void draw_level(GameScreen *screen) {
	for (int i = 0; i < LADDER_COUNT; i++)                 // for each ladder of the table
		draw_ladder(screen, &LADDERS[i]);                  // draw its rails and rungs

	for (int i = 0; i < GIRDER_COUNT; i++)                 // for each girder of the table
		fill_rect(screen, GIRDERS[i].x, GIRDERS[i].y,      // girder position
		          GIRDERS[i].w, GIRDERS[i].h, COLOR_GIRDER); // girder size and colour

	fill_rect(screen, GOAL.x, GOAL.y, GOAL.w, GOAL.h, COLOR_GOAL); // goal square on the top girder

	// [ADDED FOR OS PROJECT - FEATURE: Portal]
	fill_rect(screen, PORTAL.x, PORTAL.y, PORTAL.w, PORTAL.h, COLOR_PORTAL); // portal frame
	fill_rect(screen, PORTAL.x + 4, PORTAL.y + 4,                   // portal inside, 4 px border
	          PORTAL.w - 8, PORTAL.h - 4, COLOR_PORTAL_INSIDE);     // open at the bottom, darker colour
}
