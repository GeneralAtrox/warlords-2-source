#include "pilot_e.h"
#include <string.h>
#include "startup.h"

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

/* Loot block (data segment 0x410e): words at +0 and +12 are per-unit loot value and unit type (up to 3), +6 the total,
   +8 the first slot taken, +10 how many units were taken. City records are 65 bytes from segment 0x2c04:0x157d:
   +20 defence, +22 the production block, production slot k byte at +22+k. */
static void take_unit(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city, uint16_t slot)
{
    uint8_t *record = cities + (uint16_t)(city * 0x41);
    int16_t unit = (int8_t)record[(uint16_t)(slot + 22)];
    uint8_t row[W2C_TYPE_BYTES] = {0};
    w2c_armytypeLookup(unit_records, unit, row);
    uint16_t price = get16(row, 30);
    if (price & 0x8000)
        price = (uint16_t)(0u - price);
    int16_t value = (int16_t)((int16_t)price / 2);
    uint16_t n = get16(loot, 10);
    put16(loot, (uint16_t)(12 + n * 2), (uint16_t)unit);
    put16(loot, (uint16_t)(n * 2), (uint16_t)value);
    put16(loot, 6, (uint16_t)(get16(loot, 6) + (uint16_t)value));
    put16(loot, 10, (uint16_t)(n + 1));
    record[(uint16_t)(slot + 22)] = 0xff;
}

static void refresh_defence(uint8_t *cities, int16_t city)
{
    uint8_t *record = cities + (uint16_t)(city * 0x41);
    record[20] = (uint8_t)w2c_cityComputeDefence((const W2cCityProduction *)(record + 22));
}

/* 63fa:0886 - pillage: the city's last production unit (slot count-1) is taken, its half-price noted in the loot block,
   its slot emptied (0xff) and the defence byte worked out again. Does nothing when the city has no units. */
void w2c_cityApplyPillage(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city)
{
    put16(loot, 10, 0);
    put16(loot, 6, 0);
    int16_t count = w2c_cityProductionCount((const W2cCityProduction *)(cities + (uint16_t)(city * 0x41) + 22));
    if (count < 1)
        return;
    put16(loot, 8, (uint16_t)(count - 1));
    take_unit(loot, unit_records, cities, city, (uint16_t)(count - 1));
    refresh_defence(cities, city);
}

/* 63fa:0941 - sack: every production unit after the first (slots 1..count-1) is taken the same way. The loot block's
   +8 word is set to 1 first. Does nothing when the city has fewer than two units. */
void w2c_cityApplySack(uint8_t *loot, const uint8_t *unit_records, uint8_t *cities, int16_t city)
{
    put16(loot, 10, 0);
    put16(loot, 6, 0);
    put16(loot, 8, 1);
    int16_t count = w2c_cityProductionCount((const W2cCityProduction *)(cities + (uint16_t)(city * 0x41) + 22));
    if (count <= 1)
        return;
    for (int16_t slot = 1; slot < count; ++slot)
        take_unit(loot, unit_records, cities, city, (uint16_t)slot);
    refresh_defence(cities, city);
}
