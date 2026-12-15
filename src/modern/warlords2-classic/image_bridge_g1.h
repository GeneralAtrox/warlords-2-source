#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_G1_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_G1_H

#include "image_bridge.h"

/* Comparison library only: more converters between DOS blocks and the live structures (see image_bridge.h). */

/* The first words tile words of a map block (row-major, two bytes a tile), in and back out. */
void w2c_g1TilesIn(W2cBridge *b, const uint8_t *map, unsigned words);
void w2c_g1TilesOut(const W2cBridge *b, uint8_t *map, unsigned words);
/* City records (65 bytes each) without the count word that precedes them at 3c04:0x157b. */
void w2c_g1CitiesIn(W2cBridge *b, int16_t count, const uint8_t *records);
void w2c_g1CitiesOut(const W2cBridge *b, uint8_t *records);
/* Site records (31 bytes each) without the count word that precedes them at 3c04:0x80f. */
void w2c_g1SitesIn(W2cBridge *b, int16_t count, const uint8_t *records);

/* The eight far pointers (offset, segment 0x1e1d) of the armies armies_at_tile listed last (ds:0x5e1e), zero when none. */
void w2c_g1ArmyList(const W2cBridge *b, uint8_t *list);

/* The carried-item list the original leaves behind: count word (ds:0x482e), 30 id words (ds:0x4bfc), 30 names of 32
   bytes (ds:0x483c), in and back out. */
void w2c_g1CarriedIn(W2cBridge *b, const uint8_t *count, const uint8_t *ids, const uint8_t *names);
void w2c_g1CarriedOut(const W2cBridge *b, uint8_t *count, uint8_t *ids, uint8_t *names);

#endif
