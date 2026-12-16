#include "pilot_ab4.h"

#include <string.h>
#include "image_bridge.h"
#include "pilot_n.h"
#include "recruitment.h"
#include "turn.h"

static const int8_t noStrength[9 * 29] = {0};
static W2cRandom *sideRandom;

/* The live recruiting rolls, as the original does them: the original dice (W2C_ROLL) for 1d3-2. */
static int16_t sideService(W2cTurn *turn, W2cTurnEvent event, int16_t arg)
{
    (void)turn;
    return event == W2C_ROLL_RECRUIT_OFFSET ? W2C_ROLL(sideRandom, 1, arg, -2) : 0;
}

/* 6f8c:0000 (the side's production step): the live w2c_doSideProduction on the side's armies (2e1d:0x8880, count
   3c04:0x181), cities (3c04:0x157b), map tiles (2e1d:0), golds (0x185), the standard items (0xce0) and their flags
   (29d9:0), the unit traits (ds:0x45c4), terrain classes (0x710) and class costs (ds:0x1274). The events go to the
   record buffer (handle ds:0xe4c, far pointer ds:0x4464, count byte +0x320): kinds at +0, army far pointers at
   +0x190, types at +0x64, source cities at +0xc8 and targets at +0x12c. Returns the event count. */
int16_t w2c_doSideProductionBlock(W2cRandom *r, uint8_t **recHandle, uint8_t **recPointer, const uint8_t *side,
                                  uint8_t *armyCount, uint8_t *armies, uint8_t *cities, const uint8_t *sides,
                                  const uint8_t *deltas, uint8_t *terrain, const uint8_t *enhanced,
                                  const uint8_t *items, const uint8_t *flags, const uint8_t *traits,
                                  const uint8_t *classes, const uint8_t *classOk, uint8_t *list)
{
    static int16_t costs[12];
    static W2cRecruit recruits[100];
    static W2cSelectedArmy untouched;
    W2cBridge *b = w2c_bridgeReset();
    uint8_t *rec;
    int16_t n;
    (void)deltas;
    w2c_openRecordBuffer(recHandle, recPointer);
    w2c_bridgeCitiesRawIn(b, W2C_GAME_CITIES, cities + 2); /* a transfer may name a city past the count */
    b->rules.city_count = w2c_bridgeWord(cities, 0);
    w2c_bridgeTilesIn(b, terrain, W2C_GAME_CELLS);
    w2c_bridgeArmiesIn(b, 1000, armies);
    b->world.army_count = w2c_bridgeWord(armyCount, 0);
    b->world.tile_armies[0] = &untouched; /* stays so when no armies_at_tile call is made */
    b->world.strength = noStrength; /* only picks the best army of a tile, which these twins do not return */
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeSidesIn(b, sides);
    w2c_bridgeWords8(b->turn.enhanced, enhanced);
    w2c_bridgeItemsIn(b, items + 9);
    b->rules.visibility = flags;
    b->turn.unit_traits = traits;
    w2c_bridgeClassesIn(b, classes);
    for (int i = 0; i < 12; ++i) costs[i] = w2c_bridgeWord(classOk, 2u * (unsigned)i);
    b->movement.map.move_cost = costs;
    memset(recruits, 0, sizeof recruits);
    b->turn.recruits = recruits;
    b->turn.recruit_capacity = 100;
    b->turn.recruit_count = 7; /* a previous turn's count: the live step starts its own at 0 */
    sideRandom = r;
    b->turn.service = sideService;
    n = w2c_doSideProduction(&b->turn);
    b->rules.city_count = W2C_GAME_CITIES;
    w2c_bridgeCitiesRawOut(b, b->rules.city_count, cities + 2);
    w2c_bridgeTilesOut(b, terrain, W2C_GAME_CELLS);
    w2c_bridgeArmiesOut(b, 1000, armies);
    w2c_bridgePut(armyCount, 0, b->world.army_count);
    if (b->world.tile_armies[0] != &untouched)
        w2c_bridgeArmyListOut(b, list);
    rec = *recPointer;
    for (int16_t k = 0; k < n && k < 100; ++k) {
        unsigned at = recruits[k].army ? (unsigned)(recruits[k].army - b->armies) * W2C_BRIDGE_ARMY + 0x8880u : 0;
        rec[k] = recruits[k].kind;
        w2c_bridgePut(rec, 0x190u + 4u * (unsigned)k, (int16_t)at);
        w2c_bridgePut(rec, 0x192u + 4u * (unsigned)k, recruits[k].army ? (int16_t)0x1e1d : 0);
        rec[0x64 + k] = recruits[k].army ? recruits[k].unit : 0;
        rec[0xc8 + k] = recruits[k].source;
        rec[0x12c + k] = recruits[k].destination;
    }
    rec[0x320] = (uint8_t)n;
    w2c_releaseRecordBuffer();
    return n;
}
