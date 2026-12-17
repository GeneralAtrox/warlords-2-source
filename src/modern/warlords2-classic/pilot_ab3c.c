#include "economy.h"
#include "search.h"
#include "pilot_ab3.h"

#include "pilot_r.h"

W2C_CALLEE_HOOK(void, w2c_addHeroExperienceBlocksab3, (uint8_t *army, int16_t points))
W2C_CALLEE_HOOK(void, w2c_setCityTilesBlocksab3, (uint8_t *city, int16_t owner))
W2C_CALLEE_HOOK(int16_t, w2c_revealSearchStepBlocksab3, (int16_t side, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_refreshMapTileBlocksab3, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_pathBuildCostGridBlocksab3, (int16_t side, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_refreshMapOwnersBlocksab3, (void))
W2C_CALLEE_HOOK(void, w2c_computeUpkeepBlocksab3, (void))
W2C_CALLEE_HOOK(void, w2c_recalcIncomeBlocksab3, (void))
W2C_CALLEE_HOOK(void, w2c_dropDeadHeroItemsBlocksab3c, (uint8_t *army, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_recordBattleLossesBlocksab3c, (void))
W2C_CALLEE_HOOK(void, w2c_showPlunderab3, (int16_t gold))

enum {
    B_CITY = 0, B_Y = 4, B_X = 0xc, B_TILE = 0x15, B_FLAGS = 0x16, B_A = 0x1d, B_D = 0x1e, B_ALIVE_A = 0x47,
    B_ALIVE_D = 0x4f, B_TYPE_A = 0x6f, B_TYPE_D = 0x77, B_CNT_A = 0xe7, B_CNT_D = 0xe8, B_PTR_A = 0xe9, B_PTR_D = 0x109,
    G_COUNT = 0x14, G_PTRS = 0x54, G_HERO = 0x74, G_LEADER = 0x78
};

/* 1.02 1b62:03be (mark_army_slot_unused), as proven in pilot_z.c. */
static void releaseArmy(uint8_t *army)
{
    army[4] = 0xff;
    army[5] = 0xff;
    w3Put(army, 0, -1);
    w3Put(army, 2, -1);
    army[0xe] &= 0x80;
    army[0xf] &= 1;
    army[0x10] = 0xff;
    army[7] = 0;
}

static uint8_t *armyOf(const uint8_t *table, uint16_t at, uint8_t *armies)
{
    return armies + (uint16_t)(w3Word(table, at) - 0x8880);
}

/* The history event for a hero's death: the name is the hero's slot of the name table at 3c04:0x223 (20 bytes). */
static void heroDied(uint8_t *battle, uint16_t at, int16_t side, int16_t x, int16_t y, uint8_t *armies,
                     const uint8_t *heroNames, uint8_t *history, uint8_t *heroActive, const uint8_t *tiles,
                     const uint8_t *classes, const uint8_t *curSide, uint8_t *itemCount, uint8_t *itemIds,
                     uint8_t *items, uint8_t *cities)
{
    uint8_t *hero = armyOf(battle, at, armies);
    w2c_recordBattleHistoryBlock(side, 1, W2C_CALL(w2c_cityAtTileBlocks)(x, y), 0,
                                 heroNames + (uint16_t)((int8_t)hero[10] * 0x14), history);
    (void)heroActive; (void)tiles; (void)classes; (void)curSide; (void)itemCount; (void)itemIds; (void)items;
    (void)cities;
    W2C_CALL(w2c_dropDeadHeroItemsBlocksab3c)(hero, x, y);
}

/* 1.02 67cc:0a6b (after_battle(won, x, y), the aftermath of a fight on tile (x, y)): losses are counted
   (1aff); a won fight against a city with at least 8 units and 4 defenders is a history event (5) named for
   the selected hero or the default text; the survivors of the attackers become the group (8 far pointers at
   ds:0x5e3e, leader ds:0x5e62); each dead hero gets a history event (1) and drops its items; each dead unit is
   released; each surviving attacker hero gains 2 experience on a city tile (class 0xa) else 1, each surviving
   defender hero 1 (tested through the attacker type array at the same index, as the original does). City
   counts, upkeep and income are recalculated. A lost fight (won 0) gives the tile back to the defender and
   returns 1. A won one gives it to the attacker (revealed, redrawn), clears the 0x20 flag of the encounter tile
   when flag bit 5 of 0x41f3 is set, and on a city tile moves part of the defender's gold to the attacker
   (half of its share per city, never below 0, only against sides below 8; shown to a human attacker),
   transfers the city (owner, previous owner, its four tiles, the roads and vectors of cities aimed at it, the
   armies of the old owner waiting to arrive there), recalculates again and returns 0x21; else it returns 1. */
int16_t w2c_applyBattleOutcomeBlock(int16_t edition, int16_t won, int16_t x, int16_t y, uint8_t *battle, uint8_t *group, uint8_t *map,
                                    uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                    const uint8_t *sideTypes, const uint8_t *classes, uint8_t *sides,
                                    const uint8_t *heroNames, const uint8_t *defaultName, uint8_t *history,
                                    uint8_t *losses, const uint8_t *traits, uint8_t *itemCount, uint8_t *itemIds,
                                    uint8_t *items, uint8_t *cities, uint8_t *heroActive)
{
    int16_t a = (int8_t)battle[B_A], d = (int8_t)battle[B_D];
    int16_t countA = (int8_t)battle[B_CNT_A], countD = (int8_t)battle[B_CNT_D];
    (void)losses;
    (void)traits;
    W2C_CALL(w2c_recordBattleLossesBlocksab3c)();
    int16_t city = W2C_CALL(w2c_cityAtTileBlocks)(x, y);
    if (city >= 0 && countA + countD >= 8 && countD >= 4 && won == 1) {
        if (w3Word(group, G_HERO) != 0 || w3Word(group, G_HERO + 2) != 0) {
            const uint8_t *hero = armyOf(group, G_HERO, armies);
            w2c_recordBattleHistoryBlock(a, 5, -1, W2C_CALL(w2c_cityAtTileBlocks)(x, y),
                                         heroNames + (uint16_t)((int8_t)hero[10] * 0x14), history);
        } else {
            w2c_recordBattleHistoryBlock(a, 5, a, W2C_CALL(w2c_cityAtTileBlocks)(x, y), defaultName, history);
        }
    }
    w3Put(group, G_COUNT, 0);
    for (int16_t i = 7; i >= 0; i--) {
        w3Put(group, (uint16_t)(G_PTRS + i * 4), 0);
        w3Put(group, (uint16_t)(G_PTRS + i * 4 + 2), 0);
    }
    for (int16_t i = 0; i < countA; i++) {
        if (battle[B_ALIVE_A + i] == 0)
            continue;
        int16_t n = w3SWord(group, G_COUNT);
        w3Put(group, (uint16_t)(G_PTRS + n * 4), (int16_t)w3Word(battle, (uint16_t)(B_PTR_A + i * 4)));
        w3Put(group, (uint16_t)(G_PTRS + n * 4 + 2), (int16_t)w3Word(battle, (uint16_t)(B_PTR_A + i * 4 + 2)));
        w3Put(group, G_COUNT, (int16_t)(n + 1));
    }
    w3Put(group, G_LEADER, (int16_t)w3Word(group, G_PTRS));
    w3Put(group, G_LEADER + 2, (int16_t)w3Word(group, G_PTRS + 2));
    int onCity = classes[battle[B_TILE]] == 0xa;
    for (int16_t i = 0; i < countA; i++) {
        uint16_t at = (uint16_t)(B_PTR_A + i * 4);
        if (battle[B_ALIVE_A + i] == 0) {
            if (battle[B_TYPE_A + i] == 0x1c)
                heroDied(battle, at, a, x, y, armies, heroNames, history, heroActive, map, classes, side, itemCount,
                         itemIds, items, cities);
            releaseArmy(armyOf(battle, at, armies));
        } else if (battle[B_TYPE_A + i] == 0x1c) {
            W2C_CALL(w2c_addHeroExperienceBlocksab3)(armyOf(battle, at, armies), onCity ? 2 : 1);
        }
    }
    for (int16_t i = 0; i < countD; i++) {
        uint16_t at = (uint16_t)(B_PTR_D + i * 4);
        if (battle[B_ALIVE_D + i] == 0) {
            if (battle[B_TYPE_D + i] == 0x1c)
                heroDied(battle, at, d, x, y, armies, heroNames, history, heroActive, map, classes, side, itemCount,
                         itemIds, items, cities);
            releaseArmy(armyOf(battle, at, armies));
        } else if (battle[B_TYPE_A + i] == 0x1c) {
            W2C_CALL(w2c_addHeroExperienceBlocksab3)(armyOf(battle, at, armies), 1);
        }
    }
    W2C_CALL(w2c_countCitiesOwnedBlocks)();
    W2C_CALL(w2c_computeUpkeepBlocksab3)();
    W2C_CALL(w2c_recalcIncomeBlocksab3)();
    uint16_t tile = (uint16_t)(w3SWord(battle, B_Y) * 0xe0 + w3SWord(battle, B_X) * 2 + 1);
    if (won == 0) {
        map[tile] = (uint8_t)((map[tile] & 0xf0) | (battle[B_D] & 0xf));
        W2C_CALL(w2c_refreshMapOwnersBlocksab3)();
        return 1;
    }
    map[tile] = (uint8_t)((map[tile] & 0xf0) | (battle[B_A] & 0xf));
    W2C_CALL(w2c_revealSearchStepBlocksab3)(w3SWord(side, 0), w3SWord(battle, B_X), w3SWord(battle, B_Y));
    W2C_CALL(w2c_refreshMapTileBlocksab3)(w3SWord(battle, B_X), w3SWord(battle, B_Y), 1);
    if ((battle[B_FLAGS] >> 5) & 1)
        map[(uint16_t)(y * 0xe0 + x * 2 + 1)] &= 0xdf;
    if (!onCity)
        return 1;
    int16_t share;
    if (battle[B_D] == 0xf) {
        share = 0;
    } else {
        int16_t gold = w3SWord(sides, (uint16_t)(d * 0x14));
        int16_t owned = w3SWord(group, (uint16_t)(d * 2));
        share = owned < 2 ? gold : (int16_t)(gold / owned);
    }
    share = share / 2 < 0 ? 0 : (int16_t)(share / 2);
    if (w3SWord(sideTypes, (uint16_t)(a * 2)) == 0 && share > 0)
        W2C_CALL(w2c_showPlunderab3)(share);
    if ((int8_t)battle[B_D] < 8) {
        w3Put(sides, (uint16_t)(a * 0x14), w2c_awardGold(edition, w3SWord(sides, (uint16_t)(a * 0x14)), share));
        int16_t left = (int16_t)(w3SWord(sides, (uint16_t)(d * 0x14)) - share * 2);
        w3Put(sides, (uint16_t)(d * 0x14), edition == W2C_CLASSIC_111 && left < 0 ? 0 : left);
    }
    uint8_t *taken = cities + (uint16_t)(w3Word(battle, B_CITY) - 0x157b);
    if (taken[0x15] != 0xf)
        taken[0x2f] = taken[0x2f] == (uint16_t)w3SWord(side, 0) ? 0xf : taken[0x15];
    taken[0x30] = 0;
    taken[0x15] = battle[B_A];
    taken[0x2d] = 0;
    for (int16_t i = 3; i >= 0; i--) {
        int16_t ty = w3SWord(battle, (uint16_t)(B_Y + i * 2)), tx = w3SWord(battle, (uint16_t)(B_X + i * 2));
        map[(uint16_t)(ty * 0xe0 + tx * 2 + 1)] &= 0xef;
        W2C_CALL(w2c_setCityTilesBlocksab3)(taken, a);
        uint16_t cell = (uint16_t)(ty * 0xe0 + tx * 2 + 1);
        map[cell] = (uint8_t)((map[cell] & 0xf0) | (battle[B_A] & 0xf));
        W2C_CALL(w2c_revealSearchStepBlocksab3)(w3SWord(side, 0), tx, ty);
        W2C_CALL(w2c_refreshMapTileBlocksab3)(tx, ty, 1);
    }
    W2C_CALL(w2c_pathBuildCostGridBlocksab3)(w3SWord(side, 0), 1);
    w3Put(taken, 0x31, 0);
    int16_t index = W2C_CALL(w2c_cityAtTileBlocks)(w3SWord(taken, 0), w3SWord(taken, 2));
    for (int16_t i = w3SWord(armyCount, 0); i > 0;) {
        uint8_t *army = armies + (uint16_t)(--i * 0x16);
        if (army[5] == battle[B_D] && w3SWord(army, 0) == -1 && (army[0xe] & 0xf) == 1 && ((army[0xf] >> 1) & 0x7f) == index)
            releaseArmy(army);
    }
    for (int16_t i = 0; w3SWord(cities, 0) > i; i++) {
        uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        if (w3SWord(c, 0x31) != 0 && w3SWord(c, 0x33) == w3SWord(taken, 0) && w3SWord(c, 0x35) == w3SWord(taken, 2)) {
            w3Put(c, 0x33, 0);
            w3Put(c, 0x31, 0);
            c[0x2d] = 0;
            w3Put(c, 0x35, 0);
            c[0x2c] = 0xff;
        }
    }
    W2C_CALL(w2c_countCitiesOwnedBlocks)();
    W2C_CALL(w2c_computeUpkeepBlocksab3)();
    W2C_CALL(w2c_recalcIncomeBlocksab3)();
    return 0x21;
}
