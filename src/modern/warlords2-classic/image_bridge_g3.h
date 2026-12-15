#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_G3_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_G3_H

#include "image_bridge.h"

/* Comparison library only: more image loaders for the city production and
 * exploration twins. No game rule lives here, only record layouts. */

/* City records without the count word (3c04:0x157d, 65 bytes each): the first
 * 100 are loaded into the bridge (the live city_count is left at 100; set it
 * after if the twin has the count). Out writes the same fields back. */
void w2c_g3CitiesIn(W2cBridge *b, const uint8_t *records);
/* The first count (up to 100) records only, for a block that holds fewer. */
void w2c_g3CitiesInN(W2cBridge *b, const uint8_t *records, int count);
void w2c_g3CitiesOut(W2cBridge *b, uint8_t *records);
/* The same for 105 records, production kept in a table of 105 that
 * b->turn.production points to (index 100 and over are the standard producers). */
void w2c_g3WideCitiesIn(W2cBridge *b, const uint8_t *records);
void w2c_g3WideCitiesOut(W2cBridge *b, uint8_t *records);
/* Unit traits (six bytes per type, ds:0x45c4): as many as the bridge holds. */
void w2c_g3TraitsIn(W2cBridge *b, const uint8_t *traits);
/* All 1000 army records at 2e1d:0x8880, whatever the count word says;
 * the count is set to count. */
void w2c_g3ArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records);
void w2c_g3ArmiesOut(const W2cBridge *b, uint8_t *records);
/* The stack lookup's list (ds:0x5e1e in the original): up to 8 army pointers as far
 * pointers into the army block of 1e1d:0x8880, 4 bytes each, null for a free entry. */
void w2c_g3TileListOut(const W2cBridge *b, uint8_t *list);
/* The hidden-map flags (row-major, 112 per row, bit 5 visible) as the one the live code reads, with the
 * selection's tile_visible answering from them. */
void w2c_g3VisibilityIn(W2cBridge *b, const uint8_t *flags);
/* The new-world state (one static block) with the exploration buffer (one byte per tile, the side bits), the overlay
 * (the original's "seen" bytes) and the 81-byte fog cache wired in; b->turn.world_map points at it. */
W2cNewWorld *w2c_g3NewWorld(W2cBridge *b, uint8_t *explored, uint8_t *overlay, uint8_t *fogCache);
/* Map words as bytes (rows rows of 112 words). */
void w2c_g3MapOut(const W2cBridge *b, uint8_t *map, int rows);

#endif
