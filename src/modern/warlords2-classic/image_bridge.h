#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_H

#include "game_world.h"
#include "production.h"
#include <stdint.h>

/* Comparison library only (W2C_COMPARE). A pilot wrapper takes the original's
 * memory as blocks with the DOS byte layout; the bridge turns those blocks
 * into the live game's structures, the wrapper calls the LIVE function, and
 * the bridge writes the changed fields back. No game rule lives here: only
 * the record layouts that game_world.c and game_files.c read.
 *
 * Layouts (scenario segment 3c04 unless noted):
 *   armies  2e1d:0x8880, 22-byte records (count word 3c04:0x181)
 *   cities  0x157b: count word, then 65-byte records
 *   sites   0x80f: count word, then 31-byte records
 *   items   0xce9: 22 records of 29 bytes
 *   sides   0x185: eight 20-byte records (gold +0, home +4, capitol +0xe)
 *   map     2e1d:0, row-major tile words, 112 per row
 *   classes 0x710, 256 terrain classes */

enum { W2C_BRIDGE_ARMY = 22, W2C_BRIDGE_CITY = 65, W2C_BRIDGE_SITE = 31, W2C_BRIDGE_ITEM = 29,
       W2C_BRIDGE_SIDE = 20 };

typedef struct W2cBridge {
    W2cTurn turn;
    W2cArmyWorld world;
    W2cSelection selection;
    W2cMovement movement;
    W2cSearch rules;
    W2cPathCache cache;
    W2cCity cities[W2C_GAME_CITIES];
    W2cCityProduction production[W2C_GAME_CITIES];
    uint8_t defence[W2C_GAME_CITIES], region[W2C_GAME_CITIES];
    W2cSelectedArmy armies[1000];
    W2cSite sites[W2C_GAME_SITES];
    uint8_t site_contents[W2C_GAME_SITES], site_guards[W2C_GAME_SITES];
    W2cItem items[22];
    uint8_t diplomacy[80], fly[W2C_UNIT_TYPES], traits[W2C_UNIT_TYPES * 6];
    uint16_t tiles[W2C_GAME_CELLS];
    uint8_t terrain[W2C_GAME_CELLS];
    int16_t weights[W2C_GAME_CELLS];
    uint8_t classes[256];
} W2cBridge;

/* The one bridge, zeroed and wired as w2c_gameConnect wires w2c_game:
 * turn -> world -> selection -> movement -> rules, cities, production,
 * armies (capacity 1000, count 0), sites, items, diplomacy and fly flags. */
W2cBridge *w2c_bridgeReset(void);

int16_t w2c_bridgeWord(const uint8_t *p, unsigned offset);
void w2c_bridgePut(uint8_t *p, unsigned offset, int16_t value);
W2cPoint w2c_bridgePoint(const uint8_t *p, unsigned offset);
void w2c_bridgePutPoint(uint8_t *p, unsigned offset, W2cPoint value);

/* Army records: count of them from records (the count word is the caller's). */
void w2c_bridgeArmyIn(W2cSelectedArmy *army, const uint8_t *record);
void w2c_bridgeArmyOut(const W2cSelectedArmy *army, uint8_t *record);
void w2c_bridgeArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records);
void w2c_bridgeArmiesOut(const W2cBridge *b, int16_t count, uint8_t *records);
/* The city table at 3c04:0x157b (count word first): positions, owners,
 * defence, region and production. Out writes only those fields back. */
void w2c_bridgeCitiesIn(W2cBridge *b, const uint8_t *table);
void w2c_bridgeCitiesOut(const W2cBridge *b, uint8_t *table);
/* The site table at 3c04:0x80f (count word first). */
void w2c_bridgeSitesIn(W2cBridge *b, const uint8_t *table);
void w2c_bridgeSitesOut(const W2cBridge *b, uint8_t *table);
/* The 22 item records at 3c04:0xce9. */
void w2c_bridgeItemsIn(W2cBridge *b, const uint8_t *records);
void w2c_bridgeItemsOut(const W2cBridge *b, uint8_t *records);
/* The eight side records at 3c04:0x185: gold, home and capitol. */
void w2c_bridgeSidesIn(W2cBridge *b, const uint8_t *sides);
void w2c_bridgeSidesOut(const W2cBridge *b, uint8_t *sides);
/* Map words (row-major, 112 per row) of rows rows, and the class table. */
void w2c_bridgeMapIn(W2cBridge *b, const uint8_t *map, int rows);
void w2c_bridgeClassesIn(W2cBridge *b, const uint8_t *classes);
/* Eight words each: active 3c04:0x137, levels 0xd0, order 0x163. */
void w2c_bridgeWords8(int16_t *out, const uint8_t *words);
void w2c_bridgePutWords8(uint8_t *words, const int16_t *in);

#endif
