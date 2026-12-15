#include "pilot_y.h"
#include "image_bridge.h"

#define CITY 0x41u /* city record size; fields below are offsets from the cities block (3c04:0x157d) */

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 1b62:02e2 (FUN_1b62_02e2): sets bit 0x10 in the second byte of the map tile at the point (x, y) words
   behind `pos` (tiles are words, 112 to a row, in the map segment 1e1d). */
void w2c_markArmyTileBlock(const uint8_t *pos, uint8_t *tiles)
{
    tiles[(uint16_t)((int16_t)rd(pos, 2) * 0xe0 + rd(pos, 0) * 2 + 1)] |= 0x10;
}

/* 1.02 1b62:0309 (FUN_1b62_0309): first free army record (byte +5 is 0xff) out of 1000 of 0x16 bytes at 1e1d:0x8880,
   or null. The count word at 3c04:0x181 grows to cover it; the record is made the current side's (byte
   3c04:0x110) with flags word +0xc = 1, +0xf and +0xe low bits cleared, +0x10 = 0xff, +0x11 = 0, +0x12 and
   +0x14 = 0xffff. */
uint8_t *w2c_allocateArmyBlock(uint8_t *armies, uint8_t *armyCount, const uint8_t *side)
{
    int16_t cx;
    for (cx = 0; cx < 1000; ++cx)
        if (armies[(uint16_t)(cx * 0x16 + 5)] == 0xff)
            break;
    if (cx >= 1000)
        return NULL;
    uint8_t *rec = armies + cx * 0x16;
    if ((int16_t)rd(armyCount, 0) <= cx)
        wr(armyCount, 0, (uint16_t)(cx + 1));
    rec[5] = side[0];
    wr(rec, 0xc, 1);
    rec[0xf] &= 1;
    rec[0xe] &= 0xf0;
    rec[0x10] = 0xff;
    rec[0x11] = 0;
    wr(rec, 0x12, 0xffff);
    wr(rec, 0x14, 0xffff);
    return rec;
}

#ifdef W2C_COMPARE
/* The checker compares a far pointer result; this gives the original's DX:AX for a record of the army block. */
uint32_t w2c_allocateArmyBlockFar(uint8_t *armies, uint8_t *armyCount, const uint8_t *side)
{
    uint8_t *rec = w2c_allocateArmyBlock(armies, armyCount, side);
    return rec ? (0x1e1du << 16) | (uint32_t)(0x8880 + (rec - armies)) : 0;
}
#endif

/* 1.02 7087:0000 (city_slot_of_type): which of the city's four production slots (signed bytes at +0x16 in its
   record) holds `type`; 0 when none does. */
int16_t w2c_citySlotOfTypeBlock(int16_t city, int16_t type, const uint8_t *cities)
{
    int16_t slot = 0;
    for (int16_t cx = 0; cx < 4; ++cx) {
        if ((int8_t)cities[(uint16_t)(city * CITY + cx + 0x16)] == type)
            break;
        ++slot;
    }
    return slot >= 4 ? 0 : slot;
}

/* 1.02 623c:0fd5 (city_is_building): 1 when the city's production counter (byte +0x2d) is nonzero and differs from
   the build time (bytes +0x1a, one per slot) of the slot holding the producing type (byte +0x2c). */
int16_t w2c_cityIsBuildingBlock(int16_t city, const uint8_t *cities)
{
    if (cities[(uint16_t)(city * CITY + 0x2d)] == 0)
        return 0;
    int16_t slot = w2c_citySlotOfTypeBlock(city, (int8_t)cities[(uint16_t)(city * CITY + 0x2c)], cities);
    return cities[(uint16_t)(city * CITY + 0x2d)] != cities[(uint16_t)(city * CITY + slot + 0x1a)];
}

/* 1.02 623c:0f10 (vector_city_to): sets a producing city's vector (word +0x31 = 1, target x +0x33, y +0x35) to the
   centre of city `target`, or to (-2, -2) when the producer's index is 100 or more; an idle city's vector is cleared
   (+0x31 = 0, +0x33 = +0x35 = -1). */
void w2c_vectorCityToBlock(int16_t city, int16_t target, uint8_t *cities)
{
    uint8_t *c = cities + (uint16_t)(city * CITY);
    if (!w2c_cityIsBuildingBlock(city, cities)) {
        wr(c, 0x31, 0);
        wr(c, 0x33, 0xffff);
        wr(c, 0x35, 0xffff);
        return;
    }
    if (city < 100) {
        wr(c, 0x33, rd(cities, (uint16_t)(target * CITY)));
        wr(c, 0x35, rd(cities, (uint16_t)(target * CITY + 2)));
    } else {
        wr(c, 0x33, 0xfffe);
        wr(c, 0x35, 0xfffe);
    }
    wr(c, 0x31, 1);
}

/* 1.02 66d4:08f4 (item_reserved): 1 for a by-value item argument whose kind byte (stack byte +0x14, the low byte
   of `kindAndAmount`) is 6, 5 or 8, or 2 with its amount byte (the high byte, signed) at least 2. */
int16_t w2c_itemReservedBlock(uint16_t kindAndAmount)
{
    W2cItem item = {{0}};

    item.power = (int8_t)(uint8_t)kindAndAmount;
    item.amount = (int8_t)(kindAndAmount >> 8);
    return w2c_itemReserved(&item);
}

/* 1.02 828e:0b51 (FUN_828e_0b51): eight-way direction from (x1, y1) towards (x2, y2): 0 north, 1 north-east, 2 east ...
   by the signs of the differences (0 when the points coincide). */
int16_t w2c_mapScrollDirectionBlock(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    if (x1 == x2)
        return y1 < y2 ? 4 : 0;
    if (y1 == y2)
        return x1 < x2 ? 2 : 6;
    if (x1 > x2 && y1 > y2)
        return 7;
    if (x1 > x2 && y1 < y2)
        return 5;
    if (x1 < x2 && y1 > y2)
        return 1;
    if (x1 < x2 && y1 < y2)
        return 3;
    return 0;
}

/* 1.02 8611:15da (FUN_8611_15da): fills the 9 by 9 byte tile cache at ds:0x5ed4 with 0xff. */
void w2c_clearFogTilesBlock(uint8_t *cache)
{
    for (int i = 0; i < 81; ++i)
        cache[i] = 0xff;
}

/* 1.02 8611:1927 (FUN_8611_1927): clears bit 0 of the snapshot-valid byte at ds:0x6469. */
void w2c_invalidateMapDisplayBlock(uint8_t *flag) { flag[0] &= 0xfe; }

/* 1.02 8611:18e8 (FUN_8611_18e8): copies the 0x2a6-byte map view at ds:0x5f25 to ds:0x61cb (view and snapshot
   are one block here, the snapshot 0x2a6 bytes after the view), sets bit 0 of the valid byte ds:0x6469 and of each
   of the 81 tile records' flag byte (8-byte records at ds:0x61e1, 9 to a row of 0x48 bytes). */
void w2c_rememberMapDisplayBlock(uint8_t *view)
{
    for (int i = 0; i < 0x2a6; ++i)
        view[0x2a6 + i] = view[i];
    view[0x544] |= 1;
    for (int dx = 0; dx < 9; ++dx)
        for (int cx = 0; cx < 9; ++cx)
            view[0x2a6 + 0x16 + dx * 0x48 + cx * 8] |= 1;
}
