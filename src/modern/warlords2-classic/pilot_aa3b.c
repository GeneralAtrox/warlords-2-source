#include "pilot_aa3.h"
#include "city_conquest.h"
#include "image_bridge.h"

/* 5db9:0656 (FUN_5db9_0656). The original first locks the AI data (with ds:0x834 and ds:0x836 set the lock is
   skipped and the far pointer ds:0x40ea is used as it stands); natively the table is the block. */
int16_t w2c_cityNeighbourListBlock(int16_t city, uint16_t key, uint8_t *neighbours, uint8_t *costs,
                                   const uint8_t *table)
{
    int16_t found = 0;
    for (int i = 5; i >= 0; --i) {
        if (table[city * 6 + i] == key)
            found = 1;
        if (neighbours != NULL)
            neighbours[i] = table[city * 6 + i];
        if (costs != NULL)
            costs[i] = table[city * 6 + i + 600];
    }
    return found;
}

/* 1.11 scenario words from 0xc0: personality, controller, then razing at 0x114. */
static void load_policy(W2cBridge *b, const uint8_t *policy, const uint8_t *razing)
{
    if (!policy) return;
    b->rules.edition = W2C_CLASSIC_111;
    w2c_bridgeWords8(b->turn.computer->personality, policy);
    w2c_bridgeWords8(b->turn.levels, policy + 0x10);
    b->turn.computer->combat->allow_raze = w2c_bridgeWord(razing, 0) != 0;
}

/* 1.02 563e:1a2a (auto_str_is_being_pillaged) runs the live w2c_computerPillageCity on six city records. The
   announcement it builds at ds:0x5c88 is the screen's. */
void w2c_computerPillageCityBlock(const uint8_t *policy, const uint8_t *razing, W2cRandom *r, int16_t city, const uint8_t *side, uint8_t *cities, uint8_t *income,
                                  uint8_t *sides, uint8_t *loot, const uint8_t *unitRecords)
{
    W2cBridge *b = w2c_bridgeLootIn(r, side, sides, income, unitRecords, cities, 6, NULL, loot);
    load_policy(b, policy, razing);
    w2c_computerPillageCity(&b->turn, city);
    w2c_bridgeLootOut(b, sides, income, cities, 6, loot);
}
/* 1.02 563e:199c (auto_str_is_being_sacked) runs the live w2c_computerSackCity the same way. */
void w2c_computerSackCityBlock(const uint8_t *policy, const uint8_t *razing, W2cRandom *r, int16_t city, const uint8_t *side, uint8_t *cities, uint8_t *income,
                               uint8_t *sides, uint8_t *loot, const uint8_t *unitRecords)
{
    W2cBridge *b = w2c_bridgeLootIn(r, side, sides, income, unitRecords, cities, 6, NULL, loot);
    load_policy(b, policy, razing);
    w2c_computerSackCity(&b->turn, city);
    w2c_bridgeLootOut(b, sides, income, cities, 6, loot);
}
/* 1.02 563e:1864 (auto_str_is_being_razed) runs the live w2c_computerRazeCity on six city records and the neighbour
   table (ds:0x40ea) and the map (2e1d:0). A kept city returns -1; a razed one returns what the original's rescan for the next target
   (623c:1851, the live caller's w2c_chooseAlternateCity) finds, run as the original on the records written back. */
int16_t w2c_computerRazeCityBlock(const uint8_t *policy, const uint8_t *razing, W2cRandom *r, int16_t city, int16_t anyNeighbours, const uint8_t *side,
                                  uint8_t *cities, uint8_t *income, uint8_t *sides, uint8_t *loot, const uint8_t *table,
                                  const uint8_t *unitRecords, uint8_t *map)
{
    W2cBridge *b = w2c_bridgeLootIn(r, side, sides, income, unitRecords, cities, 6, table, loot);
    load_policy(b, policy, razing);
    int razed;
    w2c_bridgeTilesIn(b, map, W2C_GAME_CELLS);
    razed = w2c_computerRazeCity(&b->turn, city, anyNeighbours);
    w2c_bridgeTilesOut(b, map, W2C_GAME_CELLS);
    w2c_bridgeLootOut(b, sides, income, cities, 6, loot);
    if (!razed) return -1;
    if (policy) {
        const uint8_t *record = cities + city * 0x41;
        return W2C_CALL(w2c_rescanRazedCity)(w2c_bridgeWord(record, 0), w2c_bridgeWord(record, 2));
    }
    return W2C_CALL(w2c_rescanLeaderAlternateBlocksaa3)();
}
