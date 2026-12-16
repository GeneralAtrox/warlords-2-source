#include "image_bridge.h"
#include <string.h>

static W2cComputer computer;
static W2cCombat combat;
static W2cNewWorld world_map;
static uint8_t city_table[2 + W2C_BRIDGE_CITY * W2C_GAME_CITIES];

W2cTurn *w2c_bridgeCombatTurn(W2cBridge *b, const uint8_t *unit_records)
{
    memset(&computer, 0, sizeof(computer));
    memset(&combat, 0, sizeof(combat));
    memset(&world_map, 0, sizeof(world_map));
    combat.cities = b->cities;
    computer.combat = &combat;
    computer.unit_records = unit_records;
    computer.city_defence = b->defence;
    b->turn.computer = &computer;
    b->turn.world_map = &world_map;
    return &b->turn;
}

void w2c_bridgeCombatCitiesIn(W2cBridge *b, const uint8_t *count_word, const uint8_t *records, int n)
{
    if (n > W2C_GAME_CITIES) n = W2C_GAME_CITIES;
    memset(city_table, 0, sizeof(city_table));
    memcpy(city_table + 2, records, (size_t)n * W2C_BRIDGE_CITY);
    w2c_bridgePut(city_table, 0, count_word ? w2c_bridgeWord(count_word, 0) : (int16_t)n);
    w2c_bridgeCitiesIn(b, city_table);
    memcpy(world_map.region, b->region, sizeof(world_map.region));
}

void w2c_bridgeCombatCitiesOut(W2cBridge *b, uint8_t *records, int n)
{
    if (n > W2C_GAME_CITIES) n = W2C_GAME_CITIES;
    memcpy(b->region, world_map.region, sizeof(b->region));
    w2c_bridgeCitiesOut(b, city_table);
    memcpy(records, city_table + 2, (size_t)n * W2C_BRIDGE_CITY);
}

W2cBridge *w2c_bridgeLootIn(W2cRandom *r, const uint8_t *side, const uint8_t *sides, const uint8_t *scores,
                     const uint8_t *units, const uint8_t *cities, int n, const uint8_t *links, const uint8_t *loot)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_bridgeCombatTurn(b, units);
    t->computer->random = r;
    w2c_bridgeCombatCitiesIn(b, NULL, cities, n);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeSidesIn(b, sides);
    w2c_bridgeWords8(t->diplomacy_score, scores);
    if (links) w2c_bridgeLinksIn(t->world_map, links, n);
    w2c_bridgeLootListIn(t, loot);
    return b;
}

void w2c_bridgeLootOut(W2cBridge *b, uint8_t *sides, uint8_t *scores, uint8_t *cities, int n, uint8_t *loot)
{
    W2cTurn *t = &b->turn;
    w2c_bridgeCombatCitiesOut(b, cities, n);
    w2c_bridgeSidesOut(b, sides);
    w2c_bridgePutWords8(scores, t->diplomacy_score);
    w2c_bridgeLootListOut(t, loot);
}

void w2c_bridgeLootListIn(W2cTurn *t, const uint8_t *list)
{
    W2cLoot *loot = &t->computer->combat->loot;
    for (int i = 0; i < 3; ++i) {
        loot->value[i] = w2c_bridgeWord(list, 2u * (unsigned)i);
        loot->unit[i] = w2c_bridgeWord(list, 12u + 2u * (unsigned)i);
    }
    loot->total = w2c_bridgeWord(list, 6);
    loot->first = w2c_bridgeWord(list, 8);
    loot->count = w2c_bridgeWord(list, 10);
}

void w2c_bridgeLootListOut(const W2cTurn *t, uint8_t *list)
{
    const W2cLoot *loot = &t->computer->combat->loot;
    for (int i = 0; i < 3; ++i) {
        w2c_bridgePut(list, 2u * (unsigned)i, loot->value[i]);
        w2c_bridgePut(list, 12u + 2u * (unsigned)i, loot->unit[i]);
    }
    w2c_bridgePut(list, 6, loot->total);
    w2c_bridgePut(list, 8, loot->first);
    w2c_bridgePut(list, 10, loot->count);
}

static void fighters_in(W2cFighter *f, int n, const uint8_t *r, unsigned flag, unsigned alive, unsigned type,
                        unsigned strength, unsigned pointers)
{
    for (int i = 0; i < n; ++i) {
        f[i].ship = (int8_t)r[flag + i];
        f[i].alive = (int8_t)r[alive + i];
        f[i].type = (int8_t)r[type + i];
        f[i].strength = (int8_t)r[strength + i];
        f[i].index = (int16_t)((uint16_t)(w2c_bridgeWord(r, pointers + 4u * (unsigned)i) - 0x8880) / W2C_BRIDGE_ARMY);
    }
}

void w2c_bridgeBattleIn(W2cBattle *battle, const uint8_t *r)
{
    memset(battle, 0, sizeof(*battle));
    battle->attacker_count = (int8_t)r[0xca];
    battle->defender_count = (int8_t)r[0xcb];
    fighters_in(battle->attackers, W2C_ATTACKERS, r, 0x2, 0x2a, 0x52, 0xa2, 0xcc);
    fighters_in(battle->defenders, W2C_DEFENDERS, r, 0xa, 0x32, 0x5a, 0xaa, 0xec);
}

void w2c_bridgeLossesIn(W2cTurn *t, const uint8_t *losses)
{
    w2c_bridgeWordsIn(&t->computer->combat->losses[0][0][0], losses, 8 * 8 * 5);
}

void w2c_bridgeLossesOut(const W2cTurn *t, uint8_t *losses)
{
    w2c_bridgeWordsOut(losses, &t->computer->combat->losses[0][0][0], 8 * 8 * 5);
}
