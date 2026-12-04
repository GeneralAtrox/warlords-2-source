#include "pilot_c.h"
#include "computer.h"
#include "turn.h"
#include "search.h"

/* The original data is little-endian 16-bit words in byte blocks with its own layout. */
static uint16_t get16(const uint8_t *p, uint16_t at) { return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }
static void put16(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

/* 1b62:0024 - offset of an army-type record in the data segment: 29 bytes each from 0x60b, type 15 sits at 0x6f3. */
int w2c_armyTypeRecordOffset(int type)
{
    return (int16_t)type == 15 ? 0x6f3 : (int16_t)((int16_t)type * 0x1d + 0x60b);
}

/* 1b62:0906 - tag byte of an 8-byte record (signed, byte +5), or 0xff when its first two words are both zero. */
int w2c_signedTagOrEmpty(const uint8_t *record)
{
    if (get16(record, 0) == 0 && get16(record, 2) == 0)
        return 0xff;
    return (int8_t)record[5];
}

/* 5db9:0481 - for each of the 8 sides that is present (word at 0x137), set its side-type word (0xd0) to flag != 0. */
void w2c_setSideTypesFromFlag(const uint8_t *side_present, uint8_t *side_types, int16_t flag)
{
    for (int i = 7; i >= 0; --i)
        if (get16(side_present, (uint16_t)(i * 2)) != 0)
            put16(side_types, (uint16_t)(i * 2), flag != 0);
}

/* 1b62:0044 - index of the army record (22 bytes from 0x8880 in the army segment) a far pointer points at, else 0. */
int w2c_armyIndexFromFarPointer(const uint8_t *army_count, uint16_t offset, uint16_t segment, uint16_t army_segment)
{
    for (uint16_t n = get16(army_count, 0); n != 0;) {
        uint16_t k = --n;
        if (segment == army_segment && (uint16_t)(k * 0x16 + 0x8880) == offset)
            return k;
    }
    return 0;
}

/* 1b62:024e - far pointer to the lowest army record standing on tile (x, y), or 0; with none, clear map flag 0x10 there. */
uint32_t w2c_armyAtTileOrClearFlag(const uint8_t *army_count, const uint8_t *armies, uint8_t *map, const uint8_t *tile,
                                   uint16_t army_segment)
{
    uint16_t x = get16(tile, 0), y = get16(tile, 2), found = 0, matches = 0;
    for (uint16_t n = get16(army_count, 0); n != 0;) {
        uint16_t k = --n, at = (uint16_t)(k * 0x16);
        if (get16(armies, at) == x && get16(armies, (uint16_t)(at + 2)) == y) {
            ++matches;
            found = (uint16_t)(at + 0x8880);
        }
    }
    if (matches == 0)
        map[(uint16_t)((uint16_t)(y * 0xe0 + x * 2) + 1)] &= 0xef;
    return matches ? ((uint32_t)army_segment << 16) | found : 0;
}

/* 7563:1a9b - pick a random available magic item type from 28 six-byte rows (byte +0 nonzero), 0x19 when none. */
int w2c_randomMagicalType(W2cRandom *random, const uint8_t *table)
{
    int16_t available = 0, i, seen = 0;
    for (i = 0; i < 0x1c; ++i)
        if (table[i * 6])
            ++available;
    int16_t pick = w2c_dice(random, 1, available, -1);
    for (i = 0; i < 0x1c; ++i)
        if (table[i * 6]) {
            if (seen == pick)
                break;
            ++seen;
        }
    if (i > 0x1b || i < 0 || table[i * 6] == 0)
        i = 0x19;
    return i;
}

/* 513d:05e3 - scan the 112x156 map for terrain 0x60 and start a city record (65 bytes) on each: x, y, owner 0x0f, a 3..5 roll. */
void w2c_registerCityTilesFromMap(W2cRandom *random, const uint8_t *map, uint8_t *city_count, uint8_t *cities)
{
    uint16_t count = 0;
    for (uint16_t y = 0; y < 0x9c; ++y)
        for (uint16_t x = 0; x < 0x70; ++x) {
            if (map[(uint16_t)(y * 0xe0 + x * 2)] != 0x60)
                continue;
            uint8_t *record = cities + (uint16_t)(count * 0x41);
            put16(record, 0, x);
            put16(record, 2, y);
            record[0x15] = 0x0f;
            record[0x14] = (uint8_t)w2c_dice(random, 1, 3, 2);
            ++count;
        }
    put16(city_count, 0, count);
}

/*
 * 6087:1736 - 1 when army record 'record' (29 bytes from 0xcff: flag byte +0 == 1, x word +3, y word +5) is in use,
 * has a visible tile within one step, and does not stand on a city of another side. The visibility, city and map
 * lookups go through the already rebuilt visibleNearArmy and getCityAt on a minimal turn built from the blocks.
 * owner_before_cities is the data byte at 0x1551 that the original reads when getCityAt finds no city (index -1).
 */
int w2c_armyRecordVisibleToSide(int record, const uint8_t *records, const uint8_t *visibility, const uint8_t *map,
                                const uint8_t *terrain_classes, const uint8_t *city_count, const uint8_t *cities,
                                const uint8_t *owner_before_cities, const uint8_t *current_side)
{
    uint16_t at = (uint16_t)(record * 0x1d);
    W2cPoint tile = {(int16_t)get16(records, (uint16_t)(at + 3)), (int16_t)get16(records, (uint16_t)(at + 5))};
    if (records[at] != 1)
        return 0;

    W2cCity list[100];
    int16_t n = (int16_t)get16(city_count, 0);
    for (int16_t i = 0; i < n && i < 100; ++i) {
        list[i].position.x = (int16_t)get16(cities, (uint16_t)(i * 0x41));
        list[i].position.y = (int16_t)get16(cities, (uint16_t)(i * 0x41 + 2));
        list[i].owner = cities[(uint16_t)(i * 0x41 + 0x15)];
    }
    W2cSearch search = {.visibility = visibility, .cities = list, .city_count = n < 100 ? n : 100};
    W2cMovement movement = {0};
    W2cSelection selection = {0};
    W2cArmyWorld world = {0};
    W2cTurn turn = {0};
    movement.search = &search;
    selection.movement = &movement;
    world.selection = &selection;
    turn.world = &world;

    if (!w2c_visibleNearArmy(&turn, tile))
        return 0;
    if (terrain_classes[map[(uint16_t)(tile.y * 0xe0 + tile.x * 2)]] != 10)
        return 1;
    int16_t city = w2c_getCityAt(&turn, tile);
    uint8_t owner = city < 0 ? *owner_before_cities : cities[(uint16_t)(city * 0x41 + 0x15)];
    return (int8_t)owner == (int16_t)get16(current_side, 0);
}
