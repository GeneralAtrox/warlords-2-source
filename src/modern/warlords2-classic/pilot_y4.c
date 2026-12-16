#include "pilot_y.h"
#include "image_bridge.h"

#define CITY 0x41u /* city record size; fields are offsets from the cities block (3c04:0x157d) */

W2C_CALLEE(int16_t, w2c_gameTurnNumberBlocks, (void));


/* The wired bridge with the city table, the side's number, and when given the side records (gold, and the turn
   number from the original's callee), the enhanced flags and the unit traits loaded. */
static W2cBridge *production_bridge(uint8_t *cities, const uint8_t *side, const uint8_t *sides,
                                    const uint8_t *enhanced, const uint8_t *traits)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesRawIn(b, W2C_GAME_CITIES, cities);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    if (sides != NULL) {
        w2c_bridgeSidesIn(b, sides);
        b->turn.round = (uint16_t)W2C_CALL(w2c_gameTurnNumberBlocks)();
    }
    if (enhanced != NULL)
        w2c_bridgeWords8(b->turn.enhanced, enhanced);
    if (traits != NULL)
        w2c_bridgeTraitsIn(b, traits);
    return b;
}

/* 1.02 623c:0e5a (set_city_production): makes city `index` build `type`: the type goes to byte +0x2c, the build
   time of the type's slot (byte +0x1a + slot) to byte +0x2d, and the vector is set towards `target`
   (vectorFlag nonzero) or its flag word +0x31 cleared. Fails (0) when the slot's cost (signed byte +0x26 + slot, plus
   30) is above the side's gold (word +0 of the side's 0x14-byte record at 3c04:0x185) after turn 5. */
int16_t w2c_setCityProductionBlock(int16_t index, int16_t type, int16_t vectorFlag, int16_t target,
                                   uint8_t *cities, const uint8_t *side, const uint8_t *sides)
{
    W2cBridge *b = production_bridge(cities, side, sides, NULL, NULL);
    int16_t result = w2c_setCityProduction(&b->turn, index, type, vectorFlag, target);
    w2c_bridgeCitiesRawOut(b, W2C_GAME_CITIES, cities);
    return result;
}

/* 1.02 623c:103d (best_production_for): scores the city's four slots (types: signed bytes +0x16.., strength +0x1e, time
   +0x1a, movement +0x22 of the record) for `mode`: strength is raised by 2 for a side with the word at ds:0xf0 +
   side*2 set, capped at 9, plus 2 for a type whose trait byte 5 is 1; time grows by 1 when the strength is below 3 (not
   mode 6), capped at 10; mode 4 skips types without trait 0. The score is (10 - time) * timeWeight[mode] + strength *
   strengthWeight[mode] + movement * movementWeight[mode] / 2. `inspect` returns the best type (or -1); otherwise
   0 when none, else setCityProduction (vector when target is not -1) and 1. */
int16_t w2c_bestProductionForBlock(int16_t index, int16_t mode, int16_t target, int16_t inspect, uint8_t *cities,
                                   const uint8_t *side, const uint8_t *sides, const uint8_t *enhanced,
                                   const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                                   const uint8_t *movementWeight)
{
    W2cBridge *b = production_bridge(cities, side, sides, enhanced, traits);
    int16_t result = w2c_bestProductionFor(&b->turn, index, mode, target, inspect);
    (void)timeWeight; /* the live function holds the weight tables the original keeps at ds:0xa10.. */
    (void)strengthWeight;
    (void)movementWeight;
    w2c_bridgeCitiesRawOut(b, W2C_GAME_CITIES, cities);
    return result;
}

/* 1.02 6f8c:0dd7 (city_produce_army): makes an army record of the city's producing type (byte +0x2c): type, owner
   (+0x15), strength (slot byte +0x22, twice), time (+0x1e, plus 2 up to 9 for an enhanced side), city index, 0, half the
   cost (signed +0x26 / 2), clears the city's counter (+0x2d). With vector -1 it stands at (x, y), flagged on the map
   by markArmyTile; otherwise it starts at (-1 or, for a vector from index 100, -2; -1) with the vector in bits 1..7 of
   byte +0xf and 0x65 in +0x10. Null when no record is free. */
