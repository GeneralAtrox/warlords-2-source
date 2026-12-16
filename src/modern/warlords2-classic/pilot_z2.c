#include "pilot_z2.h"

#include "pilot_p.h"
#include "pilot_z.h"
#include "pilot_zw.h"
#include "image_bridge.h"
#include "turn.h"
#include "economy.h"
#include "startup.h"

#include <string.h>

/* Original callees (hooks: nearestCity in pilot_zh.c, defined here: the other two). 828e:04fa picks the nearest
   city of an owner; 7563:0b47 (standard_planted_at) says whether the side's standard is planted and where;
   1b62:007d (armies_at_tile) fills the far-pointer list at ds:0x5e1e with the armies on a tile. */
W2C_CALLEE(int16_t, w2c_nearestCityBlocks, (int16_t x, int16_t y, int16_t owner, int16_t visibleOnly));
W2C_CALLEE_HOOK(int16_t, w2c_standardPlantedAtBlocks, (int16_t side, int16_t *x, int16_t *y))
W2C_CALLEE_HOOK(uint32_t, w2c_armiesAtTileBlocks, (int16_t x, int16_t y, int16_t *count))

/* 1.02 828e:0372 (compute_income): clears the eight income words (ds:0x5dca), adds every city's income word
   (+0x2a of the record) to its owner (owner byte +0x15, signed, below 8 only), then adds for each side the
   side's per-city gold (side_gold_per_city) times its city count (ds:0x5dea). */
void w2c_recalcIncomeBlock(const uint8_t *cities, uint8_t *income, const uint8_t *counts, const uint8_t *armyCount,
                           uint8_t *armies, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items, uint8_t *names)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cities, 0), cities + 2);
    w2c_bridgeWords8(b->turn.cities_owned, counts);
    w2c_bridgeArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeItemsIn(b, items + 9);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    w2c_recalcIncome(&b->turn);
    w2c_bridgePutWords8(income, b->turn.economy.income);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
}

/* 1.02 8cc6:0827 (apply_income), 1.02a 8cd0:088a, 1.11 9085:085d: the live w2c_applyIncome on the blocks
   recalc_income and compute_upkeep read and write, the current side (3c04:0x110) and its gold (word +0 of its
   0x14-byte side record at 3c04:0x185). edition is the W2cSearchEdition the original runs as (1.11 caps). */
void w2c_applyIncomeBlock(int16_t edition, const uint8_t *side, uint8_t *sides, uint8_t *income, uint8_t *upkeep,
                          const uint8_t *cities, const uint8_t *counts, const uint8_t *armyCount, uint8_t *armies,
                          uint8_t *itemCount, uint8_t *itemIds, uint8_t *items, uint8_t *names)
{
    W2cBridge *b = w2c_bridgeReset();
    int16_t s = w2c_bridgeWord(side, 0);
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cities, 0), cities + 2);
    w2c_bridgeWords8(b->turn.cities_owned, counts);
    w2c_bridgeArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeItemsIn(b, items + W2C_BRIDGE_ITEM_BASE);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    w2c_bridgeWords8(b->turn.economy.income, income);
    w2c_bridgeWords8(b->turn.economy.upkeep, upkeep);
    w2c_bridgeSidesIn(b, sides);
    b->rules.current_side = s;
    b->rules.edition = (W2cSearchEdition)edition;
    w2c_applyIncome(&b->turn);
    w2c_bridgePutWords8(income, b->turn.economy.income);
    w2c_bridgePutWords8(upkeep, b->turn.economy.upkeep);
    w2c_bridgePut(sides, (unsigned)(uint16_t)(s * W2C_BRIDGE_SIDE), b->turn.gold[s]);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
}

/* 1.02 828e:0651 (delivery_destination_at): the nearest city of the current side to (x, y); but if the side's
   standard is planted and nearer than that city by map distance, the side number plus 100. */
int16_t w2c_deliveryDestinationAtBlock(int16_t x, int16_t y, const uint8_t *side, const uint8_t *cities,
                                       const uint8_t *items, const uint8_t *fogMap, const uint8_t *hiddenMap)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint tile;
    tile.x = x;
    tile.y = y;
    w2c_bridgeCitiesIn(b, cities);
    w2c_bridgeItemsIn(b, items + 9);
    w2c_bridgeVisibilityIn(b, fogMap);
    b->rules.hidden_map = w2c_bridgeWord(hiddenMap, 0);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    return w2c_deliveryDestinationAt(&b->turn, tile);
}

/* 1.02 8cc6:05fb (reset_movement): for each placed army (x not negative) of the current side: the movement
   (+7) becomes the top-up (+6) plus the old value capped at 2 (signed), or that cap plus 20 when flag 0x1000 is
   set; an army whose +0x12/+0x14 equal its own tile loses them (-1). Then for each hero (type 0x1c) carrying a
   double-move item (type 6), every army on its tile gets its +6 added to +7 (armies_at_tile). Finally movement
   above 99 (signed) of any army of the side is set to 99. */
