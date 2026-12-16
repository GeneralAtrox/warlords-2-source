#ifndef WARLORDS2_CLASSIC_LANE8_E_DEBUG_TEXT_H
#define WARLORDS2_CLASSIC_LANE8_E_DEBUG_TEXT_H

#include <stdint.h>

/* The ROM-font debug text of WARLORD2.EXE 1.02 in block form: columns are text cells, rows pixels. */

/* 59bf:0cd7: a title at (x, y), then count numbers values[i] + add, four columns apart from x + 10;
 * 0 and -1 show the blank mark (ds:0x7f2), anything over 1000 shows 999. A row of eight takes its colours
 * from colors (ds:0x7c8), any other row is white. */
void w2c_drawAiDebugValueRow(int16_t x, int16_t y, const uint8_t *text, const uint8_t *values, int16_t count,
    int16_t add, const uint8_t *colors, const uint8_t *blank);

/* 5c52:0478: text on message line kind (0-4; places is ds:0x7f6, the columns, rows and widths of the
 * five lines). Lines 0-2 show only while a human side moves (side ds 3c04:0x110, types 3c04:0xd0). With
 * wait the line is lit (white) until a key, then grey. Line 4 leaves the mouse alone. */
void w2c_showDebugMessage(const uint8_t *text, int16_t kind, int16_t wait, const uint8_t *side,
    const uint8_t *types, const uint8_t *places);

/* 5c52:026b: edits text (length cells at x, y) with a blinking cursor. Enter keeps the edit, Esc, Tab,
 * up, down and 0x10f drop it; the field is drawn again from text and the key that ended it returned.
 * line is the 51-byte work line (the original's stack copy), zero before and after. */
int16_t w2c_editRomTextLine(uint8_t *text, int16_t x, int16_t y, int16_t length, int16_t color, uint8_t *line);

#endif
