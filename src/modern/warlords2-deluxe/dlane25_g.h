#ifndef WARLORDS2_DELUXE_DLANE25_G_H
#define WARLORDS2_DELUXE_DLANE25_G_H

#include <stdint.h>

/* Lane 25 group g: the formatted text box of Deluxe 2.2.4 segment bf0b (startup quotes, reports and help
   pages). The box is one 0x165-byte record, read through a far pointer:
     0x000 source: 0 and 2-4 a file, 1 text held in the box from 0x002, 5 a far text pointer at 0x002
     0x001 coded (every character is stored inverted)   0x006 index into far text   0x0a2 file handle
     0x102 index into held text   0x104..0x10a box x, y, width, height   0x10c/0x10e line left and right
     0x110/0x112 lines that narrow the left or right edge   0x114 line y   0x116 alignment (0 left, 1 right,
     2 justified, 3 centred)   0x117 font   0x119 a word put back for the next line (32 bytes)   0x139 page ended
     0x13a..0x140 colours   0x142 line spacing   0x143 hot spot count   0x145 far pointer to 33-byte hot spots
     (x, y, width, height, a 25-byte name)   0x149..0x153 carried tag codes   0x157 page count   0x159 page
     0x15b first font   0x15d..0x163 first colours */
enum {
    L25G_SOURCE = 0x000, L25G_CODED = 0x001, L25G_HELD = 0x002, L25G_FAR_INDEX = 0x006, L25G_FILE = 0x0a2,
    L25G_HELD_INDEX = 0x102, L25G_X = 0x104, L25G_Y = 0x106, L25G_WIDTH = 0x108, L25G_HEIGHT = 0x10a,
    L25G_LEFT = 0x10c, L25G_RIGHT = 0x10e, L25G_LEFT_UNTIL = 0x110, L25G_RIGHT_UNTIL = 0x112, L25G_LINE_Y = 0x114,
    L25G_ALIGN = 0x116, L25G_FONT = 0x117, L25G_PENDING = 0x119, L25G_ENDED = 0x139, L25G_COLOURS = 0x13a,
    L25G_SPACING = 0x142, L25G_SPOT_COUNT = 0x143, L25G_SPOTS = 0x145, L25G_CARRIED = 0x149, L25G_PAGES = 0x157,
    L25G_PAGE = 0x159, L25G_FIRST_FONT = 0x15b, L25G_FIRST_COLOURS = 0x15d
};
enum { L25G_SOURCE_HELD = 1, L25G_SOURCE_FAR = 5, L25G_SPOT_SIZE = 0x21, L25G_SPOT_NAME = 8 };

/* dlane25_g_reader.c: text is the block the far text pointer (0x002) names, ctype Borland's _ctype
   table from ds:0x6f3f (256 bytes, so that ctype[c + 0x80] is the entry for signed character c), spots the
   block the hot spot pointer (0x145) names. */
uint8_t w2d_readTextWord(uint8_t *box, uint8_t *word, const uint8_t *text, const uint8_t *ctype);
int16_t w2d_textTagCode(const uint8_t *word);
uint8_t w2d_textSpotAt(const uint8_t *box, int16_t x, int16_t y, uint8_t *name, const uint8_t *spots);

/* dlane25_g_layout.c: flags ds:0x6cdc (drawing) and ds:0x6cdd (lines move down), space ds:0x6d09, spots as
   above, work 0x218 bytes of the original's frame (left all zero). */
uint8_t w2d_layoutTextLine(uint8_t *box, const uint8_t *flags, const uint8_t *space, uint8_t *spots, uint8_t *work);

/* dlane25_g_pages.c: drawing is ds:0x6cdc (0 while pages are only laid out), dialogs ds:0x37e2. */
int16_t w2d_countTextPages(uint8_t *box, uint8_t *drawing);
int16_t w2d_restartTextPages(uint8_t *box);
void w2d_drawTextPage(uint8_t *box, uint8_t *drawing);
void w2d_nextTextPage(uint8_t *box, const int16_t *dialogs);
void w2d_previousTextPage(uint8_t *box, const int16_t *dialogs);

#endif
