#ifndef WARLORDS2_DELUXE_DLANE20_G_H
#define WARLORDS2_DELUXE_DLANE20_G_H

#include <stdint.h>

#include "dlane20_g_calls.h"

/* Lane 20 group g (research/check-specs-deluxe-lane20g.tsv): army selection of Deluxe 2.2.4 segment ab5f
   (W3 0.10b War3/select.cpp). Each routine takes the original's globals as blocks in the original byte layout; the
   original callees are bound through dlane20_g_calls.c.

   armies is the army table of the tile segment 2dc1 from offset 0x8880 (22-byte records: x 0, y 2, type 4, owner 5,
   flags 12, group id 17); tiles the whole tile segment from offset 0 (the army table at 0x8880). game is the
   game-state segment 3ba8 (side 0x110, army count 0x181), cursor the selection cursor ds:0x2866 (x, y). cells is the
   40-byte block from ds:0x8028: eight far pointers to the group's armies, the group's hero (ds:0x8048) and the
   selected army (ds:0x804c); selected alone is the 4-byte far pointer ds:0x804c. mode is the group-mode byte
   ds:0x0ebe. */

enum { L20G_ARMY_TABLE = 0x8880, L20G_ARMY_SEGMENT = 0x2dc1, L20G_RECORD = 22 };
enum { L20G_X = 0, L20G_Y = 2, L20G_TYPE = 4, L20G_OWNER = 5, L20G_FLAGS = 12, L20G_GROUP_ID = 17 };
enum { L20G_GROUP_SIZE = 8, L20G_SELECTED = 36 };
enum { L20G_GAME_SIDE = 0x110, L20G_GAME_ARMIES = 0x181 };

static __inline int16_t l20g_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l20g_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* A far pointer cell as the original stores it: offset word, then segment word. */
static __inline uint32_t l20g_far(const uint8_t *cell)
{
    return (uint32_t)(uint16_t)l20g_rd16(cell, 2) << 16 | (uint16_t)l20g_rd16(cell, 0);
}

/* dlane20_g_select.c */
uint32_t w2d_findNextGroup(uint8_t *armies, const uint8_t *game, uint8_t *cursor);
uint8_t w2d_anyNextGroup(const uint8_t *armies, const uint8_t *game, const uint8_t *cursor);
uint8_t w2d_anyUnusedGroup(const uint8_t *armies, const uint8_t *game, const uint8_t *cursor);
void w2d_selectNextStandingArmy(uint8_t *selected);
void w2d_msgCommandQuitGroup(void);
int16_t w2d_msgDefendGroup(const uint8_t *cells, uint8_t *armies, const uint8_t *mode);

/* dlane20_g_live.c: adapters over live C */
int16_t w2d_finishLocalArmyOrderBlocks(const uint8_t *cells, uint8_t *armies, const uint8_t *mode, uint8_t *route);
void w2d_tutorialArmyPositionBlocks(const uint8_t *display, const uint8_t *selected, uint8_t *tiles, uint8_t *game,
                                    const int16_t *file);

#endif
