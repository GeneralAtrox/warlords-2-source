#include "pilot_z2.h"

#include "pilot_p.h"
#include "pilot_z.h"
#include "pilot_zw.h"

/* Original callees (hooks: nearestCity in pilot_zh.c, defined here: the other two). 828e:04fa picks the nearest
   city of an owner; 7563:0b47 (standard_planted_at) says whether the side's standard is planted and where;
   1b62:007d (armies_at_tile) fills the far-pointer list at ds:0x5e1e with the armies on a tile. */
W2C_CALLEE(int16_t, w2c_nearestCityBlocks, (int16_t x, int16_t y, int16_t owner, int16_t visibleOnly));
W2C_CALLEE_HOOK(int16_t, w2c_standardPlantedAtBlocks, (int16_t side, int16_t *x, int16_t *y))
W2C_CALLEE_HOOK(uint32_t, w2c_armiesAtTileBlocks, (int16_t x, int16_t y, int16_t *count))

/* 1.02 828e:0372 (compute_income): clears the eight income words (ds:0x5dca), adds every city's income word
   (+0x2a of the record) to its owner (owner byte +0x15, signed, below 8 only), then adds for each side the
   side's per-city gold (side_gold_per_city) times its city count (ds:0x5dea). */
void w2c_recalcIncomeBlock(const uint8_t *cities, uint8_t *income, const uint8_t *counts, const uint8_t *armyCount,
                           uint8_t *armies, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < 8; i++)
        zPut(income, (uint16_t)(i * 2), 0);
    for (i = 0; i < zSWord(cities, 0); i++) {
        const uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        int8_t owner = (int8_t)c[0x15];
        if (owner < 8)
            zPut(income, (uint16_t)(owner * 2), (int16_t)(zSWord(income, (uint16_t)(owner * 2)) + zSWord(c, 0x2a)));
    }
    for (i = 0; i < 8; i++) {
        int16_t gold = w2c_sideGoldPerCityBlock(i, armyCount, armies, itemCount, itemIds, items);
        int16_t add = (int16_t)(gold * zSWord(counts, (uint16_t)(i * 2)));
        zPut(income, (uint16_t)(i * 2), (int16_t)(zSWord(income, (uint16_t)(i * 2)) + add));
    }
}

/* 1.02 8cc6:0827 (apply_income): recalculates income and upkeep, adds income minus upkeep of the current side
   to its gold (word +0 of its 0x14-byte side record at 3c04:0x185) and floors the gold at zero. */
void w2c_applyIncomeBlock(const uint8_t *side, uint8_t *sides, uint8_t *income, uint8_t *upkeep, const uint8_t *cities,
                          const uint8_t *counts, const uint8_t *armyCount, uint8_t *armies, uint8_t *itemCount,
                          uint8_t *itemIds, uint8_t *items)
{
    uint16_t s = (uint16_t)zSWord(side, 0);
    uint16_t rec = (uint16_t)(s * 0x14);
    int16_t gold;
    w2c_recalcIncomeBlock(cities, income, counts, armyCount, armies, itemCount, itemIds, items);
    w2c_computeUpkeepBlock(armyCount, armies, upkeep);
    zPut(sides, rec, (int16_t)(zSWord(sides, rec) + (int16_t)(zSWord(income, (uint16_t)(s * 2)) -
                                                              zSWord(upkeep, (uint16_t)(s * 2)))));
    gold = zSWord(sides, rec);
    if (gold < 0)
        zPut(sides, rec, 0);
}

/* 1.02 828e:0651 (delivery_destination_at): the nearest city of the current side to (x, y); but if the side's
   standard is planted and nearer than that city by map distance, the side number plus 100. */
int16_t w2c_deliveryDestinationAtBlock(int16_t x, int16_t y, const uint8_t *side, const uint8_t *cities)
{
    int16_t sd = zSWord(side, 0);
    int16_t nearest = W2C_CALL(w2c_nearestCityBlocks)(x, y, sd, 0);
    int16_t px = 0, py = 0;
    int16_t result = nearest;
    if (W2C_CALL(w2c_standardPlantedAtBlocks)(sd, &px, &py) != 0) {
        const uint8_t *c = cities + 2 + (uint16_t)(nearest * 0x41);
        int16_t toCity = w2c_mapDistance(x, y, zSWord(c, 0), zSWord(c, 2));
        int16_t toStandard = w2c_mapDistance(x, y, px, py);
        if (toStandard < toCity)
            result = (int16_t)(sd + 100);
    }
    return result;
}

