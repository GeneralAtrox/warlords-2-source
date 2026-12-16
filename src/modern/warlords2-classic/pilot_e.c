#include "pilot_e.h"
#include <string.h>
#include "startup.h"
#include "image_bridge.h"
#include "city_conquest.h"

/* The original data is little-endian 16-bit words in byte blocks with its own layout. */
static uint16_t get16(const uint8_t *p, uint16_t at) { return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }
static void put16(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

/* 4fef:0c9d - bit k (k = 0..7) is set when the neighbour of (x, y) in direction k is off the 112 x 156 map or its
   terrain byte (workspace +0x6120 + y*0x70 + x) is 1, 2 or 3. Direction k's offsets are the word pair at +0xbc + 4k. */
uint16_t w2c_mapNeighbourTerrainBlockedMask(const uint8_t *workspace, int16_t x, int16_t y)
{
    uint16_t mask = 0;
    for (uint16_t k = 0; k < 8; ++k) {
        int16_t nx = (int16_t)(x + (int16_t)get16(workspace, (uint16_t)(k * 4 + 0xbc)));
        int16_t ny = (int16_t)(y + (int16_t)get16(workspace, (uint16_t)(k * 4 + 0xbe)));
        int blocked = nx < 0 || ny < 0 || nx >= 0x70 || ny >= 0x9c;
        uint8_t tile = workspace[(uint16_t)(ny * 0x70 + nx + 0x6120)];
        if (tile == 2 || tile == 3 || tile == 1)
            blocked = 1;
        if (blocked)
            mask |= (uint16_t)(1u << k);
    }
    return mask;
}

/* 513d:028c - scan the map (terrain byte 10 = city tile) column by column, y within x. Each tile that is 10 with no 10
   above it or to its left is the top-left of a city: workspace word +0xa84 goes up by one and (x, y) is added as the next
   65-byte city record (x at +0, y at +2 from 0x157d). city_block starts at the city count word (0x157b), records at +2. */
void w2c_collectCityTopLeftTiles(uint8_t *workspace, uint8_t *city_block)
{
    for (int16_t x = 0; x < 0x70; ++x) {
        for (int16_t y = 0; y < 0x9c; ++y) {
            uint16_t at = (uint16_t)(y * 0x70 + x + 0x6120);
            if (workspace[at] != 10 || workspace[(uint16_t)(at - 0x70)] == 10 || workspace[(uint16_t)(at - 1)] == 10)
                continue;
            put16(workspace, 0xa84, (uint16_t)(get16(workspace, 0xa84) + 1));
            uint16_t record = (uint16_t)(get16(city_block, 0) * 0x41 + 2);
            put16(city_block, record, (uint16_t)x);
            put16(city_block, (uint16_t)(record + 2), (uint16_t)y);
            put16(city_block, 0, (uint16_t)(get16(city_block, 0) + 1));
        }
    }
}

/* 63fa:0886 (city_apply_pillage) and 63fa:0941 (city_apply_sack): the live w2c_cityApplyPillage and w2c_cityApplySack
   on the loot list at ds:0x410e (values +0, total +6, first slot +8, count +10, unit types +12), the unit records and
   the 80 city records (defence +20, production slots +22). */
void w2c_cityApplyPillageBlock(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_bridgeCombatTurn(b, unit_records);
    w2c_bridgeCombatCitiesIn(b, NULL, cities, 80);
    w2c_bridgeLootListIn(t, loot);
    w2c_cityApplyPillage(t, city);
    w2c_bridgeCombatCitiesOut(b, cities, 80);
    w2c_bridgeLootListOut(t, loot);
}

void w2c_cityApplySackBlock(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_bridgeCombatTurn(b, unit_records);
    w2c_bridgeCombatCitiesIn(b, NULL, cities, 80);
    w2c_bridgeLootListIn(t, loot);
    w2c_cityApplySack(t, city);
    w2c_bridgeCombatCitiesOut(b, cities, 80);
    w2c_bridgeLootListOut(t, loot);
}