void w2c_resetMovementBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies, uint8_t *list,
                            uint8_t *itemCount, uint8_t *itemIds, uint8_t *items, uint8_t *names,
                            const uint8_t *typeTable)
{
    W2cBridge *b = w2c_bridgeReset();
    int16_t count = zSWord(armyCount, 0);

    w2c_bridgeArmiesIn(b, count, armies);
    w2c_bridgeItemsIn(b, items + W2C_BRIDGE_ITEM_BASE);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    b->rules.current_side = zSWord(side, 0);
    b->world.strength = (const int8_t *)typeTable;
    w2c_resetMovement(&b->turn);
    w2c_bridgeArmiesOut(b, count, armies);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
    w2c_bridgeArmyListOut(b, list);
}

/* 1.02 8cc6:089d (clear_city_army_movement_flag): for each army of the current side with any flag bit set in
   +0xc, clears flag 0x1000 when its tile is inside a city. */
void w2c_disembarkCityArmiesBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                  const uint8_t *cities)
{
    W2cBridge *b = w2c_bridgeReset();
    int16_t count = w2c_bridgeWord(armyCount, 0);
    w2c_bridgeArmiesIn(b, count, armies);
    w2c_bridgeCitiesIn(b, cities);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_disembarkCityArmies(&b->turn);
    w2c_bridgeArmiesOut(b, count, armies);
}

/* 1.02 8c07:0113 (reset_current_player_army_flags): clears flags 0x40 and 0x200 (+0xc) of every army whose owner
   byte equals the current side's low byte, copies words +4 and +6 of the side's record (3c04:0x185 + side*0x14)
   to ds:0x3250 and ds:0x3252, and returns 1. */
int16_t w2c_resetArmyOrderFlagsBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                     const uint8_t *sides, uint8_t *pos)
{
    static W2cComputer computer;
    W2cBridge *b = w2c_bridgeReset();
    int16_t count = zSWord(armyCount, 0);

    memset(&computer, 0, sizeof(computer));
    b->turn.computer = &computer;
    w2c_bridgeArmiesIn(b, count, armies);
    w2c_bridgeSidesIn(b, sides);
    b->rules.current_side = zSWord(side, 0);
    w2c_resetArmyOrderFlags(&b->turn);
    w2c_bridgeArmiesOut(b, count, armies);
    w2c_bridgePutPoint(pos, 0, computer.last_army);
    return 1;
}

/* 1.02 8c07:040e (cycle_to_nearest_eligible_army): the live w2c_findNextAvailableArmy on the armies (22-byte
   records at 2e1d:0x8880, count 3c04:0x181), the side's low byte (3c04:0x110) and the last position at
   ds:0x3250/0x3252. Returns the chosen army's far pointer (armySegment:offset), or 0 for none. */
uint32_t w2c_findNextAvailableArmyBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies, uint8_t *pos,
                                        uint16_t armySegment)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int16_t count = zSWord(armyCount, 0);
    W2cSelectedArmy *found;
    w2c_bridgeArmiesIn(g->b, count, armies);
    g->b->rules.current_side = side[0];
    g->ai.last_army = w2c_bridgePoint(pos, 0);
    found = w2c_findNextAvailableArmy(&g->b->turn);
    w2c_bridgeArmiesOut(g->b, count, armies);
    w2c_bridgePutPoint(pos, 0, g->ai.last_army);
    return found ? ((uint32_t)armySegment << 16) | w2c_bridgeArmyOffset(g->b, found) : 0;
}

/* 1.02 8c07:0000 (mark_eligible_army_tiles): for each army of the current side (owner byte equals the side's low
   byte) without flag 1 and with movement (+7) not below +6 (signed bytes): when its tile's terrain class
   (classes[map tile byte]) is 7, 4, 5, 1, 8 or 9, or the flag map byte at (x, y) has any of bits 0x1f, sets
   bit 0x20 in the high byte of the map word at (x, y) (rows of 0xe0 bytes, 2 per tile). */
void w2c_fortifyStationaryArmiesBlock(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies,
                                      uint8_t *map, const uint8_t *flagMap, const uint8_t *classes)
{
    W2cBridge *b = w2c_bridgeReset();

    w2c_bridgeArmiesIn(b, zSWord(armyCount, 0), armies);
    w2c_bridgeTilesIn(b, map, 4 * W2C_MAP_WIDTH);
    w2c_bridgeClassesIn(b, classes);
    b->rules.current_side = zSWord(side, 0);
    b->rules.visibility = flagMap;
    w2c_fortifyStationaryArmies(&b->turn);
    w2c_bridgeTilesOut(b, map, 4 * W2C_MAP_WIDTH);
}

/* 1.02 6bd8:0000 (set_city_tiles): writes the tile numbers of a city's 2x2 footprint at the city's (x, y) (words
   +0, +2) into the low byte of four map words: base + 0, 1, 0x10, 0x11 where base is 0x62 + 2*tile (tile below
   6) or 0x80 + 2*(tile - 6) (tile 6 up; tile 15 counts as -1). */
void w2c_setCityTilesBlock(const uint8_t *city, int16_t tile, uint8_t *map)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeTilesIn(b, map, 512);
    w2c_setCityTiles(&b->world, w2c_bridgePoint(city, 0), tile);
    w2c_bridgeTilesOut(b, map, 512);
}
