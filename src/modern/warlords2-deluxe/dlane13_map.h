#ifndef WARLORDS2_DELUXE_DLANE13_MAP_H
#define WARLORDS2_DELUXE_DLANE13_MAP_H

#include "dlane13.h"
#include "map_display.h"

enum { L13_INFO = 38 }; /* bytes of a SAGE bitmap header, as getBmapInfo (19c6:0b6b) returns it */

/* The painter the live map functions draw through, bound to the original's drawing calls. info is two headers. */
typedef struct {
    W2DMapPainter p;
    uint8_t *info;
    uint32_t from, to;
    int16_t color;
    uint8_t ready;
} L13Painter;

const W2DMapPainter *w2d_l13_painter(L13Painter *c, uint8_t *info);

/* dlane13_paint.c */
void w2d_drawTerrainTileBlocks(int16_t tile, int16_t destination, int16_t x, int16_t y);
void w2d_drawMapArmyStackBlocks(int16_t destination, int16_t side, int16_t unit, int16_t count, int16_t column,
                                int16_t row, uint8_t *info);
void w2d_drawMapDisplayBlocks(const uint8_t *display, const uint8_t *state, uint8_t *info);

/* dlane13_map.c: tiles is segment 2dc1 with the 1,000 army records at 8880, roads 297d, fog ds:0x9cd4 (hidden count
   and 9 by 9 cache), flag_a and flag_b ds:0x2f6e and ds:0xae, selected the army behind ds:0x804c, show ds:0x783f,
   steps ds:0x3335 (route length, first and affordable steps), route ds:0xa260 (its end, then the points). */
void w2d_buildMapDisplayBlocks(uint8_t *display, const uint8_t *state, const uint8_t *tiles, const uint8_t *roads,
                               uint8_t *fog, const uint8_t *flag_a, const uint8_t *flag_b, const uint8_t *selected,
                               const uint8_t *show, const uint8_t *steps, const uint8_t *route);
void w2d_redrawMapDisplayBlocks(uint8_t *display, const uint8_t *state, const uint8_t *tiles, const uint8_t *roads,
                                uint8_t *fog, const uint8_t *flag_a, const uint8_t *flag_b, const uint8_t *selected,
                                const uint8_t *show, const uint8_t *steps, const uint8_t *route, uint8_t *previous,
                                uint8_t *info);

#endif
