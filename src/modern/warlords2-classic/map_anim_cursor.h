#ifndef WARLORDS2_CLASSIC_MAP_ANIM_CURSOR_H
#define WARLORDS2_CLASSIC_MAP_ANIM_CURSOR_H

#include <stdint.h>

/* The tactical map's cursor and ambient animations and its viewport test
 * (WARLORD2.EXE 1.02 overlay 177b, and 8611:1931), shared by WAR2 and the
 * comparison library. The pixel work (177b:01a1) is drawn natively. */

/* The cursor animation (DS 0x124c-0x1255): its kind (0 for none), frame
 * counter, first frame and square. */
typedef struct {
    int16_t kind, counter, frame, x, y;
} W2cCursorAnim;

/* 177b:0015: the animation tick counter (DS 0x1256) back to 0. */
void w2c_resetMapAnimCounter(int16_t *ticks);
/* 177b:0020: arguments in the original's order (x, y, kind, frame); the frame
 * counter is left as it is. */
void w2c_startMapCursorAnim(W2cCursorAnim *anim, int16_t x, int16_t y, int16_t kind, int16_t frame);

/* The ambient animations: five tables of 21 words as the original lays them
 * out from DS 0x44f2 (delay, phase, kind, y, x) and the word after them, with
 * the count at DS 0x1258. Up to 22 are registered: the 22nd's entries land on
 * the next table's first word (its x on the word after the tables), as in the
 * original. */
enum { W2C_AMBIENT_ROWS = 21, W2C_AMBIENT_MAX = 22, W2C_AMBIENT_WORDS = 5 * W2C_AMBIENT_ROWS + 1 };
typedef int16_t (*W2cDiceFn)(void *context, int16_t count, int16_t faces, int16_t adjustment);
/* 177b:0079: with any registered, all five tables cleared and the count 0. */
void w2c_clearAmbientMapAnims(int16_t *count, int16_t *tables);
/* 177b:00c1: one more animation, its phase rolled 1d3-1 (dice(1, 3, -1)). */
void w2c_registerAmbientMapAnim(int16_t *count, int16_t *tables, int16_t x, int16_t y, int16_t kind,
                                int16_t delay, W2cDiceFn dice, void *context);

/* The tactical viewport's squares (3c04:0x175 top, 0x177 left, 0x179 bottom,
 * 0x17b right), inclusive. */
typedef struct {
    int16_t top, left, bottom, right;
} W2cViewBounds;
/* 177b:03f8. */
int16_t w2c_isTileInTacticalViewport(const W2cViewBounds *view, int16_t x, int16_t y);

/* 8611:1931: every square of the two 9x9 tactical square tables (8-byte
 * records at DS 0x5f41 and 0x61e7) keeps only the low five bits of its first
 * word, and the whole-view redraw flag (DS 0x2f1a) is set. */
enum { W2C_VIEW_SQUARES = 81, W2C_VIEW_RECORD = 8 };
void w2c_dirtyAllTacticalSquares(uint8_t *squares, uint8_t *picture_squares, int16_t *redraw_all);

#endif
