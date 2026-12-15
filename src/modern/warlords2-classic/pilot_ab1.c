#include "pilot_ab1.h"

#include "pilot_i.h"
#include "pilot_n.h"
#include "pilot_p.h"
#include "pilot_r.h"
#include "image_bridge_g3.h"
#include <string.h>

W2C_CALLEE_HOOK(int16_t, w2c_cityApproachCostBlocksAb1, (int16_t city, int16_t *outX, int16_t *outY, uint8_t *path,
                                                         int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_estimateCityAttackBlocksAb1, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_setTerrainBlocksAb1, (int16_t side, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_progressBarBlocksAb1, (int16_t percent))
W2C_CALLEE_HOOK(int16_t, w2c_armytypeStatsPriceBlocksAb1,
                (int16_t type, int16_t *a, int16_t *b, int16_t *c, int16_t *d, int16_t *e))
W2C_CALLEE_HOOK(void, w2c_buyProductionTypeBlocksAb1, (int16_t city, int16_t slot, int16_t row))
W2C_CALLEE_HOOK(void, w2c_frontEndStepBlocksAb1, (void))
W2C_CALLEE_HOOK(void, w2c_frontEndShowBlocksAb1, (void))
W2C_CALLEE_HOOK(void, w2c_frontEndSettingUpBlocksAb1, (void))
W2C_CALLEE_HOOK(void, w2c_frontEndDoneBlocksAb1, (void))
W2C_CALLEE_HOOK(void, w2c_lockSharedAiBlocksAb1, (void))
W2C_CALLEE_HOOK(uint32_t, w2c_lockSideAiFarAb1, (int16_t side))
W2C_CALLEE_HOOK(int16_t, w2c_readFileFarAb1, (int16_t fd, uint32_t buffer, uint16_t count))
W2C_CALLEE_HOOK(void, w2c_clearStorePathsBlocksAb1, (void))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* City record `city` in the city block at ds-segment 0x168:0x157b: a count word, then 0x41-byte records. These give
   the block offsets of a record's fields (x +0x02, y +0x04 on the first record, owner +0x17, production types
   +0x18..+0x1b, their strengths +0x20..+0x23, region +0x31). */
static uint16_t cityAt(int16_t city, uint16_t field)
{
    return (uint16_t)((uint16_t)(city * 0x41) + field);
}

/* Offset of the terrain word of map cell (x, y) in the terrain block (segment 0x160, 0xe0 bytes a row). */
static uint16_t terrainAt(int16_t x, int16_t y)
{
    return (uint16_t)((uint16_t)(y * 0xe0) + (uint16_t)(x * 2));
}

/* 1.02 623c:1ae9 (choose_city_production_slot): the first empty production slot (type byte 0xff) of the city, else
   the slot whose strength byte (+0x1e, signed), less than 2 more for a type whose table byte +5 (ds:0x45c9) is 1, is
   lowest and below 10; -1 when none qualifies. The unit table is the 6-byte rows at ds:0x45c4. */
int16_t w2c_replacementProductionSlotBlock(int16_t city, const uint8_t *cities, const uint8_t *unitTable)
{
    int16_t first = -1, best = -1, lowest = 10;
    for (int16_t slot = 0; slot < 4; slot++) {
        uint8_t type = cities[cityAt(city, (uint16_t)(0x18 + slot))];
        if (type == 0xff) {
            first = slot;
            break;
        }
        int16_t strength = (int8_t)cities[cityAt(city, (uint16_t)(0x20 + slot))];
        if (unitTable[(uint16_t)((int16_t)(int8_t)type * 6 + 5)] == 1)
            strength = (int16_t)(strength + 2);
        if (strength < lowest) {
            lowest = strength;
            best = slot;
        }
    }
    return first == -1 ? best : first;
}

/* 1.02 623c:16ae (has_nearby_tile_with_flag_0x20): 1 when a map cell in the 3x3 area around (x, y) that lies on the
   112x156 map has bit 5 set in the flag map (segment 0x158, 0x70 bytes a row), else 0. */
int16_t w2c_visibleNearArmyBlock(int16_t x, int16_t y, const uint8_t *flags)
{
    for (int16_t cx = (int16_t)(x - 1); cx <= x + 1; cx++)
        for (int16_t cy = (int16_t)(y - 1); cy <= y + 1; cy++)
            if (cx >= 0 && cy >= 0 && cx < 0x70 && cy < 0x9c &&
                ((flags[(uint16_t)((uint16_t)(cy * 0x70) + (uint16_t)cx)] >> 5) & 1))
                return 1;
    return 0;
}

/* 1.02 623c:0a27 (find_nearest_city_by_assignment): the city nearest to (x, y) whose map class (terrain byte of its
   cell through the class table at 0x168:0x710) is 10 and whose region byte (+0x2f) equals `region`; -1 when none.
   Distance is mapDistance (1a8b:0acc), the earlier of equal ones is kept, the cities run from the last down. */
int16_t w2c_nearestRegionCityBlock(int16_t x, int16_t y, int16_t region, const uint8_t *cities,
                                   const uint8_t *terrain, const uint8_t *classes)
{
    static uint8_t rows[2 * W2C_MAP_WIDTH * 9]; /* the block holds the top rows only; the cities lie within them */
    static W2cStartup start;
    static W2cNewWorld world;
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint point;
    point.x = x;
    point.y = y;
    memset(rows, 0, sizeof(rows));
    memcpy(rows, terrain, 1900);
    w2c_bridgeCitiesIn(b, cities);
    w2c_bridgeMapIn(b, rows, 9);
    w2c_bridgeClassesIn(b, classes);
    start.turn = &b->turn;
    start.cities = b->cities;
    memcpy(world.region, b->region, sizeof(world.region));
    return w2c_nearestRegionCity(&start, &world, point, region);
}

/* 1.02 623c:0749 (select_reachable_city_neighbors): for city `city` collects up to 50 candidate cities (the other
   cities whose approach cost, cityApproachCost 59bf:0a85 over the path buffer, finds a cell; the cheapest 50 kept)
   and counts the reachable ones. It then picks up to six, cheapest first (+50 for a city lying on a side already
   holding three), into `neighbours` and `costs`, and returns the count of reachable cities. */
int16_t w2c_selectCityNeighboursBlock(int16_t city, uint8_t *neighbours, uint8_t *costs, const uint8_t *pathReady,
                                      uint8_t **pathHandle, uint8_t **pathPointer, const uint8_t *cities)
{
    uint8_t candidate[50], distance[50];
    int16_t reachable = 0, outX = 0, outY = 0, west = 0, east = 0, north = 0, south = 0, k = 0;
    uint8_t *path;
    uint16_t i;

    w2c_lockPathBuffer(pathReady, pathHandle, pathPointer);
    path = *pathPointer;
    for (int16_t j = 0; j < 50; j++) {
        candidate[j] = 0xff;
        distance[j] = 0;
    }
    i = word16(cities, 0);
    while (i-- != 0) {
        if ((int16_t)i == city)
            continue;
        int16_t cost = W2C_CALL(w2c_cityApproachCostBlocksAb1)((int16_t)i, &outX, &outY, path, 0);
        if (outX == -1)
            continue;
        reachable++;
        int16_t slot = -1, worst = cost;
        for (int16_t j = 0; j < 50; j++) {
            if (candidate[j] == 0xff) {
                slot = j;
                break;
            }
            if ((int16_t)distance[j] > worst) {
                slot = j;
                worst = distance[j];
            }
        }
        if (slot == -1)
            continue;
        if (candidate[slot] == 0xff || (int16_t)distance[slot] > cost) {
            candidate[slot] = (uint8_t)i;
            distance[slot] = (uint8_t)cost;
        }
    }
    int16_t ox = (int16_t)word16(cities, cityAt(city, 2)), oy = (int16_t)word16(cities, cityAt(city, 4));
    for (;;) {
        int16_t best = 10000, pick = -1;
        for (int16_t j = 50; j-- > 0;) {
            if (candidate[j] == 0xff)
                continue;
            int16_t px = (int16_t)word16(cities, cityAt(candidate[j], 2));
            int16_t py = (int16_t)word16(cities, cityAt(candidate[j], 4));
            int16_t cost = distance[j];
            if ((px < ox && west > 2) || (px > ox && east > 2) || (py < oy && north > 2) || (py > oy && south > 2))
                cost = (int16_t)(cost + 0x32);
            if (cost < best) {
                best = cost;
                pick = j;
            }
        }
        if (pick == -1)
            break;
        neighbours[k] = candidate[pick];
        int16_t nx = (int16_t)word16(cities, cityAt(neighbours[k], 2));
        int16_t ny = (int16_t)word16(cities, cityAt(neighbours[k], 4));
        if (nx < ox)
            west++;
        if (nx > ox)
            east++;
        if (ny < oy)
            north++;
        if (ny > oy)
            south++;
        costs[k] = distance[pick];
        k++;
        candidate[pick] = 0xff;
        if (k == 6)
            break;
    }
    w2c_unlockMapWorkspace();
    return reachable;
}

/* 1.02 623c:1885 (find_best_alternate_city): the city worth attacking or moving to instead, or -1. The arguments x
   and y are only room for cityApproachCost's two outputs. Skipped: own cities when `war`, cities whose terrain class
   is not 10, the preferred city (word +0x46 of the AI block at ds:0x40ee), cities flagged (+0x11e + city bit 0),
   and cities of a side not at war with the current side (neutral 15 and the current side pass). A reachable city
   scores 400 + 10 * chance - cost when its chance is above 50 and the cost below ds:0x5e00, else 100 + 5 * chance -
   cost above 10, else -2; own cities cost 20 more and have chance 15, others ask estimateCityAttack (623c:15c5). */
int16_t w2c_chooseAlternateCityBlock(int16_t x, int16_t y, int16_t war, const uint8_t *pathReady,
                                     uint8_t **pathHandle, uint8_t **pathPointer, const uint8_t *side,
                                     const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                                     const uint8_t *diplomacy, const uint8_t *ai, const uint8_t *scan)
{
    int16_t best = -1, found = -1;
    uint16_t city;
    uint8_t *path;

    w2c_lockPathBuffer(pathReady, pathHandle, pathPointer);
    path = *pathPointer;
    city = word16(cities, 0);
    while (city-- != 0) {
        int16_t owner = (int8_t)cities[cityAt((int16_t)city, 0x17)];
        int16_t cx = (int16_t)word16(cities, cityAt((int16_t)city, 2));
        int16_t cy = (int16_t)word16(cities, cityAt((int16_t)city, 4));
        if (war != 0 && owner == (int16_t)word16(side, 0))
            continue;
        if (classes[terrain[terrainAt(cx, cy)]] != 10)
            continue;
        if (word16(ai, 0x46) == city)
            continue;
        if (ai[(uint16_t)(0x11e + city)] & 1)
            continue;
        if (cities[cityAt((int16_t)city, 0x17)] != 0xf && owner != (int16_t)word16(side, 0) &&
            (diplomacy[(uint16_t)(owner * 8 + (int16_t)word16(side, 0))] & 3) != 2)
            continue;
        int16_t cost = W2C_CALL(w2c_cityApproachCostBlocksAb1)((int16_t)city, &x, &y, path, 0);
        if (x == -1)
            continue;
        int16_t chance;
        if (owner == (int16_t)word16(side, 0)) {
            chance = 0xf;
            cost = (int16_t)(cost + 0x14);
        } else {
            chance = W2C_CALL(w2c_estimateCityAttackBlocksAb1)(cx, cy);
        }
        int16_t score;
        if (chance > 0x32 && cost < (int16_t)word16(scan, 6))
            score = (int16_t)(0x190 + chance * 10 - cost);
        else if (chance > 10)
            score = (int16_t)(0x64 + chance * 5 - cost);
        else
            score = -2;
        if (score > best) {
            best = score;
            found = (int16_t)city;
        }
    }
    w2c_unlockMapWorkspace();
    return found;
}

/* 1.02 623c:1771 (choose_city_target): the city to attack in place of `city` (target square x, y). It asks
   estimateCityAttack (623c:15c5) for the square; a city of side 15 counts as war, any other as war when its side's
   word at ds:0x153b + 8 * side + current side has low bits 2, and a side of level 0 turns war on when a roll of
   1d4 - 1 is 0. With war and an estimate above 50 the city stays; else the leader's square (far pointer ds:0x5e62)
   is scanned to distance 15 (scanThisArmyLoc 1555:1ab9, status ds:0x5dfc, bonus ds:0x5dfa) and chooseAlternateCity
   decides: the city stays when it finds none. */
int16_t w2c_rerouteCityAssaultBlock(W2cRandom *r, int16_t city, int16_t x, int16_t y, const uint8_t *leader,
                                    const uint8_t *scan, const uint8_t *levels, const uint8_t *pathReady,
                                    uint8_t **pathHandle, uint8_t **pathPointer, const uint8_t *side,
                                    const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                                    const uint8_t *diplomacy, const uint8_t *ai)
{
    int16_t estimate = W2C_CALL(w2c_estimateCityAttackBlocksAb1)(x, y);
    int16_t leaderX = (int16_t)word16(leader, 0), leaderY = (int16_t)word16(leader, 2);
    int16_t defender = (int8_t)cities[cityAt(city, 0x17)];
    int16_t war = defender == 0xf ? 1 : (diplomacy[(uint16_t)(defender * 8 + (int16_t)word16(side, 0))] & 3) == 2;
    int16_t alternate;
    (void)r;
    if (defender != 0xf && word16(levels, (uint16_t)(defender * 2)) == 0 && W2C_ROLL(r, 1, 4, -1) == 0)
        war = 1;
    if (war != 0 && estimate > 0x32)
        return city;
    W2C_CALL(w2c_scanThisArmyLocBlocks)(0xf, leaderX, leaderY, (int16_t)word16(scan, 2), (int16_t)word16(scan, 0));
    alternate = w2c_chooseAlternateCityBlock(x, y, war, pathReady, pathHandle, pathPointer, side, cities, terrain,
                                             classes, diplomacy, ai, scan);
    return alternate == -1 ? city : alternate;
}

/* 1.02 623c:11d5 (ai_buy_city_production_type): buys the first affordable flying-eligible army type (unit table
   byte 0 nonzero, byte +4 zero, ds:0x45c4 rows of 6) into the production slot chosen by replacementProductionSlot.
   The type's price is the word +0x1e of its record (armytype_get_stats_price 7087:138f, which also returns its
   record row) plus 30, and the current side's gold word (0x185 + 0x14 * side) must cover it. buy_production_type
   (7087:1299) fills the slot; then bit 1 of byte +0x11e + city of the AI block is set and the city's byte +0x2d and
   word +0x31 (production time and vector flag) are cleared. The original does not check the slot for -1. */
void w2c_buyFlyingProductionBlock(int16_t city, const uint8_t *side, uint8_t *sides, uint8_t *cities,
                                  const uint8_t *unitTable, uint8_t *ai)
{
    int16_t slot = w2c_replacementProductionSlotBlock(city, cities, unitTable);
    for (int16_t type = 0; type < 0x1d; type++) {
        int16_t a = 0, b = 0, c = 0, d = 0, e = 0;
        if (unitTable[(uint16_t)(type * 6)] == 0 || unitTable[(uint16_t)(type * 6 + 4)] != 0)
            continue;
        int16_t row = W2C_CALL(w2c_armytypeStatsPriceBlocksAb1)(type, &a, &b, &c, &d, &e);
        d = (int16_t)(d + 0x1e);
        if ((int16_t)word16(sides, (uint16_t)((int16_t)word16(side, 0) * 0x14)) < d)
            continue;
        W2C_CALL(w2c_buyProductionTypeBlocksAb1)(city, slot, row);
        ai[(uint16_t)(0x11e + city)] |= 2;
        cities[cityAt(city, 0x2f)] = 0;
        put16(cities, cityAt(city, 0x33), 0);
        break;
    }
    w2c_armytypeUnlock();
}
