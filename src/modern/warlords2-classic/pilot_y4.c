#include "pilot_y.h"

#define CITY 0x41u /* city record size; fields are offsets from the cities block (3c04:0x157d) */

W2C_CALLEE(int16_t, w2c_gameTurnNumberBlocks, (void));

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }
static uint8_t *city(uint8_t *cities, int16_t i) { return cities + (uint16_t)(i * CITY); }

/* 1.02 623c:0e5a (set_city_production): makes city `index` build `type`: the type goes to byte +0x2c, the build
   time of the type's slot (byte +0x1a + slot) to byte +0x2d, and the vector is set towards `target`
   (vectorFlag nonzero) or its flag word +0x31 cleared. Fails (0) when the slot's cost (signed byte +0x26 + slot, plus
   30) is above the side's gold (word +0 of the side's 0x14-byte record at 3c04:0x185) after turn 5. */
int16_t w2c_setCityProductionBlock(int16_t index, int16_t type, int16_t vectorFlag, int16_t target,
                                   uint8_t *cities, const uint8_t *side, const uint8_t *sides)
{
    int16_t slot = w2c_citySlotOfTypeBlock(index, type, cities);
    uint8_t *c = city(cities, index);
    int16_t cost = (int16_t)((int8_t)c[0x26 + slot] + 0x1e);
    if (cost > (int16_t)rd(sides, (uint16_t)(rd(side, 0) * 0x14)) && W2C_CALL(w2c_gameTurnNumberBlocks)() > 5)
        return 0;
    c[0x2c] = (uint8_t)type;
    c[0x2d] = c[0x1a + slot];
    if (vectorFlag != 0)
        w2c_vectorCityToBlock(index, target, cities);
    else
        wr(c, 0x31, 0);
    return 1;
}

/* 1.02 623c:103d (best_production_for): scores the city's four slots (types: signed bytes +0x16.., strength +0x1e, time
   +0x1a, movement +0x22 of the record) for `mode`: strength is raised by 2 for a side with the word at ds:0xf0 +
   side*2 set, capped at 9, plus 2 for a type whose trait byte 5 is 1; time grows by 1 when the strength is below 3 (not
   mode 6), capped at 10; mode 4 skips types without trait 0. The score is (10 - time) * timeWeight[mode] + strength *
   strengthWeight[mode] + movement * movementWeight[mode] / 2. `inspect` returns the best type (or -1); otherwise
   0 when none, else setCityProduction (vector when target is not -1) and 1. */
int16_t w2c_bestProductionForBlock(int16_t index, int16_t mode, int16_t target, int16_t inspect, uint8_t *cities,
                                   const uint8_t *side, const uint8_t *sides, const uint8_t *enhanced,
                                   const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                                   const uint8_t *movementWeight)
{
    int16_t highest = 0, best = -1;
    const uint8_t *c = city(cities, index);
    for (int si = 3; si >= 0; --si) {
        int16_t unit = (int8_t)c[0x16 + si];
        if (unit < 0)
            continue;
        int16_t bonus = rd(enhanced, (uint16_t)(rd(side, 0) * 2)) != 0 ? 2 : 0;
        int16_t strength = (int16_t)((int8_t)c[0x1e + si] + bonus);
        if (strength > 9)
            strength = 9;
        if (traits[unit * 6 + 5] == 1)
            strength += 2;
        int16_t time = (int8_t)c[0x1a + si];
        if (mode != 6 && strength < 3)
            ++time;
        if (time > 10)
            time = 10;
        if (traits[unit * 6] == 0 && mode == 4)
            continue;
        int16_t movement = (int16_t)(((int8_t)c[0x22 + si] * (int16_t)rd(movementWeight, (uint16_t)(mode * 2))) / 2);
        int16_t score = (int16_t)(movement + (10 - time) * (int16_t)rd(timeWeight, (uint16_t)(mode * 2)) +
                                  strength * (int16_t)rd(strengthWeight, (uint16_t)(mode * 2)));
        if (score > highest) {
            highest = score;
            best = unit;
        }
    }
    if (inspect != 0)
        return best;
    if (best == -1)
        return 0;
    w2c_setCityProductionBlock(index, best, target != -1, target, cities, side, sides);
    return 1;
}

/* 1.02 6f8c:0dd7 (city_produce_army): makes an army record of the city's producing type (byte +0x2c): type, owner
   (+0x15), strength (slot byte +0x22, twice), time (+0x1e, plus 2 up to 9 for an enhanced side), city index, 0, half the
   cost (signed +0x26 / 2), clears the city's counter (+0x2d). With vector -1 it stands at (x, y), flagged on the map
   by markArmyTile; otherwise it starts at (-1 or, for a vector from index 100, -2; -1) with the vector in bits 1..7 of
   byte +0xf and 0x65 in +0x10. Null when no record is free. */
