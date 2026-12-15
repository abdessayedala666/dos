#include "Graphics.h"

void fill_rect(GameScreen *screen, int x, int y, int w, int h, PaletteColor color) {
	int left = x;
	int top = y;
	int right = x + w;
	int bottom = y + h;

	if (left < 0) left = 0;
	if (top < 0) top = 0;
	if (right > SCREEN_WIDTH) right = SCREEN_WIDTH;
	if (bottom > SCREEN_HEIGHT) bottom = SCREEN_HEIGHT;

	if (left >= right || top >= bottom)
		return;

	for (int row = top; row < bottom; row++)
		for (int col = left; col < right; col++)
			screen->paint(col, row, color);
}

struct Glyph {
	char letter;
	unsigned char rows[5];
};

static const Glyph FONT[] = {
	{ 'Y', { 0x11, 0x0A, 0x04, 0x04, 0x04 } },
	{ 'O', { 0x0E, 0x11, 0x11, 0x11, 0x0E } },
	{ 'U', { 0x11, 0x11, 0x11, 0x11, 0x0E } },
	{ 'W', { 0x11, 0x11, 0x15, 0x15, 0x0A } },
	{ 'I', { 0x1F, 0x04, 0x04, 0x04, 0x1F } },
	{ 'N', { 0x11, 0x19, 0x15, 0x13, 0x11 } },
	{ 'L', { 0x10, 0x10, 0x10, 0x10, 0x1F } },
	{ 'S', { 0x0F, 0x10, 0x0E, 0x01, 0x1E } },
	{ 'E', { 0x1F, 0x10, 0x1E, 0x10, 0x1F } },
	{ 'P', { 0x1E, 0x11, 0x1E, 0x10, 0x10 } },
	{ 'R', { 0x1E, 0x11, 0x1E, 0x14, 0x12 } },
	{ 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04 } },
	{ 'D', { 0x1E, 0x11, 0x11, 0x11, 0x1E } },
};

#define FONT_SIZE (sizeof(FONT) / sizeof(FONT[0]))

void draw_text(GameScreen *screen, const char *text, int x, int y, int scale, PaletteColor color) {
	for (; *text != '\0'; text++) {
		for (unsigned int g = 0; g < FONT_SIZE; g++) {
			if (FONT[g].letter != *text) continue;
			for (int row = 0; row < 5; row++)
				for (int col = 0; col < 5; col++)
					if (FONT[g].rows[row] & (0x10 >> col))
						fill_rect(screen, x + col * scale, y + row * scale,
						          scale, scale, color);
		}
		x += 6 * scale;
	}
}
