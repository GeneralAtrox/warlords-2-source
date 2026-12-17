#ifndef WARLORDS2_DELUXE_DLANE23_A_H
#define WARLORDS2_DELUXE_DLANE23_A_H

#include <stdint.h>

#include "dlane23_a_calls.h"

/* Lane 23 group a (research/check-specs-deluxe-lane23a.tsv): the main map screen of Deluxe 2.2.4, segment 91a2
   (menu bar, user-defined buttons, panels, dragging an army's route). Each routine takes the original's globals
   as blocks in the original byte layout; the original callees are bound through dlane23_a_calls.c. game is the
   game-state segment 3ba8 (side to move 0x110, computer levels 0xd0, view bounds 0x175-0x17b, view centre
   0x17d/0x17f, army count 0x181), selected the far pointer cell ds:0x804c, armies the army table 2dc1:8880
   (22-byte records: x/y at 0/2, type byte 4, owner byte 5), map the terrain words at 2dc1:0000 (112 per row). */

enum { L23A_ARMY_TABLE = 0x8880, L23A_SIDE = 0x110, L23A_LEVELS = 0xd0 };

static __inline int16_t l23a_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l23a_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The army the far pointer cell names, NULL for 0000:0000. */
static __inline const uint8_t *l23a_army(const uint8_t *cell, const uint8_t *armies)
{
    if (!(l23a_rd16(cell, 0) | l23a_rd16(cell, 2)))
        return 0;
    return armies + (uint16_t)(l23a_rd16(cell, 0) - L23A_ARMY_TABLE);
}

/* The computer level of the side to move: 0 for a human side. */
static __inline int16_t l23a_level(const uint8_t *game)
{
    return l23a_rd16(game, L23A_LEVELS + 2 * l23a_rd16(game, L23A_SIDE));
}

/* dlane23_a_menu.c */
void w2d_updateMainMenuBar(const uint8_t *local, const uint8_t *selected, const uint8_t *armies,
    const uint8_t *map, const uint8_t *game, const int16_t *gold, const uint8_t *flags, const int16_t *cache,
    int16_t *shown, const uint8_t *saves, const int16_t *reports);
void w2d_setUserButtonsForItem(int16_t item, int16_t enabled, const int16_t *user);
void w2d_markUserButtons(void);

/* dlane23_a_screen.c */
void w2d_blankMainPanels(const int16_t *rects);
void w2d_disableMainButtons(void);
void w2d_restorePanelRect(const int16_t *dialogs, const uint8_t *shown);
void w2d_dragArmyPath(int16_t x, int16_t y, const uint8_t *selected, const uint8_t *armies, uint8_t *game,
    int16_t *last, const uint8_t *clear);

#endif
