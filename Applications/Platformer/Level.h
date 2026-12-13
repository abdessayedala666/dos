// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Level.h : description of the level (girders, ladders, goal) as constant
// tables of rectangles, and the function that draws it. The same tables will
// later be used for collisions, so the level is described in one place only.

#ifndef LEVEL_H                           // include guard: avoid defining things twice
#define LEVEL_H                           // mark this header as already included

#include "Graphics.h"                     // GameScreen type used by draw_level

// A rectangle in screen coordinates (pixels, origin at the top-left corner).
// Plain struct without constructor: the constant tables below are filled in
// by the compiler, which matters because Sextant never runs global constructors.
struct Rect {
	int x;                                // column of the left edge
	int y;                                // line of the top edge
	int w;                                // width in pixels
	int h;                                // height in pixels
};

#define GIRDER_COUNT 5                    // number of girders (floor + 3 levels + top)
#define LADDER_COUNT 4                    // number of ladders (one between two girders)

extern const Rect GIRDERS[GIRDER_COUNT];  // platforms the player can stand on (Level.cpp)
extern const Rect LADDERS[LADDER_COUNT];  // ladders, from the top of the upper girder to the top of the lower one
extern const Rect GOAL;                   // zone to reach to win, on the top girder
extern const Rect PORTAL;                 // [ADDED FOR OS PROJECT - FEATURE: Portal] where the AI throws its balls from (top girder, behind the goal)

// Draws the whole level (ladders, girders, goal) in the hidden page of 'screen'.
void draw_level(GameScreen *screen);

#endif                                    // end of the include guard
