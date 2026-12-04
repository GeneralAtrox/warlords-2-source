#ifndef WARLORDS2_CLASSIC_FONT_H
#define WARLORDS2_CLASSIC_FONT_H

#include <stdint.h>

/* Classic's bitmap fonts: NAME.FNT is a packed picture holding the glyph
 * sheet, NAME.FIN gives the character range, cell height, each glyph's
 * drawn width and its advance. Glyphs are copied as drawn in the sheet
 * (body and dark fringe), skipping the key colour 3. START.EXE 0x4c98,
 * 0x9bc3, 0x9eea, 0xa491, 0xa4e2; see docs/OPENING.md. */

enum { W2C_FONT_GLYPHS = 96 };

typedef struct {
    int count, first, height;
    int sheet_width;
    uint8_t width[W2C_FONT_GLYPHS], advance[W2C_FONT_GLYPHS];
    int16_t x[W2C_FONT_GLYPHS], y[W2C_FONT_GLYPHS];
    uint8_t *pixels;          /* sheet, one byte per pixel */
} W2cFont;

/* NAME without extension, e.g. "CHANCE36", from the installation root. */
int w2c_loadFont(W2cFont *font, const char *install, const char *name);
void w2c_freeFont(W2cFont *font);
int w2c_textWidth(const W2cFont *font, const char *text, int length);
/* Draws with y at the top of the cell; returns the x after the text. */
int w2c_drawText(const W2cFont *font, uint8_t *pixels, int width, int height, int x, int y,
                 const char *text, int length);

/* A text page (.GFX): #H heading font, #T text font, #C(xxx,yyy)|text|
 * centred, #L left, #R right-aligned, #F colour (ignored), #E end.
 * Coordinates are relative to (ox, oy). START.EXE 0x5fe9. */
int w2c_drawTextPage(const char *path, const W2cFont *heading, const W2cFont *text,
                     uint8_t *pixels, int width, int height, int ox, int oy);

#endif
