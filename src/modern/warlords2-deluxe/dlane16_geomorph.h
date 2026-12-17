#ifndef WARLORDS2_DELUXE_DLANE16_GEOMORPH_H
#define WARLORDS2_DELUXE_DLANE16_GEOMORPH_H

#include "dlane16_terrain.h"

/* A terrain set's GEOMORPH.DAT: 8 by 12 square map pieces with a kind for each side. */
enum {
    GEO_BYTES = 0x935a, GEO_HEADER = 0x16, GEO_CHANCE = 0x14, GEO_COUNT = 4, GEO_PIECES = 0x184e, GEO_PIECE_BYTES = 126,
    GEO_SQUARES = 22, GEO_SIDES = 118, GEO_WIDE = 8, GEO_HIGH = 12, GEO_COLUMNS = 14, GEO_ROWS = 13
};
enum { GEO_NORTH, GEO_SOUTH, GEO_WEST, GEO_EAST };

/* One square of the 14 by 13 plan. piece is -1 while it is open; so is a side nobody has fixed. */
typedef struct { int16_t piece, side[4]; } W2DGeomorph;

uint8_t w2d_rmUseGeomorphs(const uint8_t *directory, uint8_t *path, int16_t *handle, uint8_t *geo, uint32_t *seed,
                           uint8_t *header);
uint32_t w2d_getGeomorphs(const int16_t *handle, const uint32_t *frame);
uint8_t w2d_initGeomorphs(const uint8_t *directory, uint8_t *path, int16_t *handle, uint8_t *geo);
uint8_t w2d_closeGeomorphs(const int16_t *handle);
uint8_t w2d_readGeomorphs(const uint8_t *directory, uint8_t *path, const int16_t *handle, uint8_t *geo);
void w2d_rmCreateFromGeomorphs(uint8_t *ws, const uint8_t *geo, const int16_t *handle, uint32_t *seed, int16_t mode);
void w2d_rmGeomorphSides(const W2DGeomorph *plan, int16_t x, int16_t y, int16_t *side);
int16_t w2d_rmPickGeomorph(const uint8_t *geo, uint32_t *seed, const int16_t *side);

#endif
