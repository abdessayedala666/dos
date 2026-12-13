// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Graphics.h : screen type, screen size, colours and the clipped rectangle
// drawing helper shared by every part of the game that draws something.

#ifndef GRAPHICS_H                       // include guard: avoid defining things twice
#define GRAPHICS_H                       // mark this header as already included

#include <drivers/BochsScreen.h>         // Bochs VBE graphics driver provided by the base project

typedef BochsScreen<Indexed8> GameScreen; // our screen: Bochs driver in 8 bits (palette) mode
typedef Indexed8::Pixel PaletteColor;     // a colour = one byte = an index in the 256 colour palette

#define SCREEN_WIDTH  640                 // horizontal resolution in pixels
#define SCREEN_HEIGHT 400                 // vertical resolution in pixels

// Palette indices (palette_vga, sextant/sprite.cpp: index = hue * 16 + luminance)
#define COLOR_BACKGROUND 0                // black (RGB 0,0,0) [ADDED FOR OS PROJECT - FEATURE: Rival AI] was 144, dark blue
#define COLOR_GIRDER     38               // orange brown   (RGB 37,22,2)
#define COLOR_LADDER     12               // light grey     (RGB 50,50,50)
#define COLOR_GOAL       202              // green          (RGB 29,51,31)

// Fills the rectangle (x, y, w, h) with 'color' in the hidden page of 'screen'.
// The parts outside the screen are cut off (clipping), so a wrong coordinate
// can never write outside the video memory (protection against buffer overflow).
void fill_rect(GameScreen *screen, int x, int y, int w, int h, PaletteColor color);

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
#define COLOR_PLAYER 30                   // light yellow (RGB 63,60,32): the stick character
#define COLOR_TEXT   15                   // white (RGB 63,63,63): banner text

// [ADDED FOR OS PROJECT - FEATURE: Portal]
#define COLOR_BALL          92            // pink (RGB 63,40,56): balls thrown by the AI
#define COLOR_PORTAL        104           // light purple (RGB 41,24,53): portal frame
#define COLOR_PORTAL_INSIDE 100           // dark purple (RGB 24,8,36): portal inside
#define COLOR_LOSE          70            // dark red (RGB 40,16,23): "YOU LOSE" banner

// [ADDED FOR OS PROJECT - FEATURE: Rival AI]
// The palette has no bright red, so game_main overwrites entry 255 (not used
// by the game) with this colour before loading the palette into the card.
#define COLOR_RIVAL 255                   // palette entry used for the red rival
#define RIVAL_RED_R 63                    // its red component   (0..63)
#define RIVAL_RED_G 8                     // its green component (0..63)
#define RIVAL_RED_B 8                     // its blue component  (0..63)

// Writes 'text' with big block letters (5x5 squares of 'scale' pixels each),
// top-left corner at (x, y). There is no font in graphics mode, so only the
// letters used by the game exist (see FONT in Graphics.cpp); others are skipped.
void draw_text(GameScreen *screen, const char *text, int x, int y, int scale, PaletteColor color);

#endif                                    // end of the include guard
