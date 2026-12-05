#include "pilot_z.h"
#include "pilot_zw.h"

/* 796c:03d9 (list_carried_items) runs as the original (its hook is defined in pilot_r.c): mode 2 lists the items a hero carries into the count word
   at ds:0x482e and the id list at ds:0x4bfc, and their names into ds:0x483c. */
W2C_CALLEE(void, w2c_listCarriedItemsBlocks, (int16_t mode, int16_t a, int16_t b, uint8_t *army));

/* 1.02 1b62:0005 (add_army_strength): adds the signed byte to the army's strength (+8), keeping it at most 9. */
void w2c_addArmyStrengthBlock(uint8_t *army, int8_t amount)
{
    army[8] = (uint8_t)(army[8] + (uint8_t)amount);
    if ((int8_t)army[8] > 9)
        army[8] = 9;
}

/* 1.02 1b62:03be (mark_army_slot_unused): sets the army's tile to (-1,-1), type and owner to 255, clears every
   order bit but the top one (+0xe) and every vector bit but the lowest (+0xf), arrival (+0x10) to 255 and
   movement (+7) to 0. */
void w2c_releaseArmyBlock(uint8_t *army)
{
    army[4] = 0xff;
    army[5] = 0xff;
    zPut(army, 0, -1);
    zPut(army, 2, -1);
    army[0xe] &= 0x80;
    army[0xf] &= 1;
    army[0x10] = 0xff;
    army[7] = 0;
}

/* 1.02 828e:044a (city_at): the first city whose 2x2 footprint holds (x, y), else -1. cities is the block at
   3c04:0x157b (count word, then 0x41-byte records with x at +0 and y at +2). */
int16_t w2c_getCityAtBlock(int16_t x, int16_t y, const uint8_t *cities)
{
    int16_t i;
    for (i = 0; i < zSWord(cities, 0); i++) {
        const uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        if ((zSWord(c, 0) == x || zSWord(c, 0) == (int16_t)(x - 1)) &&
            (zSWord(c, 2) == y || zSWord(c, 2) == (int16_t)(y - 1)))
            return i;
    }
    return -1;
}

/* 1.02 828e:04b5 (site_at): the first site at exactly (x, y), else -1. sites is the block at 3c04:0x80f (count
   word, then 0x1f-byte records with x at +0 and y at +2). */
int16_t w2c_siteAtBlock(int16_t x, int16_t y, const uint8_t *sites)
{
    int16_t i;
    for (i = 0; i < zSWord(sites, 0); i++) {
        const uint8_t *s = sites + 2 + (uint16_t)(i * 0x1f);
        if (zSWord(s, 0) == x && zSWord(s, 2) == y)
            return i;
    }
    return -1;
}

/* 1.02 828e:03f9 (count_cities_by_side): clears the eight city counters (ds:0x5dea) and counts the cities by
   owner byte (+0x15 in a record), signed, owners below 8 only. */
void w2c_countCitiesOwnedBlock(const uint8_t *cities, uint8_t *counts)
{
    int16_t i;
    for (i = 0; i < 8; i++)
        zPut(counts, (uint16_t)(i * 2), 0);
    for (i = 0; i < zSWord(cities, 0); i++) {
        int8_t owner = (int8_t)cities[2 + (uint16_t)(i * 0x41) + 0x15];
        if (owner < 8)
            zPut(counts, (uint16_t)(owner * 2), (int16_t)(zSWord(counts, (uint16_t)(owner * 2)) + 1));
    }
}

/* 1.02 828e:02bf (compute_upkeep): clears the eight upkeep words (ds:0x5dda), then from the last army down adds
   each placed army's upkeep (signed byte +0xb, at least 4 when flag 0x1000 of +0xc is set) to its owner's word.
   An army counts when its owner byte (+5, signed) is below 8 and both coordinates are not negative. */
void w2c_computeUpkeepBlock(const uint8_t *armyCount, const uint8_t *armies, uint8_t *upkeep)
{
    int16_t i;
    for (i = 0; i < 8; i++)
        zPut(upkeep, (uint16_t)(i * 2), 0);
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        const uint8_t *a = armies + (uint16_t)(i * 0x16);
        int16_t cost;
        int8_t owner = (int8_t)a[5];
        if (owner >= 8 || zSWord(a, 0) < 0 || zSWord(a, 2) < 0)
            continue;
        cost = (int8_t)a[0xb];
        if ((zWord(a, 0xc) & 0x1000) != 0 && cost <= 4)
            cost = 4;
        zPut(upkeep, (uint16_t)(owner * 2), (int16_t)(zSWord(upkeep, (uint16_t)(owner * 2)) + cost));
    }
}

/* Sums a hero's carried items: the item ids at ds:0x4bfc (ds:0x482e of them) index 0x1d-byte records, type at
   +0x1d and amount at +0x1e from the block at 3c04:0xce0 (record 0 at 0xce0+0x1d, the original's 0xcfd). */
static int16_t carriedItems(const uint8_t *itemCount, const uint8_t *ids, const uint8_t *items, int type,
                            int countAmount)
{
    int16_t sum = 0, j;
    for (j = 0; j < zSWord(itemCount, 0); j++) {
        const uint8_t *it = items + (uint16_t)(zWord(ids, (uint16_t)(j * 2)) * 0x1d);
        if (it[0x1d] == type)
            sum = (int16_t)(sum + (countAmount ? (int8_t)it[0x1e] : 1));
    }
    return sum;
}

/* 1.02 66d4:07cf (side_gold_per_city): for each army from the last down that belongs to `side` (owner byte +5,
   signed) and is a hero (type +4 is 0x1c), lists its carried items (796c:03d9 mode 2) and adds the amount of
   every item of type 7 to the sum, which is returned. */
int16_t w2c_sideGoldPerCityBlock(int16_t side, const uint8_t *armyCount, uint8_t *armies, uint8_t *itemCount,
                                 uint8_t *itemIds, uint8_t *items)
{
    int16_t sum = 0, i;
    for (i = (int16_t)(zSWord(armyCount, 0) - 1); i >= 0; i--) {
        uint8_t *a = armies + (uint16_t)(i * 0x16);
        if ((int8_t)a[5] != side || a[4] != 0x1c)
            continue;
        W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, a);
        sum = (int16_t)(sum + carriedItems(itemCount, itemIds, items, 7, 1));
    }
    return sum;
}

/* 1.02 66d4:0874 (hero_double_move_items): lists the hero's carried items and counts those of type 6. */
int16_t w2c_heroDoubleMoveItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    return carriedItems(itemCount, itemIds, items, 6, 0);
}

/* 1.02 6a89:0d1a (hero_battle_items): lists the hero's carried items and sums the amounts of those of type 1. */
int16_t w2c_heroBattleItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    return carriedItems(itemCount, itemIds, items, 1, 1);
}

/* 1.02 6a89:0d71 (hero_command_items): lists the hero's carried items, adds the amount of each type 2 item and
   one for each type 8 item. */
int16_t w2c_heroCommandItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    return (int16_t)(carriedItems(itemCount, itemIds, items, 2, 1) + carriedItems(itemCount, itemIds, items, 8, 0));
}
