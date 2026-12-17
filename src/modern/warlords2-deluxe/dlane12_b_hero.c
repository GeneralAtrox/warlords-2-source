#include "dlane12_b.h"

#include <string.h>

#include "assault.h"
#include "pilot_da.h"
#include "saved_player.h"

enum { ARMY_BANK = 0x8880, ARMIES = 1000, TILE_CLASSES = 0x710 };

/* The battle globals (2.2.4 from ds:0x8352), as offsets into the block: side bytes, per-unit "counts as a special
   loss" bytes (8 attacking, 32 defending), alive bytes, types, the unit counts and the far pointers to each unit's
   army record. */
enum {
    ATT_SIDE = 0x00, DEF_SIDE = 0x01, ATT_SPECIAL = 0x02, DEF_SPECIAL = 0x0a, ATT_ALIVE = 0x2a, DEF_ALIVE = 0x32,
    ATT_TYPES = 0x7a, DEF_TYPES = 0x82, ATT_COUNT = 0xf2, DEF_COUNT = 0xf3, ATT_ARMY = 0xf4, DEF_ARMY = 0x114
};

static uint16_t word16(const uint8_t *block, uint32_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

/* 2.2.4 8618:10df: the argument is a far pointer to the army record. The original lists the army's items with the
   item query (9095:00cf, operation 2), whose scratch writes are reproduced. */
int16_t w2d_heroItemCommandBlocks(const uint8_t *state, int16_t offset, int16_t segment, uint8_t *count,
                                  uint8_t *list, uint8_t *names, uint16_t army_segment)
{
    int16_t army = w2d_armyIndexFromFar(state, (uint16_t)offset, (uint16_t)segment, army_segment);
    w2d_itemQueryScratch(state, army, count, list, names);
    return w2d_heroItemCommand(state, army);
}

/* 2.2.4 8360:197c: arguments (far army record, x, y). The original drops the items at the (x, y) it is given; the
   live function drops them at the hero's position, so the hero's record is given that position in a copy of the army
   bank (the live function does not write the bank). The item query runs before any item changes. The network sends
   (1762:1a35, 1762:1877) and the water sound (ae5a:01c7) are silent with the network and sound bytes clear. */
void w2d_dropHeroItemsBlocks(uint8_t *state, const uint8_t *tiles, int16_t offset, int16_t segment, int16_t x,
                             int16_t y, uint8_t *count, uint8_t *list, uint8_t *names, uint16_t army_segment)
{
    static W2DSavedCitySession session;
    static W2DSavedPlayer player;
    static W2DArmy armies[ARMIES];
    int16_t army = w2d_armyIndexFromFar(state, (uint16_t)offset, (uint16_t)segment, army_segment);
    int16_t total = (int16_t)word16(state, 0x181);
    if (army < 0)
        return;
    if (total > ARMIES)
        total = ARMIES;
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memcpy(armies, tiles + ARMY_BANK, sizeof(W2DArmy) * (size_t)total);
    armies[army].position.x = x;
    armies[army].position.y = y;
    player.state = state;
    player.finder.table.tile_classes = (const int8_t *)(state + TILE_CLASSES);
    session.player = &player;
    session.map.tiles = (uint8_t *)tiles;
    session.map.armies = armies;
    session.map.army_count = total;
    w2d_itemQueryScratch(state, army, count, list, names);
    w2d_dropHeroItems(&session, army);
}

static int bind_side(const uint8_t *battle, const uint8_t *state, uint16_t army_segment, int team, W2DCombatSide *side,
                     W2DArmy **records, int16_t *ids, W2DArmy *armies)
{
    int limit = team ? W2D_MAX_DEFENDERS : W2D_MAX_ATTACKERS;
    uint32_t special = team ? DEF_SPECIAL : ATT_SPECIAL, alive = team ? DEF_ALIVE : ATT_ALIVE;
    uint32_t types = team ? DEF_TYPES : ATT_TYPES, far = team ? DEF_ARMY : ATT_ARMY;
    side->count = (int8_t)battle[team ? DEF_COUNT : ATT_COUNT];
    for (int i = 0; i < limit; ++i) {
        int16_t id = w2d_armyIndexFromFar(state, word16(battle, far + 4u * (uint32_t)i),
                                          word16(battle, far + 4u * (uint32_t)i + 2), army_segment);
        side->alive[i] = (int8_t)battle[alive + (uint32_t)i];
        side->types[i] = (int8_t)battle[types + (uint32_t)i];
        if (id < 0 || id >= ARMIES)
            return i >= side->count;
        records[i] = armies + id;
        ids[i] = id;
        if (battle[special + (uint32_t)i])
            armies[id].flags |= 0x1000;
    }
    return 1;
}

/* 2.2.4 8360:1c18: no arguments; the battle is in the data segment globals listed above. Each unit's precomputed
   special-loss byte (ds:0x8354/0x835c) stands for the live roster's test (field tile class 2 or 3 and army flag
   0x1000): the roster gets tile class 2 and each flagged unit's army copy gets flag 0x1000. unit_flags is byte 4 of
   the 6-byte unit attribute records (ds:0x8164 = 0x8160 + 4). The original queries each hero of the losing side's
   items (9095:00cf, operation 2), so those scratch writes are reproduced in its order. The loss-table sends
   (1762:1e3a) are silent with the network byte clear, so send is NULL. Every battle and roster field the live
   function reads is set on each call. */
void w2d_recordBattleCasualtiesBlocks(uint8_t *state, const uint8_t *battle, const uint8_t *attributes,
                                      uint8_t *count, uint8_t *list, uint8_t *names, uint16_t army_segment)
{
    static W2DArmy blank[ARMIES]; /* never written: the zeroed starting state */
    static W2DArmy armies[ARMIES];
    static W2DBattle fight;
    static W2DFieldRoster roster;
    uint8_t unit_flags[29];
    int16_t ids[2][W2D_MAX_DEFENDERS];
    memcpy(armies, blank, sizeof armies);
    if (!bind_side(battle, state, army_segment, 0, &fight.attackers, roster.attackers, ids[0], armies) ||
        !bind_side(battle, state, army_segment, 1, &fight.defenders, roster.defenders, ids[1], armies))
        return;
    for (int t = 0; t < 29; ++t)
        unit_flags[t] = attributes[6 * t];
    roster.attacker_side = (int8_t)battle[ATT_SIDE];
    fight.defender_side = (int8_t)battle[DEF_SIDE];
    roster.tile_class = 2;
    int defender_survived = 0;
    for (int i = 0; i < fight.defenders.count; ++i)
        defender_survived |= fight.defenders.alive[i] != 0;
    const W2DCombatSide *losers = defender_survived ? &fight.attackers : &fight.defenders;
    const int16_t *loser_ids = ids[defender_survived ? 0 : 1];
    for (int i = 0; i < losers->count; ++i)
        if (losers->types[i] == 28)
            w2d_itemQueryScratch(state, loser_ids[i], count, list, names);
    w2d_recordBattleCasualties(state, armies, &fight, &roster, unit_flags, NULL, NULL);
}
