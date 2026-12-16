#include "pilot_z.h"
#include <string.h>
#include "combat.h"
#include "image_bridge.h"
#include "pilot_zw.h"
#include "recruitment.h"
#include "economy.h"

/* 796c:03d9 (list_carried_items) runs as the original (its hook is defined in pilot_r.c): mode 2 lists the items a hero carries into the count word
   at ds:0x482e and the id list at ds:0x4bfc, and their names into ds:0x483c. */
W2C_CALLEE(void, w2c_listCarriedItemsBlocks, (int16_t mode, int16_t a, int16_t b, uint8_t *army));

/* 1.02 1b62:0005 (add_army_strength): adds the signed byte to the army's strength (+8), keeping it at most 9. */
void w2c_addArmyStrengthBlock(uint8_t *army, int8_t amount)
{
    W2cSelectedArmy live;
    w2c_bridgeArmyIn(&live, army);
    w2c_addArmyStrength(&live, amount);
    w2c_bridgeArmyOut(&live, army);
}

/* 1.02 1b62:03be (mark_army_slot_unused): sets the army's tile to (-1,-1), type and owner to 255, clears every
   order bit but the top one (+0xe) and every vector bit but the lowest (+0xf), arrival (+0x10) to 255 and
   movement (+7) to 0. */
void w2c_releaseArmyBlock(uint8_t *army)
{
    W2cSelectedArmy a;
    w2c_bridgeArmyIn(&a, army);
    w2c_releaseArmy(&a);
    w2c_bridgeArmyOut(&a, army);
}

/* 1.02 828e:044a (city_at): the first city whose 2x2 footprint holds (x, y), else -1. cities is the block at
   3c04:0x157b (count word, then 0x41-byte records with x at +0 and y at +2). */
int16_t w2c_getCityAtBlock(int16_t x, int16_t y, const uint8_t *cities)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint tile;
    tile.x = x;
    tile.y = y;
    w2c_bridgeCitiesIn(b, cities);
    return w2c_getCityAt(&b->turn, tile);
}

/* 1.02 828e:04b5 (site_at): the first site at exactly (x, y), else -1. sites is the block at 3c04:0x80f (count
   word, then 0x1f-byte records with x at +0 and y at +2). */
int16_t w2c_siteAtBlock(int16_t x, int16_t y, const uint8_t *sites)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint tile;

    tile.x = x;
    tile.y = y;
    w2c_bridgeSitesIn(b, sites);
    return w2c_siteAt(&b->world, tile);
}

/* 1.02 828e:03f9 (count_cities_by_side): clears the eight city counters (ds:0x5dea) and counts the cities by
   owner byte (+0x15 in a record), signed, owners below 8 only. */
void w2c_countCitiesOwnedBlock(const uint8_t *cities, uint8_t *counts)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesIn(b, cities);
    w2c_bridgeWords8(b->turn.cities_owned, counts);
    w2c_countCitiesOwned(&b->turn);
    w2c_bridgePutWords8(counts, b->turn.cities_owned);
}

/* 1.02 828e:02bf (compute_upkeep): clears the eight upkeep words (ds:0x5dda), then from the last army down adds
   each placed army's upkeep (signed byte +0xb, at least 4 when flag 0x1000 of +0xc is set) to its owner's word.
   An army counts when its owner byte (+5, signed) is below 8 and both coordinates are not negative. */
void w2c_computeUpkeepBlock(const uint8_t *armyCount, const uint8_t *armies, uint8_t *upkeep)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeArmiesIn(b, zSWord(armyCount, 0), armies);
    w2c_bridgeWords8(b->turn.economy.upkeep, upkeep);
    w2c_computeUpkeep(&b->turn);
    w2c_bridgePutWords8(upkeep, b->turn.economy.upkeep);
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
                                 uint8_t *itemIds, uint8_t *items, uint8_t *names)
{
    W2cBridge *b = w2c_bridgeReset();
    int16_t sum;
    w2c_bridgeArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    w2c_bridgeItemsIn(b, items + 9);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    sum = w2c_sideGoldPerCity(&b->turn, side);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
    return sum;
}

/* 1.02 66d4:0874 (hero_double_move_items): lists the hero's carried items and counts those of type 6. */
int16_t w2c_heroDoubleMoveItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items,
                                     const uint8_t *armies, uint8_t *names)
{
    W2cBridge *b = w2c_bridgeReset();
    int16_t count, index = (int16_t)((hero - armies) / W2C_BRIDGE_ARMY);
    /* The original finds the hero by scanning the army count (3c04:0x181, at least 4 in the spec) down. */
    w2c_bridgeArmiesIn(b, (int16_t)(index + 1), armies);
    w2c_bridgeItemsIn(b, items + 9);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    count = w2c_heroDoubleMoveItems(&b->turn, index);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
    return count;
}

/* The hero's army index is not in the blocks (only a pointer into them): the original's list, just written to
   ds:0x482e / 0x4bfc, names it through the carrier word of its first item. No item is carried: no index matches. */
static int16_t carrierOfList(W2cBridge *b, const uint8_t *hero, const uint8_t *itemCount, const uint8_t *itemIds)
{
    int16_t index = -1;

    if (w2c_bridgeWord(itemCount, 0) > 0)
        index = b->items[(uint16_t)w2c_bridgeWord(itemIds, 0) % 22].carrier;
    if (index >= 0 && index < 1000) {
        w2c_bridgeArmyIn(&b->armies[index], hero);
        b->world.army_count = (int16_t)(index + 1);
    }
    return index;
}

/* 1.02 6a89:0d1a (hero_battle_items): lists the hero's carried items (the original's list lands in the blocks) and
   sums the amounts of those of type 1, which the live function does. */
int16_t w2c_heroBattleItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    W2cBridge *b = w2c_bridgeReset();

    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    w2c_bridgeItemsIn(b, items + W2C_BRIDGE_ITEM_BASE);
    return (int16_t)w2c_heroBattleItems(&b->turn, carrierOfList(b, hero, itemCount, itemIds));
}

/* 1.02 6a89:0d71 (hero_command_items): lists the hero's carried items, adds the amount of each type 2 item and
   one for each type 8 item. */
int16_t w2c_heroCommandItemsBlock(uint8_t *hero, uint8_t *itemCount, uint8_t *itemIds, uint8_t *items)
{
    W2cBridge *b = w2c_bridgeReset();

    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    w2c_bridgeItemsIn(b, items + W2C_BRIDGE_ITEM_BASE);
    return (int16_t)w2c_heroCommandItems(&b->turn, carrierOfList(b, hero, itemCount, itemIds));
}
