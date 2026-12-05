#include "pilot_aa4.h"

W2C_CALLEE_HOOK(int16_t, w2c_cityNeighboursBlocksaa4, (int16_t city, uint16_t match, uint8_t *list, uint8_t *distances))
W2C_CALLEE_HOOK(void, w2c_dropDeadHeroItemsBlocksaa4, (uint8_t *army, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_redrawArmyTileBlocksaa4, (int16_t x, int16_t y))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static int16_t absolute(int16_t value)
{
    return value < 0 ? (int16_t)(0u - (uint16_t)value) : value;
}

/* The class byte of the map cell at x, y (tiles, 0xe0 bytes per row) looked up in the class table. */
static uint8_t cellClass(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y)
{
    return classes[tiles[(uint16_t)(y * 0xe0 + x * 2)]];
}

/* 1.02 59bf:0a85 (FUN_59bf_0a85): the cheapest approach to a city. Starting at the city's square (cities
   record x +0, y +2), it steps along the direction words at ds:0x7d8 (stopping at -1, or when 1a8b:0b4d refuses
   a step) and takes the square whose cost (the absolute word of `weights`, 0x138 bytes per x and 2 per y) is
   below the best so far, which starts at 100, or 1000 when `longRange`. The square goes to outX and outY (-1
   when none); the cost is returned. */
int16_t w2c_cityApproachCostBlock(int16_t city, int16_t *outX, int16_t *outY, const uint8_t *weights,
                                  int16_t longRange, const uint8_t *cities, const uint8_t *directions)
{
    uint16_t record = (uint16_t)(2 + city * 0x41);
    W2cPoint pos = {(int16_t)word16(cities, record), (int16_t)word16(cities, (uint16_t)(record + 2))};
    int16_t cheapest = longRange ? 1000 : 100;

    *outY = -1;
    *outX = -1;
    for (uint16_t i = 0; (int16_t)word16(directions, (uint16_t)(i * 2)) != -1; ++i) {
        int16_t cost;
        if (!w2c_lordsCurmv0(&pos, (uint8_t)word16(directions, (uint16_t)(i * 2))))
            break;
        cost = absolute((int16_t)word16(weights, (uint16_t)(pos.x * 0x138 + pos.y * 2)));
        if (cost < cheapest) {
            *outX = pos.x;
            *outY = pos.y;
            cheapest = cost;
        }
    }
    return cheapest;
}

/* 1.02 5ca7:0a3d (ai_wanted_garrison): the garrison a city wants: 8 when a neighbouring city (5db9:0656, the
   shared AI data block's six neighbour numbers, run as the original) of terrain class 10 belongs to a side
   (not 15, not the current side 3c04:0x110) at war (diplomacy byte side * 8 + owner, low bits 2), else 4 for
   two or more such neighbours, 3 for one, 2 for none. `scratch` stands for the stack arrays the original gives
   the callee (list at +0, distances at +16); it ends zero. */
int16_t w2c_wantedGarrisonBlock(int16_t city, const uint8_t *side, const uint8_t *cities, const uint8_t *diplomacy,
                                const uint8_t *classes, const uint8_t *tiles, uint8_t *scratch)
{
    int16_t enemies = 0, war = 0, result = 2;
    uint8_t *list = scratch;

    W2C_CALL(w2c_cityNeighboursBlocksaa4)(city, 0, list, scratch + 16);
    for (int16_t i = 6; i-- > 0;) {
        uint16_t record, at;
        int16_t owner;
        if (list[i] == 0xff)
            continue;
        record = (uint16_t)(2 + list[i] * 0x41);
        if (cities[(uint16_t)(record + 0x15)] == 0xf)
            continue;
        owner = (int8_t)cities[(uint16_t)(record + 0x15)];
        if (owner == (int16_t)word16(side, 0))
            continue;
        if (cellClass(tiles, classes, (int16_t)word16(cities, record), (int16_t)word16(cities, (uint16_t)(record + 2)))
            != 10)
            continue;
        ++enemies;
        at = (uint16_t)((int16_t)word16(side, 0) * 8 + owner);
        if ((diplomacy[at] & 3) == 2)
            ++war;
    }
    for (int i = 0; i < 32; ++i)
        scratch[i] = 0;
    if (war)
        result = 8;
    else if (enemies > 1)
        result = 4;
    else if (enemies)
        result = 3;
    return result;
}

/* 1.02 5ca7:0b5c (FUN_5ca7_0b5c): orders the army indices `input` (count of them, -1 for none) into `sorted`
   for a city's garrison, and returns how many fit the front rank. `frontTable` (ds:0x824) gives the front
   size by count (8 from 13); a city in state 7 (ai +0x56 + city) with enough fliers (unit table ds:0x45c4,
   six bytes a type) or a plan against it (records of 0x5c bytes from ai +0x24c: counter +0, city +4, minimum
   speed +0x58, flags +0x5a) sets a minimum speed and an air-only flag. Each round picks the highest scored
   army (strength +8 plus a bonus for the first of each specialty not yet used, heroes first) that is fast
   enough (+6) and, when air-only, a flier or hero; unfit ones are taken only when no fit one remains. */
int16_t w2c_rankGarrisonBlock(int16_t city, int16_t count, int16_t *input, int16_t *sorted,
                              const uint8_t *frontTable, const uint8_t *ai, const uint8_t *units,
                              const uint8_t *armies)
{
    int16_t front = count < 13 ? (int8_t)frontTable[(uint16_t)count] : 8;
    int16_t placed = 0, minSpeed = 0, eligible = 0, airOnly = 0, used = 0, reserve;

    if (ai[(uint16_t)(0x56 + city)] == 7) {
        int16_t fliers = 0, heroes = 0;
        for (int16_t i = count; i-- > 0;) {
            const uint8_t *army;
            if (input[i] == -1)
                continue;
            army = armies + (uint16_t)(input[i] * 0x16);
            if (army[4] == 0x1c)
                ++heroes;
            else if (units[(uint16_t)((int8_t)army[4] * 6)] != 0 && ((int8_t)army[8] >= 4 || fliers == 0))
                ++fliers;
        }
        if (fliers && heroes)
            fliers += heroes;
        if ((fliers >= 4 && count <= 16) || (fliers >= 3 && count <= 8))
            airOnly = 1;
        for (int16_t plan = 4; plan-- > 0;) {
            const uint8_t *record = ai + (uint16_t)(plan * 0x5c);
            if (word16(record, 0x24c) == 0 || (int16_t)word16(record, 0x250) != city)
                continue;
            if (word16(record, 0x2a6) & 0x10)
                minSpeed = 12;
            else if (word16(record, 0x2a6) & 8)
                minSpeed = 16;
            else
                minSpeed = (int16_t)word16(record, 0x2a4);
            if (word16(record, 0x2a6) & 0x20)
                airOnly = 1;
        }
    }
    reserve = (int16_t)(3 - ai[(uint16_t)(0xba + city)] / 3);
    if (reserve > 0 && reserve < count && count - front < reserve)
        front = (int16_t)(count - reserve);
    for (;;) {
        int16_t bestFit = -1, scoreFit = -1, bestOther = -1, scoreOther = -1, pick;
        for (int16_t j = count; j-- > 0;) {
            const uint8_t *army, *unit;
            int16_t value, kind;
            if (input[j] == -1)
                continue;
            army = armies + (uint16_t)(input[j] * 0x16);
            unit = units + (uint16_t)((int8_t)army[4] * 6);
            value = (int8_t)army[8];
            if (placed >= front) {
                used = 0xfff;
            } else {
                kind = (int8_t)unit[5];
                if (!(used & 1) && army[4] == 0x1c)
                    value += 1000;
                else if ((int8_t)army[6] < minSpeed)
                    ;
                else if (!(used & 0x10) && unit[0] != 0)
                    value += 900;
                else if (airOnly)
                    ;
                else if (!(used & 2) && kind == 2)
                    value += 800;
                else if (!(used & 4) && kind == 3)
                    value += 700;
                else if (!(used & 0x80) && unit[4] != 0)
                    value += 600;
                else if (!(used & 8) && kind == 1)
                    value += 500;
                else if (!(used & 0x20) && unit[1] != 0)
                    value += 400;
                else if (!(used & 0x40) && unit[2] != 0)
                    value += 300;
            }
            if ((used & 1) && army[4] == 0x1c)
                value = 1;
            if ((used & 0x80) && unit[4] != 0)
                value = 2;
            if ((int8_t)army[6] < minSpeed || (airOnly && unit[0] == 0 && army[4] != 0x1c)) {
                if (value > scoreOther) {
                    scoreOther = value;
                    bestOther = j;
                }
            } else if (value > scoreFit) {
                scoreFit = value;
                bestFit = j;
            }
        }
        if (bestOther == -1 && bestFit == -1)
            break;
        pick = bestFit != -1 ? bestFit : bestOther;
        if (used != 0xfff) {
            const uint8_t *army = armies + (uint16_t)(input[pick] * 0x16);
            const uint8_t *unit = units + (uint16_t)((int8_t)army[4] * 6);
            if (army[4] == 0x1c) {
                used |= 1;
            } else {
                if ((int8_t)unit[5] == 2)
                    used |= 2;
                if ((int8_t)unit[5] == 3)
                    used |= 4;
                if (unit[0] != 0)
                    used |= 0x10;
                if (unit[4] != 0)
                    used |= 0x80;
                if ((int8_t)unit[5] == 1)
                    used |= 8;
                if (unit[1] != 0)
                    used |= 0x20;
                if (unit[2] != 0)
                    used |= 0x40;
            }
        }
        sorted[placed++] = input[pick];
        input[pick] = -1;
        if (bestFit != -1)
            ++eligible;
    }
    return front < eligible ? front : eligible;
}

/* 1.02 5ad0:0f3c (ai_choose_rescue_city): the city a stranded party of `partySize` should go to. The path
   buffer is locked (1555:1b0a) and released again (1555:1b2e). Cities run from the last down; a city counts
   when its square is terrain class 10, its AI flag byte (+0x11e + city) lacks bit 0, it is not the city at
   ai word +0x46 and it is neutral (15), ours or at war with us. Its cost is the approach cost (59bf:0a85);
   with no approach square the city is skipped. Ours add 10 (state 7 in ai +0x56 + city) or 30, plus 100 for a
   party of four or more; others need an attack estimate (623c:15c5, original) of at least 75. The lowest
   cost wins (below 1000, the first of equals since later ones must be lower); the city number or -1 returns. */
int16_t w2c_chooseRescueCityBlock(int16_t partySize, const uint8_t *pathReady, uint8_t **pathHandle,
                                  uint8_t **pathPointer, const uint8_t *cities, const uint8_t *side,
                                  const uint8_t *classes, const uint8_t *tiles, const uint8_t *diplomacy,
                                  const uint8_t *ai, const uint8_t *directions)
{
    int16_t best = -1, bestCost = 1000, big = partySize >= 4, outX, outY;
    uint16_t count = word16(cities, 0);
    const uint8_t *path;

    w2c_lockPathBuffer(pathReady, pathHandle, pathPointer);
    path = *pathPointer;
    while (count-- != 0) {
        uint16_t record = (uint16_t)(2 + count * 0x41);
        int16_t owner = (int8_t)cities[(uint16_t)(record + 0x15)], cost;
        int16_t x = (int16_t)word16(cities, record), y = (int16_t)word16(cities, (uint16_t)(record + 2));

        if (cellClass(tiles, classes, x, y) != 10 || (ai[(uint16_t)(0x11e + count)] & 1) != 0 ||
            word16(ai, 0x46) == count)
            continue;
        if (cities[(uint16_t)(record + 0x15)] != 0xf && owner != (int16_t)word16(side, 0) &&
            (diplomacy[(uint16_t)((int16_t)word16(side, 0) * 8 + owner)] & 3) != 2)
            continue;
        cost = w2c_cityApproachCostBlock((int16_t)count, &outX, &outY, path, 0, cities, directions);
        if (outX == -1)
            continue;
        if (owner == (int16_t)word16(side, 0)) {
            cost = (int16_t)(cost + (ai[(uint16_t)(0x56 + count)] == 7 ? 10 : 30));
            if (big)
                cost = (int16_t)(cost + 100);
        } else if (W2C_CALL(w2c_estimateCityAttackBlocks)(x, y) < 0x4b) {
            continue;
        }
        if (cost < bestCost) {
            best = (int16_t)count;
            bestCost = cost;
        }
    }
    w2c_unlockMapWorkspace();
    return best;
}

/* 1.02 5ca7:015e (remove_unit): removes army `index` of the 22-byte records: a hero (type 0x1c) first drops
   its items at its square (67cc:16cd, original), then the record is released (1b62:03be); with `redraw` the
   map around the old square is refreshed (5ca7:10a1, original). */
void w2c_disbandComputerArmyBlock(int16_t index, int16_t redraw, uint8_t *armies)
{
    uint8_t *army = armies + (uint16_t)(index * 0x16);
    int16_t x = (int16_t)word16(army, 0), y = (int16_t)word16(army, 2);

    if (army[4] == 0x1c)
        W2C_CALL(w2c_dropDeadHeroItemsBlocksaa4)(army, x, y);
    w2c_releaseArmyBlock(army);
    if (redraw)
        W2C_CALL(w2c_redrawArmyTileBlocksaa4)(x, y);
}

/* 1.02 5ca7:01f1 (ai_phase_clean_city): checks the garrison (5ca7:023f, original) of each city, last first,
   that belongs to the current side (low byte of 3c04:0x110) and whose AI flag byte (+0x11e + city) lacks bit 2. */
void w2c_reviewGarrisonsBlock(const uint8_t *side, const uint8_t *cities, const uint8_t *ai)
{
    uint16_t city = word16(cities, 0);

    while (city-- != 0) {
        if (cities[(uint16_t)(2 + city * 0x41 + 0x15)] != side[0])
            continue;
        if (ai[(uint16_t)(0x11e + city)] & 4)
            continue;
        W2C_CALL(w2c_positionCityGarrisonBlocks)((int16_t)city, 0);
    }
}
