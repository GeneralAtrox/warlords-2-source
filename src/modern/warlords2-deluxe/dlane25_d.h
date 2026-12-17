#ifndef WARLORDS2_DELUXE_DLANE25_D_H
#define WARLORDS2_DELUXE_DLANE25_D_H

#include <stdint.h>

#include "dlane25_d_calls.h"

/* Lane 25 group d (research/check-specs-deluxe-lane25d.tsv): Deluxe 2.2.4 segment bb3d, the army and shield
   sprites and the hidden-map visibility bank. The original callees are bound through dlane25_d_calls.c. The road
   map is segment 297d (112x156 bytes, bit 5 the squares the shown side has seen, bit 7 a second view); the hidden
   bank is an EMS block (handle ds:0x121c, mapped at the far pointer ds:0x121e), one bit per side for each square. */

#define L25D_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L25D_DATA(offset) L25D_FAR(0x4573, offset)

enum { L25D_MAP_WIDTH = 0x70, L25D_MAP_HEIGHT = 0x9c };

/* dlane25_d_sprites.c */
void w2d_drawSideShield(int16_t side, int16_t kind, int16_t bitmap, int16_t x, int16_t y);
void w2d_drawArmyIcon(int16_t type, int16_t side, int16_t bitmap, int16_t x, int16_t y, int16_t first,
    int16_t second, int16_t fourth, int16_t third, int16_t medal, int16_t layout, int16_t flag);

/* dlane25_d_hidden.c */
void w2d_initHidden(uint8_t **hidden, uint32_t *frame, const uint32_t *manager);
void w2d_showSideView(int16_t side, uint8_t *roads, const uint8_t *hidden, uint8_t *shown);
void w2d_restoreCurrentView(uint8_t *shown);
uint16_t w2d_hiddenNeighborMaskEdge(int16_t x, int16_t y, int16_t edge, const uint8_t *roads,
    const uint8_t *flag_a, const uint8_t *flag_b);

#endif
