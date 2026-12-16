#include "pilot_ab3.h"
#include <string.h>
#include "combat.h"
#include "image_bridge.h"

#include <stddef.h>

#include "pilot_r.h"

W2C_CALLEE_HOOK(void, w2c_soundSplashBlocksab3, (void))

/* 1.02 6d51:1244 (FUN_6d51_1244, battle history): each side keeps two history events, a record of 43 bytes:
   +0 count, +1/+2 priorities, +3/+5 detail words, +7/+9 city words, text slots at +0xb and +0x1b. While fewer
   than two are held the next slot is used; then the slot with the lower priority byte (signed compare, slot 1
   when the two are equal or +2 is higher) is replaced only when its priority is above the new one. The name
   is copied with its terminator from where the slot starts, which may run into the next record. */
void w2c_recordBattleHistoryBlock(int16_t side, int8_t priority, int16_t detail, int16_t city, const uint8_t *name,
                                  uint8_t *history)
{
    /* 3c04:0x13e3 holds the eight 43-byte event records, then the relation bytes the name may run into. */
    static W2cHeroBattleRecords heroes;
    static W2cCombat combat;
    W2cAiImage *g = w2c_bridgeAiReset();
    memset(&heroes, 0, sizeof(heroes));
    memset(&combat, 0, sizeof(combat));
    combat.heroes = &heroes;
    g->ai.combat = &combat;
    memcpy(heroes.history, history, sizeof(heroes.history));
    memcpy(g->b->diplomacy, history + sizeof(heroes.history), 384 - sizeof(heroes.history));
    w2c_recordBattleHistory(&g->b->turn, side, (uint8_t)priority, detail, city, (const char *)name);
    memcpy(history, heroes.history, sizeof(heroes.history));
    memcpy(history + sizeof(heroes.history), g->b->diplomacy, 384 - sizeof(heroes.history));
}

/* 1.02 67cc:16cd (hero_drop_items, called when a hero dies): clears the hero's active word (ds:0x543, by its
   experience byte +10), lists what it carries (796c:03d9 mode 2, original) and drops each item on the tile (x, y):
   location 1 on land, 0 when the tile's class (ds:0x710, by the map byte at 0160:y*0xe0+x*2) is 2, which also
   plays the splash sound (7dda:023d, original, skipped when no item is carried). Item +2 is the location, +3
   the carrier word (cleared), +5 and +7 the tile. An item whose id is the current side (ds:0x110) is that
   side's standard: the cities vectoring to it (7087:0410 with -2: the current side's cities whose vector flag
   +0x31 is set and vector x +0x33 is -2) lose their vector (flag 0, targets -1). */
void w2c_dropDeadHeroItemsBlock(int16_t h, int16_t x, int16_t y, uint8_t *heroActive, const uint8_t *tiles,
                                const uint8_t *classes, const uint8_t *side, uint8_t *itemCount, uint8_t *itemIds,
                                uint8_t *items, uint8_t *cities, const uint8_t *armies, uint8_t *names)
{
    static W2cHeroBattleRecords heroes;
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_bridgeCombatTurn(b, NULL);
    W2cPoint contact;
    contact.x = x;
    contact.y = y;
    memset(&heroes, 0, sizeof(heroes));
    w2c_bridgeWordsIn(heroes.active, heroActive, 40);
    t->computer->combat->heroes = &heroes;
    w2c_bridgeArmiesIn(b, 8, armies);
    w2c_bridgeTilesIn(b, tiles, 2 * W2C_MAP_WIDTH);
    w2c_bridgeClassesIn(b, classes);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeItemsIn(b, items + 9);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    w2c_bridgeCitiesIn(b, cities);
    w2c_dropDeadHeroItems(t, h, contact);
    w2c_bridgeWordsOut(heroActive, heroes.active, 40);
    w2c_bridgeItemsOut(b, items + 9);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
    w2c_bridgeCitiesOut(b, cities);
}

/* 1.02 67cc:1aff (FUN_67cc_1aff, battle losses). battle is the record at ds:0x41fa (w2c_bridgeBattleIn), losses the
   tallies at 3c04:0x1163, traits ds:0x45c4; the carried list at ds:0x482e/0x4bfc/0x483c, items 3c04:0xce0. */
void w2c_recordBattleLossesBlock(const uint8_t *battle, uint8_t *losses, const uint8_t *traits, uint8_t *itemCount,
                                 uint8_t *itemIds, uint8_t *items, uint8_t *names)
{
    static W2cBattle fight;
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_bridgeCombatTurn(b, NULL);
    w2c_bridgeBattleIn(&fight, battle);
    w2c_bridgeTraitsIn(b, traits);
    w2c_bridgeItemsIn(b, items + 9);
    w2c_bridgeCarriedIn(b, itemCount, itemIds, names);
    w2c_bridgeLossesIn(t, losses);
    /* The original finds a fallen hero by scanning its army count down for the fighter's pointer; the count
       covers every fighter, so the live count is one past the highest fighter index. */
    for (int i = 0; i < fight.attacker_count + fight.defender_count; ++i) {
        int index = i < fight.attacker_count ? fight.attackers[i].index : fight.defenders[i - fight.attacker_count].index;
        if (index >= b->world.army_count)
            b->world.army_count = (int16_t)(index + 1);
    }
    w2c_recordBattleLosses(t, &fight, (int8_t)battle[0], (int8_t)battle[1]);
    w2c_bridgeLossesOut(t, losses);
    w2c_bridgeItemsOut(b, items + 9);
    w2c_bridgeCarriedOut(b, itemCount, itemIds, names);
}
