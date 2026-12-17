#ifndef WARLORDS2_DELUXE_DLANE25_C_H
#define WARLORDS2_DELUXE_DLANE25_C_H

#include <stdint.h>

#include "dlane25_c_calls.h"

/* Lane 25 group c (research/check-specs-deluxe-lane25c.tsv): the SVGA map view of Deluxe 2.2.4, segment bb3d
   0000-0b35. Each routine takes the original's globals as blocks in the original byte layout; the original
   callees are bound through dlane25_c_calls.c. game is the game-state segment 3ba8 (side to move 0x110, computer
   levels 0xd0, remote game 0x124, local view 0x159, view bounds: top 0x175, left 0x177, bottom 0x179, right
   0x17b, view centre x 0x17d, y 0x17f), selected the far pointer cell ds:0x804c, armies the army table 2dc1:8880
   (22-byte records, square x/y at 0/2). The view shows 9 x 9 squares of 40 pixels from 16,30; each row of
   squares is picture 0x92 + row. */

enum { L25C_ARMY_TABLE = 0x8880, L25C_ARMY_X = 0, L25C_ARMY_Y = 2 };
enum { L25C_SIDE = 0x110, L25C_LEVELS = 0xd0, L25C_REMOTE = 0x124, L25C_LOCAL_VIEW = 0x159 };
enum { L25C_TOP = 0x175, L25C_LEFT = 0x177, L25C_BOTTOM = 0x179, L25C_RIGHT = 0x17b };
enum { L25C_CENTRE_X = 0x17d, L25C_CENTRE_Y = 0x17f };

static __inline int16_t l25c_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l25c_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The army the far pointer cell names, NULL for 0000:0000. */
static __inline const uint8_t *l25c_army(const uint8_t *cell, const uint8_t *armies)
{
    if (!(l25c_rd16(cell, 0) | l25c_rd16(cell, 2)))
        return 0;
    return armies + (uint16_t)(l25c_rd16(cell, 0) - L25C_ARMY_TABLE);
}

/* dlane25_c_view.c */
uint8_t w2d_refreshMapView(const uint8_t *game, const int16_t *dialogs, const uint8_t *shown,
    const uint8_t *network, const uint8_t *quiet, const uint8_t *hide, const uint8_t *selected,
    const uint8_t *armies, const uint8_t *terrain, uint8_t *seen, const uint8_t *grid);
void w2d_redrawMapViewSquare(int16_t x, int16_t y, const uint8_t *game, const int16_t *dialogs,
    const uint8_t *shown, const uint8_t *hide, const uint8_t *terrain);
uint8_t w2d_refreshMapViewAt(int16_t x, int16_t y, const uint8_t *game, const int16_t *dialogs,
    const uint8_t *shown, const uint8_t *hide, const uint8_t *selected, const uint8_t *armies,
    const uint8_t *terrain, uint8_t *seen);

/* dlane25_c_scroll.c */
void w2d_mapViewNoop(void);
void w2d_centreMapOnSelection(const uint8_t *game, const uint8_t *selected, const uint8_t *armies);
void w2d_showSelectionInView(const uint8_t *game, const uint8_t *selected, const uint8_t *armies);
void w2d_scrollMapView(int16_t direction, uint8_t *game);
void w2d_pageMapView(int16_t direction, uint8_t *game);

#endif
