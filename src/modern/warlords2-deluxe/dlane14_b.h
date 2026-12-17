#ifndef WARLORDS2_DELUXE_DLANE14_B_H
#define WARLORDS2_DELUXE_DLANE14_B_H

#include <stdint.h>

#include "dlane14_b_calls.h"

/* Lane 14 group b: segment 81e1 of W2.EXE 2.2.4 (research/check-specs-deluxe-lane14b.tsv). state is the game-state
   segment 3ba8, roads the 297d plane of 112 x 156 bytes whose bit 0x20 marks a square the side has seen. The original
   callees are bound through dlane14_b_calls.c. */

static __inline int16_t b14_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

/* Offsets in the game-state segment 3ba8. */
enum { B14_SIDE = 0x110, B14_HIDDEN = 0x124, B14_RUIN_COUNT = 0x80f, B14_RUINS = 0x811, B14_RUIN_SIZE = 31,
       B14_RUIN_KNOWN = 0x1d, B14_CITY_COUNT = 0x157b, B14_CITIES = 0x157d, B14_CITY_SIZE = 65, B14_CITY_OWNER = 21 };

/* dlane14_b_find.c */
int16_t w2d_stratDirectionBlocks(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void w2d_clearPathOverlay(void);
void w2d_startCursorAnimKind1(int16_t x, int16_t y, const uint8_t *state, const uint8_t *frames);
void w2d_startCursorAnimKind2(int16_t x, int16_t y, const uint8_t *state, const uint8_t *frames);
int16_t w2d_findNearestCity(int16_t x, int16_t y, int16_t side, int16_t seen_only, const uint8_t *state);
int16_t w2d_findNearestOwnCity(int16_t x, int16_t y, const uint8_t *state, const uint8_t *player);
int16_t w2d_findNearestKnownRuin(int16_t x, int16_t y, int16_t seen_only, const uint8_t *state);

/* dlane14_b_strat.c: markers on the strategic map, whose three pictures 0x9e, 0x9f and 0xa0 hold the rows from 0, 86
   and 186 of the doubled map. */
void w2d_drawStratPoint(int16_t x, int16_t y, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratPointAt(int16_t x, int16_t y, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratCityPoint(int16_t city, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratRuinPoint(int16_t ruin, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratPointOf(const uint8_t *point, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratBox(int16_t x, int16_t y, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratCityBox(int16_t city, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratRuinBox(int16_t ruin, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratBoxOf(const uint8_t *point, int16_t colour, const uint8_t *state, const uint8_t *roads);
void w2d_drawStratLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t colour, const uint8_t *state,
                       const uint8_t *roads);

#endif