/* 1.02 8cc6:05fb (reset_movement): for each placed army (x not negative) of the current side: the movement
   (+7) becomes the top-up (+6) plus the old value capped at 2 (signed), or that cap plus 20 when flag 0x1000 is
   set; an army whose +0x12/+0x14 equal its own tile loses them (-1). Then for each hero (type 0x1c) carrying a
   double-move item (type 6), every army on its tile gets its +6 added to +7 (armies_at_tile). Finally movement
   above 99 (signed) of any army of the side is set to 99. */
void w2c_resetMovementBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies, const uint8_t *list,
                            uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    int16_t sd = zSWord(side, 0), i;
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        uint8_t *a = armies + (uint16_t)(i * 0x16);
        int16_t cap;
        if ((int8_t)a[5] != sd || zSWord(a, 0) < 0)
            continue;
        cap = (int8_t)a[7] > 2 ? 2 : (int8_t)a[7];
        if ((zWord(a, 0xc) & 0x1000) != 0)
            a[7] = (uint8_t)(cap + 0x14);
        else
            a[7] = (uint8_t)(a[6] + cap);
        if (zWord(a, 0x12) == zWord(a, 0) && zWord(a, 0x14) == zWord(a, 2)) {
            zPut(a, 0x12, -1);
            zPut(a, 0x14, -1);
        }
    }
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        uint8_t *a = armies + (uint16_t)(i * 0x16);
        int16_t n = 0, d;
        if ((int8_t)a[5] != sd || a[4] != 0x1c)
            continue;
        if (w2c_heroDoubleMoveItemsBlock(a, itemCount, itemIds, items) == 0)
            continue;
        W2C_CALL(w2c_armiesAtTileBlocks)(zSWord(a, 0), zSWord(a, 2), &n);
        for (d = 0; d < n; d++) {
            uint8_t *other = armies + (uint16_t)(zWord(list, (uint16_t)(d * 4)) - 0x8880);
            other[7] = (uint8_t)(other[7] + other[6]);
        }
    }
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        uint8_t *a = armies + (uint16_t)(i * 0x16);
        if ((int8_t)a[5] == sd && (int8_t)a[7] > 0x63)
            a[7] = 0x63;
    }
}

/* 1.02 8cc6:089d (clear_city_army_movement_flag): for each army of the current side with any flag bit set in
   +0xc, clears flag 0x1000 when its tile is inside a city. */
void w2c_disembarkCityArmiesBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                  const uint8_t *cities)
{
    int16_t sd = zSWord(side, 0), i;
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        uint8_t *a = armies + (uint16_t)(i * 0x16);
        if ((int8_t)a[5] != sd || zWord(a, 0xc) == 0)
            continue;
        if (w2c_getCityAtBlock(zSWord(a, 0), zSWord(a, 2), cities) >= 0)
            zPut(a, 0xc, (int16_t)(zWord(a, 0xc) & 0xefff));
    }
}

/* 1.02 8c07:0113 (reset_current_player_army_flags): clears flags 0x40 and 0x200 (+0xc) of every army whose owner
   byte equals the current side's low byte, copies words +4 and +6 of the side's record (3c04:0x185 + side*0x14)
   to ds:0x3250 and ds:0x3252, and returns 1. */
int16_t w2c_resetArmyOrderFlagsBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies,
                                     const uint8_t *sides, uint8_t *pos)
{
    int16_t i;
    uint16_t rec = (uint16_t)(zSWord(side, 0) * 0x14);
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        uint8_t *a = armies + (uint16_t)(i * 0x16);
        if (a[5] != side[0])
            continue;
        zPut(a, 0xc, (int16_t)(zWord(a, 0xc) & 0xffbf));
        zPut(a, 0xc, (int16_t)(zWord(a, 0xc) & 0xfdff));
    }
    zPut(pos, 0, zSWord(sides, (uint16_t)(rec + 4)));
    zPut(pos, 2, zSWord(sides, (uint16_t)(rec + 6)));
    return 1;
}

/* 1.02 8c07:040e (cycle_to_nearest_eligible_army): among the current side's armies (owner byte equal to the
   side's low byte) that are placed (x not negative), have flag 1 and not flag 0x40, finds the one nearest
   (|dx| + |dy|, zero counted as 9000) to the position at ds:0x3250/0x3252: the nearest without flag 0x200
   first, else the nearest with it (then the 0x200 flag is cleared on all the side's armies). The position
   becomes the chosen army's tile and its far pointer (armySegment:offset) is returned, or 0 for none. */
