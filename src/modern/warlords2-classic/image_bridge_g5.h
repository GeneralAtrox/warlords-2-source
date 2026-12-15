#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_G5_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_G5_H

#include "computer.h"
#include "image_bridge.h"

/* Comparison library only (W2C_COMPARE): the computer players' state on top of image_bridge.h. The DOS player
 * record is 1,068 bytes: 43 settings words, five 100-byte city arrays (role +0x56, turns held +0xba, flags
 * +0x11e, garrison +0x182, reserve +0x1e6), the plan count word +0x24a, four 92-byte plans from +0x24c and 56
 * opponent words from +0x3bc. No game rule lives here. */
enum { W2C_G5_PLAYER = 1068 };

typedef struct W2cG5 {
    W2cBridge *b;
    W2cNewWorld nw;
    W2cComputer ai;
    W2cRandom random;
    int8_t grades[8 * 29];
    int records;
} W2cG5;

/* w2c_bridgeReset plus a zeroed W2cNewWorld and W2cComputer wired to the turn. */
W2cG5 *w2c_g5Reset(void);
/* The same W2cG5, as last reset. */
W2cG5 *w2c_g5Self(void);
void w2c_g5PlayerIn(W2cG5 *g, int side, const uint8_t *record);
void w2c_g5PlayerOut(const W2cG5 *g, int side, uint8_t *record);
/* The city table plus the region byte (+0x2f) that lives in W2cNewWorld. records is how many 65-byte records the
 * caller's block holds: all of them load, whatever the count word says. */
void w2c_g5CitiesIn(W2cG5 *g, const uint8_t *table, int records);
void w2c_g5CitiesOut(W2cG5 *g, uint8_t *table);
/* Tile words from the first words words of a map block. */
void w2c_g5MapWords(W2cG5 *g, const uint8_t *map, int words);
/* Sixteen words at 3c04:0x137: active sides 0..7 then order 0..7. */
void w2c_g5ActiveIn(W2cG5 *g, const uint8_t *words16);

/* The neighbour and cost bytes (3 city-indexed 6-byte rows, costs +0x258) at ds:0x40ea; call after the cities. */
void w2c_g5LinksIn(W2cG5 *g, const uint8_t *links);

/* count little-endian words to or from an int16_t array. */
void w2c_g5WordsIn(int16_t *out, const uint8_t *p, int count);
void w2c_g5WordsOut(uint8_t *p, const int16_t *in, int count);

/* Only the tile words under the loaded cities, from a map block laid out as the original's (112 words a row). */
void w2c_g5CityTiles(W2cG5 *g, const uint8_t *map);
/* Writes the loaded records back to a raw block (no count word). */
void w2c_g5CitiesRawOut(W2cG5 *g, uint8_t *records);
/* City records with no count word in front (3c04:0x157d), count of them. */
void w2c_g5CitiesRaw(W2cG5 *g, const uint8_t *records, int count);

/* The gold word of the first count 20-byte side records. */
void w2c_g5GoldIn(W2cG5 *g, const uint8_t *sides, int count);
void w2c_g5GoldOut(const W2cG5 *g, uint8_t *sides, int count);

#endif
