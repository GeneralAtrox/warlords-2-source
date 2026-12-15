/* Comparison library only: see image_bridge_g1.h. */
#include "image_bridge_g1.h"
#include <string.h>

enum { CITY_BYTES = W2C_BRIDGE_CITY, SITE_BYTES = W2C_BRIDGE_SITE };

static uint8_t table[2 + CITY_BYTES * W2C_GAME_CITIES];
static uint8_t site_table[2 + SITE_BYTES * W2C_GAME_SITES];

static int limit(int16_t count, int most)
{
    return count < 0 ? 0 : count > most ? most : count;
}

void w2c_g1TilesIn(W2cBridge *b, const uint8_t *map, unsigned words)
{
    if (words > W2C_GAME_CELLS) words = W2C_GAME_CELLS;
    for (unsigned i = 0; i < words; ++i) b->tiles[i] = (uint16_t)w2c_bridgeWord(map, 2 * i);
}

void w2c_g1TilesOut(const W2cBridge *b, uint8_t *map, unsigned words)
{
    if (words > W2C_GAME_CELLS) words = W2C_GAME_CELLS;
    for (unsigned i = 0; i < words; ++i) w2c_bridgePut(map, 2 * i, (int16_t)b->tiles[i]);
}

void w2c_g1CitiesIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    int n = limit(count, W2C_GAME_CITIES);
    memset(table, 0, sizeof(table));
    w2c_bridgePut(table, 0, count);
    memcpy(table + 2, records, (size_t)n * CITY_BYTES);
    w2c_bridgeCitiesIn(b, table);
}

void w2c_g1CitiesOut(const W2cBridge *b, uint8_t *records)
{
    int n = limit(b->rules.city_count, W2C_GAME_CITIES);
    w2c_bridgeCitiesOut(b, table);
    memcpy(records, table + 2, (size_t)n * CITY_BYTES);
}

void w2c_g1SitesIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    int n = limit(count, W2C_GAME_SITES);
    memset(site_table, 0, sizeof(site_table));
    w2c_bridgePut(site_table, 0, count);
    memcpy(site_table + 2, records, (size_t)n * SITE_BYTES);
    w2c_bridgeSitesIn(b, site_table);
}

void w2c_g1ArmyList(const W2cBridge *b, uint8_t *list)
{
    for (int i = 0; i < 8; ++i) {
        const W2cSelectedArmy *a = b->world.tile_armies[i];
        unsigned at = a ? (unsigned)(a - b->armies) * W2C_BRIDGE_ARMY + 0x8880u : 0;
        w2c_bridgePut(list, 4u * (unsigned)i, (int16_t)at);
        w2c_bridgePut(list, 4u * (unsigned)i + 2, a ? (int16_t)0x1e1d : 0);
    }
}

void w2c_g1CarriedIn(W2cBridge *b, const uint8_t *count, const uint8_t *ids, const uint8_t *names)
{
    b->turn.economy.carried_count = w2c_bridgeWord(count, 0);
    for (unsigned i = 0; i < 30; ++i) b->turn.economy.carried[i] = w2c_bridgeWord(ids, 2 * i);
    memcpy(b->turn.economy.carried_names, names, sizeof b->turn.economy.carried_names);
}

void w2c_g1CarriedOut(const W2cBridge *b, uint8_t *count, uint8_t *ids, uint8_t *names)
{
    w2c_bridgePut(count, 0, b->turn.economy.carried_count);
    for (unsigned i = 0; i < 30; ++i) w2c_bridgePut(ids, 2 * i, b->turn.economy.carried[i]);
    memcpy(names, b->turn.economy.carried_names, sizeof b->turn.economy.carried_names);
}