uint32_t w2c_cityProduceArmyBlockFar(int16_t index, int16_t x, int16_t y, int16_t vector, uint8_t *cities,
                                     uint8_t *armies, uint8_t *armyCount, const uint8_t *side,
                                     const uint8_t *enhanced, uint8_t *tiles)
{
    W2cBridge *b = production_bridge(cities, side, NULL, enhanced, NULL);
    W2cPoint tile;
    tile.x = x;
    tile.y = y;
    w2c_bridgeFullArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeTilesIn(b, tiles, W2C_GAME_CELLS);
    W2cSelectedArmy *army = w2c_cityProduceArmy(&b->turn, index, tile, vector);
    w2c_bridgeCitiesRawOut(b, W2C_GAME_CITIES, cities);
    w2c_bridgeArmiesOut(b, 1000, armies);
    w2c_bridgePut(armyCount, 0, b->world.army_count);
    w2c_bridgeTilesOut(b, tiles, W2C_GAME_CELLS);
    /* The original's DX:AX: a record of the army block at 1e1d:0x8880. */
    return army ? (0x1e1du << 16) | (uint32_t)(0x8880 + (army - b->armies) * W2C_BRIDGE_ARMY) : 0;
}

uint8_t *w2c_cityProduceArmyBlock(int16_t index, int16_t x, int16_t y, int16_t vector, uint8_t *cities,
                                  uint8_t *armies, uint8_t *armyCount, const uint8_t *side, const uint8_t *enhanced,
                                  uint8_t *tiles)
{
    uint32_t packed = w2c_cityProduceArmyBlockFar(index, x, y, vector, cities, armies, armyCount, side, enhanced, tiles);
    return packed ? armies + ((packed & 0xffffu) - 0x8880u) : NULL;
}

/* 1.02 6bd8:0381 (produce_garrison): the city makes an army at its own tile (vector -1), whose byte +7 is cleared; the
   city's producing type becomes 0xff and its counter 0, and the tile (second byte) gets 0x10. */
void w2c_produceGarrisonBlock(int16_t index, uint8_t *cities, uint8_t *armies, uint8_t *armyCount,
                              const uint8_t *side, const uint8_t *enhanced, uint8_t *tiles)
{
    W2cBridge *b = production_bridge(cities, side, NULL, enhanced, NULL);
    w2c_bridgeFullArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeTilesIn(b, tiles, W2C_GAME_CELLS);
    w2c_produceGarrison(&b->turn, index);
    w2c_bridgeCitiesRawOut(b, W2C_GAME_CITIES, cities);
    w2c_bridgeArmiesOut(b, 1000, armies);
    w2c_bridgePut(armyCount, 0, b->world.army_count);
    w2c_bridgeTilesOut(b, tiles, W2C_GAME_CELLS);
}


/* 1.02 6bd8:025a (neutral_production_turn): from turn 2 on (word 3c04:0x11a), each neutral city (owner 15) standing
   on a city tile with nonzero byte +0x30 counts its production down (byte +0x2d); at zero it makes a garrison army.
   A neutral city not building and with fewer than 4 armies on its tile picks a production with mode 2 and no
   vector. The original's call to bestProductionFor passes 3 of its 4 words; the fourth (inspect) is the caller's saved
   DI, taken as 0 here. */
void w2c_doNeutralProductionBlock(const uint8_t *turnWord, const uint8_t *cityCount, uint8_t *cities,
                                  uint8_t *tiles, const uint8_t *classes,
                                  uint8_t *armies, uint8_t *armyCount, const uint8_t *side, const uint8_t *sides,
                                  const uint8_t *enhanced, const uint8_t *traits, const uint8_t *timeWeight,
                                  const uint8_t *strengthWeight, const uint8_t *movementWeight, uint8_t *tileList)
{
    W2cBridge *b = production_bridge(cities, side, sides, enhanced, traits);
    (void)timeWeight; /* the live function holds the weight tables the original keeps at ds:0xa10.. */
    (void)strengthWeight;
    (void)movementWeight;
    b->rules.city_count = w2c_bridgeWord(cityCount, 0);
    b->turn.neutral_level = w2c_bridgeWord(turnWord, 0);
    w2c_bridgeFullArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeTilesIn(b, tiles, W2C_GAME_CELLS);
    w2c_bridgeClassesIn(b, classes);
    w2c_doNeutralProduction(&b->turn);
    w2c_bridgeArmyListOut(b, tileList);
    w2c_bridgeCitiesRawOut(b, W2C_GAME_CITIES, cities);
    w2c_bridgeArmiesOut(b, 1000, armies);
    w2c_bridgePut(armyCount, 0, b->world.army_count);
    w2c_bridgeTilesOut(b, tiles, W2C_GAME_CELLS);
}
