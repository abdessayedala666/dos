// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// Graphics.cpp : drawing helpers built on top of the Bochs driver.

#include "Graphics.h"                     // GameScreen, PaletteColor, SCREEN_WIDTH/HEIGHT, prototype

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
// fill_rect: the driver only offers squares (plot_square) and does not check
// coordinates; this function draws any rectangle and clips it to the screen.
void fill_rect(GameScreen *screen, int x, int y, int w, int h, PaletteColor color) {
	int left = x;                         // first column of the rectangle
	int top = y;                          // first line of the rectangle
	int right = x + w;                    // column just after the last one
	int bottom = y + h;                   // line just after the last one

	if (left < 0) left = 0;               // cut what is left of the screen
	if (top < 0) top = 0;                 // cut what is above the screen
	if (right > SCREEN_WIDTH) right = SCREEN_WIDTH;     // cut what is right of the screen
	if (bottom > SCREEN_HEIGHT) bottom = SCREEN_HEIGHT; // cut what is below the screen

	if (left >= right || top >= bottom)   // nothing left to draw (fully off-screen or empty)
		return;                           // so we stop here without touching the memory

	for (int row = top; row < bottom; row++)        // for each line of the clipped rectangle
		for (int col = left; col < right; col++)    // for each column of that line
			screen->paint(col, row, color);         // write the pixel in the hidden page
}

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// A letter of the block font: 5 lines of 5 bits, bit 4 = leftmost column.
struct Glyph {
	char letter;                          // the character this glyph draws
	unsigned char rows[5];                // one 5-bit mask per line, top to bottom
};

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// Only the letters the game writes. Constant table filled at build time.
static const Glyph FONT[] = {
	{ 'Y', { 0x11, 0x0A, 0x04, 0x04, 0x04 } },  // 10001 01010 00100 00100 00100
	{ 'O', { 0x0E, 0x11, 0x11, 0x11, 0x0E } },  // 01110 10001 10001 10001 01110
	{ 'U', { 0x11, 0x11, 0x11, 0x11, 0x0E } },  // 10001 10001 10001 10001 01110
	{ 'W', { 0x11, 0x11, 0x15, 0x15, 0x0A } },  // 10001 10001 10101 10101 01010
	{ 'I', { 0x1F, 0x04, 0x04, 0x04, 0x1F } },  // 11111 00100 00100 00100 11111
	{ 'N', { 0x11, 0x19, 0x15, 0x13, 0x11 } },  // 10001 11001 10101 10011 10001
	// [ADDED FOR OS PROJECT - FEATURE: Portal] letters of "YOU LOSE" and "PRESS ENTER"
	{ 'L', { 0x10, 0x10, 0x10, 0x10, 0x1F } },  // 10000 10000 10000 10000 11111
	{ 'S', { 0x0F, 0x10, 0x0E, 0x01, 0x1E } },  // 01111 10000 01110 00001 11110
	{ 'E', { 0x1F, 0x10, 0x1E, 0x10, 0x1F } },  // 11111 10000 11110 10000 11111
	{ 'P', { 0x1E, 0x11, 0x1E, 0x10, 0x10 } },  // 11110 10001 11110 10000 10000
	{ 'R', { 0x1E, 0x11, 0x1E, 0x14, 0x12 } },  // 11110 10001 11110 10100 10010
	{ 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04 } },  // 11111 00100 00100 00100 00100
	{ 'D', { 0x1E, 0x11, 0x11, 0x11, 0x1E } },  // 11110 10001 10001 10001 11110 [ADDED FOR OS PROJECT - FEATURE: Rival AI] for "RED WINS"
};

#define FONT_SIZE (sizeof(FONT) / sizeof(FONT[0])) // number of letters in the table

// [ADDED FOR OS PROJECT - FEATURE: Player Movement]
// draw_text: for each character, find its glyph and draw one square per bit set.
void draw_text(GameScreen *screen, const char *text, int x, int y, int scale, PaletteColor color) {
	for (; *text != '\0'; text++) {                             // for each character of the string
		for (unsigned int g = 0; g < FONT_SIZE; g++) {          // look for its glyph in the font
			if (FONT[g].letter != *text) continue;              // not this one, try the next glyph
			for (int row = 0; row < 5; row++)                   // for each of the 5 lines
				for (int col = 0; col < 5; col++)               // for each of the 5 columns
					if (FONT[g].rows[row] & (0x10 >> col))      // bit set: this square is part of the letter
						fill_rect(screen, x + col * scale, y + row * scale, // square position
						          scale, scale, color);                    // square size and colour
		}
		x += 6 * scale;                                         // next letter: 5 columns + 1 column of space
	}
}
