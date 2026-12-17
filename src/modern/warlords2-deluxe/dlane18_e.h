#ifndef WARLORDS2_DELUXE_DLANE18_E_H
#define WARLORDS2_DELUXE_DLANE18_E_H

#include <stdint.h>

#include "army.h"
#include "dlane18_e_calls.h"

/* Lane 18 group e (research/check-specs-deluxe-lane18e.tsv): the medal dialog's handlers (overlay segment 96b4) and
   the human army movement commands (overlay segment 9789) of Deluxe 2.2.4. Each routine takes the original's globals
   as blocks in the original byte layout; the original callees are bound through dlane18_e_calls.c.

   cells is the 40-byte block from ds:0x8028: eight far pointers to the selected group's armies, the group's hero
   (ds:0x8048) and the selected army (ds:0x804c). The far pointers name army records in armies, the army table of
   the tile segment 2dc1 from offset 0x8880 (22-byte records, the layout of W2DArmy). mode is the group-mode byte
   ds:0x0ebe, event the dialog event (word 0 its type, word 1 its message). */

enum { L18E_ARMY_TABLE = 0x8880, L18E_ARMY_SEGMENT = 0x2dc1 };
enum { L18E_GROUP = 0, L18E_HERO = 32, L18E_SELECTED = 36, L18E_CELLS = 40 };

static __inline int16_t l18e_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l18e_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* A far pointer cell as the original stores it: offset word, then segment word. */
static __inline uint32_t l18e_far(const uint8_t *cell)
{
    return (uint32_t)(uint16_t)l18e_rd16(cell, 2) << 16 | (uint16_t)l18e_rd16(cell, 0);
}

/* The army a far pointer names, NULL for 0000:0000. */
static __inline W2DArmy *l18e_army(uint8_t *armies, uint32_t far)
{
    return far ? (W2DArmy *)(armies + ((uint16_t)far - L18E_ARMY_TABLE)) : 0;
}

/* dlane18_e_medal.c: the medal dialog 0x1b of 96b4:0000. */
void w2d_medalLegal(void);
int16_t w2d_medalEvent(const int16_t *event);
void w2d_medalCursor(void);
void w2d_medalPrePost(int16_t phase);
void w2d_medalDraw(void);

/* dlane18_e_move.c. clicked and moved are the bytes ds:0x1e48 and ds:0x1e4a, points the group's movement word
   ds:0x7fea, affordable the route's affordable steps ds:0x3339; move (16 bytes), path (200) and costs (100) stand for
   the move record, its path and the step costs the original keeps on its stack (only traced callees see them). */
void w2d_setGroupMovePath(int16_t click, int16_t notify, int16_t x, int16_t y, uint8_t *cells, uint8_t *armies,
                          uint8_t *clicked, uint8_t *moved, const uint8_t *mode, const int16_t *points,
                          int16_t *affordable, const uint8_t *move, const uint8_t *path, const uint8_t *costs);
void w2d_keypadMove(int16_t key);
void w2d_stepSelectedArmy(int16_t direction, const uint8_t *cells, uint8_t *armies, const uint8_t *mode,
                          uint8_t *work);
void w2d_moveAllArmies(const uint8_t *cells, uint8_t *armies);

/* dlane18_e_group.c: 9789:061f, the live w2d_prepareGroupMovement. vars is the 8 bytes from ds:0x7fe4 (move bonus,
   move status, group count, group movement), attributes the 29 six-byte unit movement records ds:0x8160, game the
   game-state segment 3ba8, route the route length, index and affordable steps ds:0x3335, count, list and names the
   item query's scratch ds:0x87c4, ds:0x8b92 and ds:0x87d2 (pilot_da.c w2d_itemQueryScratch); move, path and costs as
   for w2d_setGroupMovePath. */
void w2d_prepareGroupMovementBlocks(int16_t x, int16_t y, uint8_t *cells, uint8_t *armies, uint8_t *vars,
                                    uint8_t *mode, const uint8_t *attributes, uint8_t *game, uint8_t *route,
                                    uint8_t *count, uint8_t *list, uint8_t *names, const uint8_t *move,
                                    const uint8_t *path, const uint8_t *costs);

#endif
