/* Comparison library only: see image_bridge_d.h. */
#include "image_bridge_d.h"
#include <string.h>
#include "image_bridge_g5.h"
#include "image_bridge_g4.h"

W2cTurn *w2c_dLootIn(W2cRandom *r, const uint8_t *side, const uint8_t *sides, const uint8_t *scores,
                     const uint8_t *units, const uint8_t *cities, int n, const uint8_t *links, const uint8_t *loot)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_g4Turn(b, units);
    t->computer->random = r;
    w2c_g4CitiesIn(b, NULL, cities, n);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeSidesIn(b, sides);
    w2c_bridgeWords8(t->diplomacy_score, scores);
    for (int i = 0; links && i < n; ++i)
        for (int j = 0; j < 6; ++j) {
            t->world_map->neighbour[i][j] = links[i * 6 + j];
            t->world_map->cost[i][j] = links[0x258 + i * 6 + j];
        }
    w2c_dLootListIn(t, loot);
    return t;
}

void w2c_dLootOut(W2cTurn *t, uint8_t *sides, uint8_t *scores, uint8_t *cities, int n, uint8_t *loot)
{
    W2cBridge *b = (W2cBridge *)(void *)t; /* the turn is the bridge's first member */
    w2c_g4CitiesOut(b, cities, n);
    w2c_bridgeSidesOut(b, sides);
    w2c_bridgePutWords8(scores, t->diplomacy_score);
    w2c_dLootListOut(t, loot);
}

void w2c_dMapIn(W2cTurn *t, const uint8_t *map)
{
    w2c_bridgeMapIn((W2cBridge *)(void *)t, map, 156);
}

void w2c_dMapOut(W2cTurn *t, uint8_t *map)
{
    w2c_g4TilesOut((W2cBridge *)(void *)t, map);
}

void w2c_dLootListIn(W2cTurn *t, const uint8_t *list)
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

void w2c_dLootListOut(const W2cTurn *t, uint8_t *list)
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

void w2c_dBattleIn(W2cBattle *battle, const uint8_t *r)
{
    memset(battle, 0, sizeof(*battle));
    battle->attacker_count = (int8_t)r[0xca];
    battle->defender_count = (int8_t)r[0xcb];
    fighters_in(battle->attackers, W2C_ATTACKERS, r, 0x2, 0x2a, 0x52, 0xa2, 0xcc);
    fighters_in(battle->defenders, W2C_DEFENDERS, r, 0xa, 0x32, 0x5a, 0xaa, 0xec);
}

void w2c_dLossesIn(W2cTurn *t, const uint8_t *losses)
{
    w2c_g5WordsIn(&t->computer->combat->losses[0][0][0], losses, 8 * 8 * 5);
}

void w2c_dLossesOut(const W2cTurn *t, uint8_t *losses)
{
    w2c_g5WordsOut(losses, &t->computer->combat->losses[0][0][0], 8 * 8 * 5);
}
