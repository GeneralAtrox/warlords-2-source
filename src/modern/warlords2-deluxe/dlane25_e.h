#ifndef WARLORDS2_DELUXE_DLANE25_E_H
#define WARLORDS2_DELUXE_DLANE25_E_H

#include <stdint.h>
#include "dlane25_e_calls.h"

/* Lane 25 group e: the fog of war of the Deluxe 2.2.4 SVGA map view (segment bb3d). The road map (segment 297d,
   112 bytes a row, 156 rows) keeps the explored bit 0x20 of each square; the per-side visibility map (far pointer
   ds:0x121e, same layout) one bit per side; 3ba8:0x124 is the hidden-map option. */

uint8_t w2d_exposeAroundSquare(int16_t x, int16_t y, const int16_t *hidden, const uint8_t *tiles,
    const uint8_t *classes, const int16_t *mode, const uint8_t *roads, uint8_t *quiet);
uint8_t w2d_exposeAroundSquareLocal(int16_t x, int16_t y, const int16_t *hidden, const uint8_t *tiles,
    const uint8_t *classes, const int16_t *mode, const uint8_t *roads, uint8_t *quiet);
void w2d_exposeMapRect(int16_t left, int16_t top, int16_t right, int16_t bottom, uint8_t *roads);
void w2d_revealLoneFogSquares(uint8_t *roads, uint8_t *flag_a, uint8_t *flag_b, const uint8_t *sprites);
uint8_t w2d_isSquareUncovered(int16_t kind, int16_t x, int16_t y, const int16_t *hidden, const int16_t *bounds,
    const uint8_t *fog, const uint8_t *roads);
uint8_t w2d_sideHasSeenSquare(int16_t side, int16_t x, int16_t y, const int16_t *hidden, const int16_t *page,
    const uint8_t *visibility);
void w2d_liftFogWhenCitiesSeen(int16_t *hidden, const int16_t *levels, const int16_t *present, const int16_t *side,
    const uint8_t *cities, const uint8_t *tiles, const uint8_t *classes, const int16_t *page,
    const uint8_t *visibility, const int16_t *file);
void w2d_resetMapSquareOverlays(uint8_t *flag, uint8_t *current, uint8_t *previous);

#endif
