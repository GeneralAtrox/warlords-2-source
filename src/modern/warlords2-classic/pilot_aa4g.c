#include "pilot_aa4.h"

W2C_CALLEE_HOOK(void, w2c_assignPlansAtTileBlocksaa4, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_redistributeItemsBlocksaa4, (int16_t *heroes))
W2C_CALLEE_HOOK(int16_t, w2c_nearestArmyDistanceBlocksaa4, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_scoutFromCityBlocksaa4, (int16_t index, int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_wantedGarrisonBlocksaa4, (int16_t city))
W2C_CALLEE_HOOK(int16_t, w2c_rankGarrisonBlocksaa4, (int16_t city, int16_t count, int16_t *input, int16_t *sorted))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Tile cell (x, y) odd byte (owner and flag bits), 0xe0 bytes a row. */
static uint8_t *flagByte(uint8_t *tiles, int16_t x, int16_t y)
{
    return tiles + (uint16_t)(y * 0xe0 + x * 2 + 1);
}

/* Disbands the sorted entries from `from` up to `count`, leaving -1 behind. */
static void disbandSurplus(int16_t *sorted, int16_t from, int16_t count)
{
    for (int16_t i = from; i < count; ++i) {
        int16_t army = sorted[i];
        if (army != -1) {
            sorted[i] = -1;
            W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(army, 0);
        }
    }
}

static int16_t position(W2cRandom *r, int16_t city, int16_t force, uint8_t *ai, uint8_t *armies, uint8_t *tiles,
                        const uint8_t *cities, const uint8_t *armyCount, const uint8_t *side, const uint8_t *units,
                        const uint8_t *gold, const uint8_t *economy, const uint8_t *hidden,
                        const uint8_t *distribute, const uint8_t *offsets, uint8_t **selected, int16_t *heroes,
                        int16_t *input, int16_t *sorted)
{
    (void)r;
    int16_t x = (int16_t)word16(cities, (uint16_t)(2 + city * 0x41)), y = (int16_t)word16(cities, (uint16_t)(4 + city * 0x41));
    int16_t hero = -1, orders = 0, heroCount = 0, specials = 0, fliers = 0, count = 0, front, old = ai[0x182 + city];
    uint16_t sideWord = word16(side, 0);

    ai[0x182 + city] = 0;
    for (int16_t k = (int16_t)word16(armyCount, 0); k-- > 0;) {
        uint8_t *a = armies + (uint16_t)(k * 0x16);
        int16_t ax = (int16_t)word16(a, 0), ay = (int16_t)word16(a, 2);
        if (ax < x || ax > x + 1 || ay < y || ay > y + 1)
            continue;
        if (a[5] != (uint8_t)sideWord)
            W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(k, 1);
        ++ai[0x182 + city];
        if ((a[0xe] & 15) == 1 && ((a[0xf] >> 1) & 0x7f) == city) {
            a[0xe] &= 0xf0;
            a[0xf] &= 1;
        }
        if (a[0xe] & 15)
            ++orders;
        if (a[4] == 0x1c && heroCount < 8) {
            heroes[heroCount++] = k;
            hero = k;
        }
        if (units[a[4] * 6])
            ++fliers;
        if (units[a[4] * 6 + 4])
            ++specials;
        if (count >= 0x20) {
            W2C_CALL(w2c_disbandComputerArmyBlocksaa4)(k, 0);
            continue;
        }
        input[count++] = k;
    }
    if (hero != -1) {
        uint8_t *a = armies + (uint16_t)(hero * 0x16);
        *selected = a;
        W2C_CALL(w2c_assignPlansAtTileBlocksaa4)((int16_t)word16(a, 0), (int16_t)word16(a, 2));
    }
    if (heroCount > 1)
        W2C_CALL(w2c_redistributeItemsBlocksaa4)(heroes);
    ai[0x11e + city] &= 0xcf;
    if (heroCount != 0)
        ai[0x11e + city] |= 0x20;
    if (specials != 0)
        ai[0x11e + city] |= 0x10;
    if (count > 0x10)
        old = orders = 0;
    if (orders > 2 && ai[0x56 + city] != 7)
        return 1;
    if (force == 0 && heroCount == 0 && ai[0x182 + city] == old && W2C_ROLL(r, 1, 6, -1) != 0 &&
        !((*flagByte(tiles, (int16_t)(x + 1), (int16_t)(y + 1)) >> 4) & 1))
        return 1;
    ai[0x1e6 + city] = 0;
    if (ai[0x56 + city] == 4 || ai[0x56 + city] == 5 || ai[0x56 + city] == 8) {
        int16_t want = W2C_CALL(w2c_wantedGarrisonBlocksaa4)(city);
        ai[0x56 + city] = count < 2 ? 4 : count < want ? 5 : 8;
    }
    front = W2C_CALL(w2c_rankGarrisonBlocksaa4)(city, count, input, sorted);
    if (force == 0 && (int16_t)word16(gold, (uint16_t)(sideWord * 0x14)) < 0x12c &&
        (int16_t)word16(economy, (uint16_t)(sideWord * 2)) < (int16_t)(2 * word16(economy, (uint16_t)(0x10 + sideWord * 2))) &&
        ai[0x56 + city] != 7 && ai[0xba + city] > 10 && (int16_t)(heroCount + specials + 4) < count &&
        W2C_CALL(w2c_nearestArmyDistanceBlocksaa4)(x, y, -1) > 10)
        disbandSurplus(sorted, (int16_t)(heroCount + specials + 4), count);
    if (count > 0x18)
        disbandSurplus(sorted, 0x18, count);
    if ((word16(distribute, 0) == 0 || W2C_CALL(w2c_gameTurnNumberBlocks)() >= 3) && count < 2)
        ai[0x56 + city] = 4;
    for (int16_t k = 3; k >= 0; --k)
        *flagByte(tiles, (int16_t)(x + (int16_t)word16(offsets, (uint16_t)(k * 2))),
                  (int16_t)(y + (int16_t)word16(offsets, (uint16_t)(8 + k * 2)))) &= 0xef;
    if (word16(hidden, 0) != 0 && ai[0x56 + city] == 0xb && (int16_t)word16(ai, 0x24) < 5) {
        int16_t scouts = fliers, need = (int16_t)(2 - (count - fliers));
        if (need > 0)
            scouts = (int16_t)(scouts - need);
        if (word16(distribute, 0) != 0 && W2C_CALL(w2c_gameTurnNumberBlocks)() < 3)
            scouts = 1;
        for (int16_t i = 0; i < count; ++i) {
            int16_t army = sorted[i];
            if (scouts <= 0 || army == -1 || !units[armies[(uint16_t)(army * 0x16 + 4)] * 6])
                continue;
            put16(ai, 0x24, (uint16_t)(word16(ai, 0x24) + 1));
            put16(armies, (uint16_t)(army * 0x16 + 0xc), (uint16_t)(word16(armies, (uint16_t)(army * 0x16 + 0xc)) | 0x20));
            W2C_CALL(w2c_scoutFromCityBlocksaa4)(army, -1);
            sorted[i] = -1;
            --scouts;
        }
    }
    int16_t corner, capacity;
    if (ai[0x56 + city] == 3 || ai[0x56 + city] == 2) {
        corner = 1;
        capacity = 8;
    } else {
        corner = front == 0;
        capacity = front != 0 ? front : 8;
    }
    for (int16_t i = 0; i < count; ++i) {
        int16_t army = sorted[i], nx, ny;
        uint8_t *a;
        if (army == -1)
            continue;
        a = armies + (uint16_t)(army * 0x16);
        if (corner == 0)
            ++ai[0x1e6 + city];
        sorted[i] = -1;
        nx = (int16_t)(x + (int16_t)word16(offsets, (uint16_t)(corner * 2)));
        ny = (int16_t)(y + (int16_t)word16(offsets, (uint16_t)(8 + corner * 2)));
        put16(a, 0, (uint16_t)nx);
        put16(a, 2, (uint16_t)ny);
        put16(a, 0x14, 0xffff);
        put16(a, 0x12, 0xffff);
        a[0x11] = 0;
        a[0xe] &= 0x8f;
        a[0x10] = (uint8_t)city;
        put16(a, 0xc, (uint16_t)(word16(a, 0xc) & 0xffbf));
        *flagByte(tiles, nx, ny) |= 0x10;
        if (--capacity == 0) {
            ++corner;
            capacity = 8;
        }
    }
    W2C_CALL(w2c_redrawArmyTileBlocksaa4)(x, y);
    return 1;
}

/* 1.02 5ca7:023f (the city garrison placement): collects the armies standing on the city's 2x2 squares
   (`cities` records 0x41 bytes with x at +2, y at +4 after the count word; `armies` 22-byte records; the order, tile
   and flag offsets follow the 1.02 code). Armies of another side are disbanded; hero and flier/special counts
   feed the city flag bits at ai+0x11e; with no change since last turn the placement is skipped. Otherwise
   the garrison is ranked (original), surplus above 24 (or above heroes+specials+4 when poor) is disbanded, and
   the rest is put on the city's corner squares, each corner taking `front` then 8 armies. `scratch` stands for the
   original's stack arrays (heroes 8 words, input and sorted 32 words each) and is zeroed on exit. */
int16_t w2c_positionCityGarrisonBlock(W2cRandom *r, int16_t city, int16_t force, uint8_t **ai, uint8_t *armies,
                                      uint8_t *tiles, const uint8_t *cities, const uint8_t *armyCount,
                                      const uint8_t *side, const uint8_t *units, const uint8_t *gold,
                                      const uint8_t *economy, const uint8_t *hidden, const uint8_t *distribute,
                                      const uint8_t *offsets, uint8_t **selected, uint8_t *scratch)
{
    int16_t *heroes = (int16_t *)scratch, *input = heroes + 8, *sorted = input + 32, result;

    if (city < 0 || (int16_t)word16(cities, 0) <= city)
        return 0;
    for (int16_t i = 0; i < 32; ++i)
        input[i] = sorted[i] = -1;
    for (int16_t i = 0; i < 8; ++i)
        heroes[i] = -1;
    (*ai)[0x11e + city] |= 4;
    result = position(r, city, force, *ai, armies, tiles, cities, armyCount, side, units, gold, economy, hidden,
                      distribute, offsets, selected, heroes, input, sorted);
    for (int16_t i = 0; i < 0x90; ++i)
        scratch[i] = 0;
    return result;
}
