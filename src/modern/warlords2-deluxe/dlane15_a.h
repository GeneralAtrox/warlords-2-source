#ifndef WARLORDS2_DELUXE_DLANE15_A_H
#define WARLORDS2_DELUXE_DLANE15_A_H

#include <stdint.h>

#include "dlane15_a_calls.h"

/* Lane 15 group A: computer-turn helpers of W2.EXE 2.2.4 segments 654d, 6634 and 67c5, decompiled in block form
   (research/check-specs-deluxe-lane15a.tsv). Blocks keep the original byte layout: state is the game-state
   segment 3ba8, armies the army table 2dc1:8880 (22-byte records), plan the 1,068-byte AI plan behind the far
   pointer ds:0xb22. The original callees are bound through dlane15_a_calls.c. */

static __inline int16_t l15a_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l15a_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* Offsets in the game-state segment 3ba8. */
enum { L15A_LEVELS = 0xd0, L15A_SIDE = 0x110, L15A_ALIVE = 0x137, L15A_WATCH = 0x147, L15A_VIEW_TOP = 0x175,
       L15A_VIEW_LEFT = 0x177, L15A_VIEW_BOTTOM = 0x179, L15A_VIEW_RIGHT = 0x17b, L15A_ARMY_COUNT = 0x181,
       L15A_CITIES = 0x157d, L15A_CITY_SIZE = 65, L15A_ARMY_SIZE = 22 };

/* dlane15_a_turn.c */
void w2d_computerTurnIdleA(void);
void w2d_computerTurnIdleB(void);
void w2d_traceComputerPhase(void);
uint8_t w2d_checkComputerTurnInterruptBlocks(const uint8_t *keyboard);
void w2d_setLivingSidesLevelBlocks(int16_t computer, uint8_t *state);
void w2d_pointCityRoutesBlocks(uint16_t data_segment, uint8_t *ready, uint8_t *routes);
int16_t w2d_isComputerActingBlocks(const uint8_t *state, const uint8_t *acting);

/* dlane15_a_armies.c */
void w2d_releaseAssaultSourceCityBlocks(int16_t city, uint8_t *plan, uint8_t *state);
void w2d_disbandSelectedGroupBlocks(int16_t redraw, uint8_t *group, const uint8_t *state, const uint8_t *armies);
void w2d_disbandArmyListBlocks(const uint8_t *list, int16_t redraw, const uint8_t *armies);
void w2d_redrawMapSquareIfShownBlocks(int16_t x, int16_t y, const uint8_t *state);

#endif
