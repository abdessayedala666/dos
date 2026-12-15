#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <drivers/BochsScreen.h>

typedef BochsScreen<Indexed8> GameScreen;
typedef Indexed8::Pixel PaletteColor;

#define SCREEN_WIDTH  640
#define SCREEN_HEIGHT 400

#define COLOR_BACKGROUND 0
#define COLOR_GIRDER     38
#define COLOR_LADDER     12
#define COLOR_GOAL       202

void fill_rect(GameScreen *screen, int x, int y, int w, int h, PaletteColor color);

#define COLOR_PLAYER 30
#define COLOR_TEXT   15

#define COLOR_BALL          92
#define COLOR_PORTAL        104
#define COLOR_PORTAL_INSIDE 100
#define COLOR_LOSE          70

#define COLOR_RIVAL 255
#define RIVAL_RED_R 63
#define RIVAL_RED_G 8
#define RIVAL_RED_B 8

void draw_text(GameScreen *screen, const char *text, int x, int y, int scale, PaletteColor color);

#endif
