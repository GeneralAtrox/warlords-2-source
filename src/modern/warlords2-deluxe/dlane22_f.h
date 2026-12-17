#ifndef WARLORDS2_DELUXE_DLANE22_F_H
#define WARLORDS2_DELUXE_DLANE22_F_H

#include <stdint.h>

#include "dlane22_f_calls.h"

/* Lane 22 group f (research/check-specs-deluxe-lane22f.tsv): the main map screen of Deluxe 2.2.4, segment 91a2
   (SVGA UI dialog core). Each routine takes the original's globals as blocks in the original byte layout; the
   original callees are bound through dlane22_f_calls.c. game is the game-state segment 3ba8 (side to move 0x110,
   computer levels 0xd0, diplomacy on 0x11c, view origin 0x175/0x177, army count 0x181), selected the far pointer
   cell ds:0x804c, armies the army table 2dc1:8880 (22-byte records: order x/y at 0x12/0x14), event the dialog event
   (word 0 its type, word 1 its message, words 3-4 the click count, words 7-8 x and y). */

#define L22F_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L22F_DATA(offset) L22F_FAR(0x4573, offset)

enum { L22F_ARMY_TABLE = 0x8880, L22F_ORDER_X = 0x12, L22F_ORDER_Y = 0x14 };
enum { L22F_SIDE = 0x110, L22F_LEVELS = 0xd0, L22F_VIEW_Y = 0x175, L22F_VIEW_X = 0x177 };

static __inline int16_t l22f_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l22f_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The army the far pointer cell names, NULL for 0000:0000. */
static __inline const uint8_t *l22f_army(const uint8_t *cell, const uint8_t *armies)
{
    if (!(l22f_rd16(cell, 0) | l22f_rd16(cell, 2)))
        return 0;
    return armies + (uint16_t)(l22f_rd16(cell, 0) - L22F_ARMY_TABLE);
}

/* The computer level of the side to move: 0 for a human side. */
static __inline int16_t l22f_level(const uint8_t *game)
{
    return l22f_rd16(game, L22F_LEVELS + 2 * l22f_rd16(game, L22F_SIDE));
}

/* dlane22_f_screen.c */
void w2d_refreshMainScreen(int16_t map, int16_t status, int16_t panel, const int16_t *dialogs,
    const uint8_t *shown);
void w2d_greyMainButtons(int16_t *cache);
void w2d_updateMainButtons(const uint8_t *local, const uint8_t *selected, const uint8_t *armies,
    const int16_t *moves, const uint8_t *game, int16_t *diplomacy, int16_t *cache);
void w2d_updateMainMenu(const int16_t *viewer, const uint8_t *local, const uint8_t *flags, const int16_t *gold,
    const uint8_t *selected, const uint8_t *armies, const uint8_t *game);
void w2d_saveScreenPicture(uint8_t *text);

/* dlane22_f_handlers.c */
void w2d_mainCursor(int16_t x, int16_t y, const uint8_t *ui, const uint8_t *modes, const uint8_t *keyboard,
    const uint8_t *game);
void w2d_mainPrePost(int16_t phase, uint8_t *palette, uint8_t *modes, const uint8_t *network,
    const uint8_t *busy);
uint8_t w2d_mainKey(int16_t key, const uint8_t *modes, const uint8_t *local, const uint8_t *selected,
    const uint8_t *armies);
int16_t w2d_mainMenuCommand(int16_t command, const uint8_t *game, int16_t *cache, uint8_t *local,
    const uint8_t *network);

/* dlane22_f_click.c */
void w2d_clickTacticalMap(const int16_t *event, uint8_t *last, const uint8_t *game);
void w2d_clickOverviewMap(const int16_t *event, uint8_t *mode, const uint8_t *keyboard, const uint8_t *selected,
    const uint8_t *armies);
void w2d_clickArmyList(int16_t x, int16_t y, int16_t select, const uint8_t *selected, const int16_t *count,
    uint8_t *list);
void w2d_clickArmyPanel(const uint8_t *game, const uint8_t *selected, const int16_t *count);

/* dlane22_f_event.c */
int16_t w2d_mainEvent(int16_t *event, uint8_t *ui, uint8_t *modes, const uint8_t *keyboard,
    const uint8_t *selected, const uint8_t *armies, const uint8_t *game, const uint8_t *network,
    int16_t *area);

#endif