uint32_t w2c_findNextAvailableArmyBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies, uint8_t *pos,
                                        uint16_t armySegment)
{
    int16_t plain = -1, marked = -1, plainDist = 10000, markedDist = 10000, i, chosen;
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        const uint8_t *a = armies + (uint16_t)(i * 0x16);
        int16_t dx, dy, dist;
        if (a[5] != side[0] || zSWord(a, 0) < 0 || (zWord(a, 0xc) & 1) == 0 || (zWord(a, 0xc) & 0x40) != 0)
            continue;
        dx = (int16_t)(zSWord(a, 0) - zSWord(pos, 0));
        dy = (int16_t)(zSWord(a, 2) - zSWord(pos, 2));
        dist = (int16_t)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
        if (dist == 0)
            dist = 0x2328;
        if ((zWord(a, 0xc) & 0x200) != 0) {
            if (dist < markedDist) {
                marked = i;
                markedDist = dist;
            }
        } else if (dist < plainDist) {
            plain = i;
            plainDist = dist;
        }
    }
    if (plain == -1 && marked == -1)
        return 0;
    chosen = plain != -1 ? plain : marked;
    zPut(pos, 0, zSWord(armies + (uint16_t)(chosen * 0x16), 0));
    zPut(pos, 2, zSWord(armies + (uint16_t)(chosen * 0x16), 2));
    if (plain == -1) {
        for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
            uint8_t *a = armies + (uint16_t)(i * 0x16);
            if (a[5] == side[0])
                zPut(a, 0xc, (int16_t)(zWord(a, 0xc) & 0xfdff));
        }
    }
    return ((uint32_t)armySegment << 16) | (uint16_t)(chosen * 0x16 + 0x8880);
}

/* 1.02 8c07:0000 (mark_eligible_army_tiles): for each army of the current side (owner byte equals the side's low
   byte) without flag 1 and with movement (+7) not below +6 (signed bytes): when its tile's terrain class
   (classes[map tile byte]) is 7, 4, 5, 1, 8 or 9, or the flag map byte at (x, y) has any of bits 0x1f, sets
   bit 0x20 in the high byte of the map word at (x, y) (rows of 0xe0 bytes, 2 per tile). */
void w2c_fortifyStationaryArmiesBlock(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies,
                                      uint8_t *map, const uint8_t *flagMap, const uint8_t *classes)
{
    int16_t i;
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        const uint8_t *a = armies + (uint16_t)(i * 0x16);
        uint16_t x, y, at;
        int8_t cls;
        if (a[5] != side[0] || (zWord(a, 0xc) & 1) != 0 || (int8_t)a[7] < (int8_t)a[6])
            continue;
        x = zWord(a, 0);
        y = zWord(a, 2);
        at = (uint16_t)(y * 0xe0 + x * 2);
        cls = (int8_t)classes[map[at]];
        if (cls != 7 && cls != 4 && cls != 5 && cls != 1 && cls != 8 && cls != 9 &&
            (flagMap[(uint16_t)(y * 0x70 + x)] & 0x1f) == 0)
            continue;
        map[(uint16_t)(at + 1)] |= 0x20;
    }
}

/* 1.02 6bd8:0000 (set_city_tiles): writes the tile numbers of a city's 2x2 footprint at the city's (x, y) (words
   +0, +2) into the low byte of four map words: base + 0, 1, 0x10, 0x11 where base is 0x62 + 2*tile (tile below
   6) or 0x80 + 2*(tile - 6) (tile 6 up; tile 15 counts as -1). */
void w2c_setCityTilesBlock(const uint8_t *city, int16_t tile, uint8_t *map)
{
    uint16_t x = zWord(city, 0), y = zWord(city, 2), at;
    int16_t base;
    if (tile == 0xf)
        tile = -1;
    base = (int16_t)((tile >= 6 ? 0x80 : 0x62) + (tile >= 6 ? (int16_t)((tile - 6) * 2) : (int16_t)(tile * 2)));
    at = (uint16_t)(y * 0xe0 + x * 2);
    map[at] = (uint8_t)base;
    map[(uint16_t)(at + 2)] = (uint8_t)(base + 1);
    map[(uint16_t)(at + 0xe0)] = (uint8_t)(base + 0x10);
    map[(uint16_t)(at + 0xe2)] = (uint8_t)(base + 0x11);
}
