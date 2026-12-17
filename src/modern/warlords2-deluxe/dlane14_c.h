#ifndef WARLORDS2_DELUXE_DLANE14_C_H
#define WARLORDS2_DELUXE_DLANE14_C_H

#include <stdint.h>

#include "dlane14_c_calls.h"

/* Lane 14 group c (research/check-specs-deluxe-lane14c.tsv): the fight order dialog and neutral production of
   Deluxe 2.2.4. Each routine takes the original's globals as blocks in the original byte layout; the original
   callees are bound through dlane14_c_calls.c. */

static __inline int16_t l14c_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l14c_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* dlane14_c_ftorder.c. side is ds:0x783b, selected ds:0x1b8e, saved ds:0x8588 (29 bytes), game the segment 3ba8,
   strings the text file handle ds:0x00af, text an 80-byte text buffer (text_far its far address), event the 9-word dialog event. */
void w2d_openFtorder(const int16_t *side, int16_t *selected, uint8_t *saved, uint8_t *game, const int16_t *strings,
                     uint8_t *text, uint32_t text_far);
void w2d_drawFtorder(uint8_t all, const int16_t *side, const int16_t *selected, const uint8_t *game,
                     const int16_t *strings, uint8_t *text, uint32_t text_far);
void w2d_ftorderCancel(const int16_t *side, const uint8_t *saved, uint8_t *game);
void w2d_ftorderOkay(const int16_t *side, const uint8_t *game);
void w2d_ftorderDefault(const int16_t *side, int16_t *selected, uint8_t *game);
void w2d_ftorderEarlier(const int16_t *side, int16_t *selected, uint8_t *game);
void w2d_ftorderLater(const int16_t *side, int16_t *selected, uint8_t *game);
void w2d_ftorderSelect(int16_t id, const int16_t *side, int16_t *selected, uint8_t *game);
void w2d_drawFtorderArmy(int16_t rank, int16_t x, int16_t y, const int16_t *side, const uint8_t *game,
                         uint8_t *record);
void w2d_ftorderLegal(const int16_t *selected);
int16_t w2d_ftorderEvent(int16_t *event, const int16_t *side, int16_t *selected, const uint8_t *saved,
                         uint8_t *game);
void w2d_ftorderCursor(void);
void w2d_ftorderPrePost(int16_t phase);

/* dlane14_c_garrison.c. state is the segment 3ba8, tiles the map squares (segment 2dc1), armies the 1,000 army
   records (2dc1:8880), count the army count the collector returns, scratch the 22-byte record the original builds
   in its frame, view the view word 3e97:0000, windows ds:0x37e2. */
void w2d_doNeutralProduction(uint8_t *state, const uint8_t *tiles, uint8_t *count);
void w2d_produceCityArmyBlocks(int16_t city, uint8_t *state, uint8_t *tiles, uint8_t *armies, uint8_t *scratch,
                               const uint8_t *view, const uint8_t *windows);

#endif
