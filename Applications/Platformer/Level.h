#ifndef LEVEL_H
#define LEVEL_H

#include "Graphics.h"

struct Rect {
	int x;
	int y;
	int w;
	int h;
};

#define GIRDER_COUNT 5
#define LADDER_COUNT 4

extern const Rect GIRDERS[GIRDER_COUNT];
extern const Rect LADDERS[LADDER_COUNT];
extern const Rect GOAL;
extern const Rect PORTAL;

void draw_level(GameScreen *screen);

#endif