uint8_t *w2c_cityProduceArmyBlock(int16_t index, int16_t x, int16_t y, int16_t vector, uint8_t *cities,
                                  uint8_t *armies, uint8_t *armyCount, const uint8_t *side, const uint8_t *enhanced,
                                  uint8_t *tiles)
{
    uint8_t *c = city(cities, index);
    int16_t type = (int8_t)c[0x2c];
    int16_t slot = w2c_citySlotOfTypeBlock(index, type, cities);
    uint8_t *rec = w2c_allocateArmyBlock(armies, armyCount, side);
    if (rec == NULL)
        return NULL;
    if (vector == -1) {
        wr(rec, 0, (uint16_t)x);
        wr(rec, 2, (uint16_t)y);
    }
    rec[4] = (uint8_t)type;
    rec[5] = c[0x15];
    rec[6] = c[0x22 + slot];
    rec[7] = c[0x22 + slot];
    if (rd(enhanced, (uint16_t)(rd(side, 0) * 2)) != 0)
        rec[8] = (int8_t)c[0x1e + slot] + 2 > 9 ? 9 : (uint8_t)(c[0x1e + slot] + 2);
    else
        rec[8] = c[0x1e + slot];
    rec[9] = (uint8_t)index;
    rec[0xa] = 0;
    rec[0xb] = (uint8_t)((int8_t)c[0x26 + slot] / 2);
    c[0x2d] = 0;
    if (vector != -1) {
        wr(rec, 0, vector >= 100 ? 0xfffe : 0xffff);
        wr(rec, 2, 0xffff);
        rec[0xf] = (uint8_t)((rec[0xf] & 1) | (uint8_t)((vector & 0x7f) << 1));
        rec[0x10] = 0x65;
    } else {
        rec[0xf] &= 1;
        rec[0xe] &= 0xf0;
        rec[0x10] = 0xff;
        w2c_markArmyTileBlock(rec, tiles);
    }
    return rec;
}

#ifdef W2C_COMPARE
uint32_t w2c_cityProduceArmyBlockFar(int16_t index, int16_t x, int16_t y, int16_t vector, uint8_t *cities,
                                     uint8_t *armies, uint8_t *armyCount, const uint8_t *side,
                                     const uint8_t *enhanced, uint8_t *tiles)
{
    uint8_t *rec = w2c_cityProduceArmyBlock(index, x, y, vector, cities, armies, armyCount, side, enhanced, tiles);
    return rec ? (0x1e1du << 16) | (uint32_t)(0x8880 + (rec - armies)) : 0;
}
#endif

/* 1.02 6bd8:0381 (produce_garrison): the city makes an army at its own tile (vector -1), whose byte +7 is cleared; the
   city's producing type becomes 0xff and its counter 0, and the tile (second byte) gets 0x10. */
void w2c_produceGarrisonBlock(int16_t index, uint8_t *cities, uint8_t *armies, uint8_t *armyCount,
                              const uint8_t *side, const uint8_t *enhanced, uint8_t *tiles)
{
    uint8_t *c = city(cities, index);
    uint8_t *rec = w2c_cityProduceArmyBlock(index, (int16_t)rd(c, 0), (int16_t)rd(c, 2), -1, cities, armies,
                                            armyCount, side, enhanced, tiles);
    if (rec != NULL)
        rec[7] = 0;
    c[0x2c] = 0xff;
    c[0x2d] = 0;
    tiles[(uint16_t)((int16_t)rd(c, 2) * 0xe0 + rd(c, 0) * 2 + 1)] |= 0x10;
}

W2C_CALLEE(int16_t, w2c_armiesAtTileBlocksy, (int16_t x, int16_t y, int16_t *count));

/* 1.02 6bd8:025a (neutral_production_turn): from turn 2 on (word 3c04:0x11a), each neutral city (owner 15) standing
   on a city tile with nonzero byte +0x30 counts its production down (byte +0x2d); at zero it makes a garrison army.
   A neutral city not building and with fewer than 4 armies on its tile picks a production with mode 2 and no
   vector. The original's call to bestProductionFor passes 3 of its 4 words; the fourth (inspect) is the caller's saved
   DI, taken as 0 here. */
void w2c_doNeutralProductionBlock(const uint8_t *turnWord, const uint8_t *cityCount, uint8_t *cities,
                                  uint8_t *tiles, const uint8_t *classes,
                                  uint8_t *armies, uint8_t *armyCount, const uint8_t *side, const uint8_t *sides,
                                  const uint8_t *enhanced, const uint8_t *traits, const uint8_t *timeWeight,
                                  const uint8_t *strengthWeight, const uint8_t *movementWeight)
{
    if ((int16_t)rd(turnWord, 0) < 2)
        return;
    for (int16_t i = (int16_t)rd(cityCount, 0); i-- > 0;) {
        uint8_t *c = city(cities, i);
        if (c[0x15] != 0xf)
            continue;
        if (classes[tiles[(uint16_t)((int16_t)rd(c, 2) * 0xe0 + rd(c, 0) * 2)]] != 0xa)
            continue;
        if (c[0x30] == 0)
            continue;
        if (c[0x2d] != 0) {
            --c[0x2d];
            if (c[0x2d] == 0)
                w2c_produceGarrisonBlock(i, cities, armies, armyCount, side, enhanced, tiles);
        }
        if (w2c_cityIsBuildingBlock(i, cities))
            continue;
        int16_t count;
        W2C_CALL(w2c_armiesAtTileBlocksy)((int16_t)rd(c, 0), (int16_t)rd(c, 2), &count);
        if (count < 4)
            w2c_bestProductionForBlock(i, 2, -1, 0, cities, side, sides, enhanced, traits, timeWeight,
                                       strengthWeight, movementWeight);
    }
}
