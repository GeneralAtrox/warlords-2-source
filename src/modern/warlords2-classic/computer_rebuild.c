#include "computer_turn_full.h"

#include "in_game_lanes.h"
#include "pilot_aa3.h"
#include "pilot_n.h"

/* Lane 2: the whole computer turn (5db9:0000), its rebuilding phase (5db9:0af2 with 5db9:0bd1), the observed focus
   (623c:170c) and the locked neighbour lookup (5db9:0656). Blocks follow block_hooks.h: `ai` is the block the far
   pointer ds:0x40ee points at (W2cAIPlayer's layout), `cities` the block at 3c04:0x157b (count word, then 0x41-byte
   records), `side` the word at 3c04:0x110, `sides` the 0x14-byte side records at 3c04:0x185 (gold first). */

/* The turn's callees. 5db9:0386, 06d4 and 085f have live turn-model C (computer.c, computer_production.c) and block
   forms in pilot_z4.c / pilot_y7.c; 5db9:0af2 is w2c_aiCityBuildAndUpgradePhase below. */
W2C_CALLEE_HOOK(void, w2c_drawTurnStripL2, (int16_t low, int16_t high))                 /* 8cc6:0952 */
W2C_CALLEE_HOOK(int16_t, w2c_formatTextL2, (uint8_t *out, const uint8_t *format, int16_t value)) /* 1000:4944 */
W2C_CALLEE_HOOK(void, w2c_aiProgressL2, (int16_t percent))                              /* 8065:131b */
W2C_CALLEE_HOOK(void, w2c_aiPrepareCitiesPhaseL2, (void))                               /* 5db9:0386 */
W2C_CALLEE_HOOK(void, w2c_aiDiplomacyPhaseL2, (void))                                   /* 558d:0000 */
W2C_CALLEE_HOOK(void, w2c_aiHeroPhaseL2, (void))                                        /* 6087:0000 */
W2C_CALLEE_HOOK(void, w2c_aiSearchPhaseL2, (void))                                      /* 5ad0:0284 */
W2C_CALLEE_HOOK(void, w2c_aiExplorePhaseL2, (void))                                     /* 5ad0:0458 */
W2C_CALLEE_HOOK(void, w2c_aiAssaultPhaseL2, (void))                                     /* 563e:0000 */
W2C_CALLEE_HOOK(void, w2c_aiMovePhaseL2, (void))                                        /* 5ad0:0000 */
W2C_CALLEE_HOOK(void, w2c_aiRescuePhaseL2, (void))                                      /* 5ad0:0888 */
W2C_CALLEE_HOOK(void, w2c_aiEvaluatePhaseL2, (int16_t side))                            /* 59bf:0000 */
W2C_CALLEE_HOOK(void, w2c_aiCleanCityPhaseL2, (void))                                   /* 5ca7:01f1 */
W2C_CALLEE_HOOK(void, w2c_aiNeutralPhaseL2, (void))                                     /* 57ea:0000 */
W2C_CALLEE_HOOK(void, w2c_aiQuickAttackPhaseL2, (void))                                 /* 5e97:04ba */
W2C_CALLEE_HOOK(void, w2c_aiUpdateHidePhaseL2, (void))                                  /* 59bf:0c1c */
W2C_CALLEE_HOOK(void, w2c_aiAssaultPlanPhaseL2, (void))                                 /* 5f19:0000 */
W2C_CALLEE_HOOK(void, w2c_aiSpecialsPhaseL2, (void))                                    /* 5ad0:10e3 */
W2C_CALLEE_HOOK(void, w2c_aiRebuildPhaseL2, (void))                                     /* 5db9:0af2 */
W2C_CALLEE_HOOK(void, w2c_aiLastRescuePhaseL2, (void))                                  /* 5ad0:0b4d */
W2C_CALLEE_HOOK(void, w2c_aiProductionPhaseL2, (void))                                  /* 5db9:06d4 */
W2C_CALLEE_HOOK(void, w2c_aiVectoringPhaseL2, (void))                                   /* 5db9:085f */
W2C_CALLEE_HOOK(void, w2c_aiMemoryReportL2, (void))                                     /* 1a4c:0348 */
W2C_CALLEE_HOOK(void, w2c_aiScoreDiplomacyL2, (void))                                   /* 484e:1063 */
/* Rebuilding's callees (Lane 2 worker A rebuilds 7087:1128 and 138f; 623c:1ae9 and 7087:1299 have block forms in
   pilot_ab1.c and pilot_ab4.c). */
W2C_CALLEE_HOOK(void, w2c_armyTypeLockL2, (void))                                       /* 7087:1128 */
W2C_CALLEE_HOOK(int16_t, w2c_armyTypeStatsPriceL2,
                (int16_t type, int16_t *a, int16_t *b, int16_t *c, int16_t *price, int16_t *e)) /* 7087:138f */
W2C_CALLEE_HOOK(int16_t, w2c_productionSlotL2, (int16_t city))                          /* 623c:1ae9 */
W2C_CALLEE_HOOK(void, w2c_buyProductionL2, (int16_t city, int16_t slot, int16_t row))   /* 7087:1299 */
/* The focus's front-end callees. */
W2C_CALLEE_HOOK(void, w2c_drawTacticalL2, (void))                                       /* 8611:006c */
W2C_CALLEE_HOOK(void, w2c_setViewRegionL2, (int16_t x, int16_t y, int16_t width, int16_t height)) /* 177b:0020 */
W2C_CALLEE_HOOK(void, w2c_redrawViewL2, (void))                                         /* 177b:005f */
W2C_CALLEE_HOOK(void, w2c_showMessageL2, (const uint8_t *text, int16_t kind, int16_t wait)) /* 5c52:0478 */

static int16_t word16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)((uint16_t)value >> 8);
}

/* 1.02 5db9:0000 (ai_turn). The workspaces are made on first use; the side's diplomacy byte loses its low four bits;
   the turn strip is drawn; the shared block is locked, ds:0x836 set and the side's workspace locked into ds:0x40ee;
   "Begin player %d" goes to ds:0x5c88 (for the empty debug log 5db9:0dc9, whose calls are left out). The phases run
   in order with the progress bar (8065:131b) between them. With no Shift held (0000:0417 bits 0, 1) a human side is
   counted as a computer (type word 1) for the search phase, which runs only with 3c04:0x124 set, as does the hide
   update. At the end ds:0x836 is cleared (the unlocks have no native effect), the diplomacy scores are updated and
   the interrupt key is polled (5db9:045e). */
void w2c_runComputerTurn(const W2cAiTurnBlocks *t)
{
    const W2cAiMemory *m = &t->memory;
    int forced = 0;

    if (word16(m->allocated, 0) == 0)
        w2c_allocSideAiWorkspaces(m, 1);
    t->diplomacy[(uint16_t)(word16(m->currentSide, 0) * 9)] &= 0xf0;
    W2C_CALL(w2c_drawTurnStripL2)(0, 0);
    w2c_allocSharedAiScratch(m);
    put16(m->keepLock, 0, 1);
    *m->ai = *m->side[word16(m->currentSide, 0)];
    W2C_CALL(w2c_formatTextL2)(t->message, t->beginFormat, word16(m->currentSide, 0));
    W2C_CALL(w2c_aiPrepareCitiesPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(10);
    W2C_CALL(w2c_aiDiplomacyPhaseL2)();
    W2C_CALL(w2c_aiHeroPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(15);
    if ((t->keyboard[0] & 3) == 0 && word16(t->sideTypes, (uint16_t)(word16(m->currentSide, 0) * 2)) == 0) {
        put16(t->sideTypes, (uint16_t)(word16(m->currentSide, 0) * 2), 1);
        forced = 1;
    }
    if (word16(t->searchOn, 0) != 0)
        W2C_CALL(w2c_aiSearchPhaseL2)();
    if (forced)
        put16(t->sideTypes, (uint16_t)(word16(m->currentSide, 0) * 2), 0);
    W2C_CALL(w2c_aiProgressL2)(20);
    W2C_CALL(w2c_aiExplorePhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(25);
    W2C_CALL(w2c_aiAssaultPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(30);
    W2C_CALL(w2c_aiMovePhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(40);
    W2C_CALL(w2c_aiRescuePhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(45);
    W2C_CALL(w2c_aiEvaluatePhaseL2)(word16(m->currentSide, 0));
    W2C_CALL(w2c_aiProgressL2)(50);
    W2C_CALL(w2c_aiCleanCityPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(55);
    W2C_CALL(w2c_aiNeutralPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(60);
    W2C_CALL(w2c_aiMovePhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(65);
    W2C_CALL(w2c_aiQuickAttackPhaseL2)();
    if (word16(t->searchOn, 0) != 0)
        W2C_CALL(w2c_aiUpdateHidePhaseL2)();
    W2C_CALL(w2c_aiAssaultPlanPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(70);
    W2C_CALL(w2c_aiSpecialsPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(75);
    W2C_CALL(w2c_aiRebuildPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(80);
    W2C_CALL(w2c_aiLastRescuePhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(85);
    W2C_CALL(w2c_aiProductionPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(90);
    W2C_CALL(w2c_aiVectoringPhaseL2)();
    W2C_CALL(w2c_aiProgressL2)(95);
    W2C_CALL(w2c_aiMemoryReportL2)();
    W2C_CALL(w2c_aiProgressL2)(100);
    put16(m->keepLock, 0, 0);
    W2C_CALL(w2c_aiScoreDiplomacyL2)();
    w2c_pollAiTurnInterruptHotkey(t->keyboard);
}

void w2c_runComputerTurnBlock(uint8_t *allocated, uint8_t *sharedAllocated, uint8_t *keepLock, uint8_t *currentSide,
                              uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4, uint8_t **h5,
                              uint8_t **h6, uint8_t **h7, uint8_t **sharedHandle, uint8_t **shared, uint8_t **ai,
                              uint8_t *diplomacy, uint8_t *sideTypes, const uint8_t *searchOn,
                              const uint8_t *keyboard, uint8_t *message, const uint8_t *beginFormat)
{
    const W2cAiTurnBlocks t = {{allocated, sharedAllocated, keepLock, currentSide, {h0, h1, h2, h3, h4, h5, h6, h7},
                                sharedHandle, shared, ai, NULL},
                               diplomacy, sideTypes, searchOn, keyboard, message, beginFormat};
    w2c_runComputerTurn(&t);
}

/* 1.02 5db9:0af2 (ai_rebuilding): with a budget of the AI's +0xa setting times the city count over 80 (16-bit
   product, at least 5) cities, and either 5 or more already rebuilt (+0xe) or budget times rebuilt at least the
   +2 setting, a side with 500 gold or more picks the army type +0x10 (+0x12 above 2000 gold), finds a city for it
   (5db9:0c83, w2c_aiCityForType) and, still with 500 gold, buys it there (5db9:0bd1). */
void w2c_aiCityBuildAndUpgradePhase(const uint8_t *side, const uint8_t *sides, uint8_t *cities, uint8_t *ai)
{
    int16_t budget = (int16_t)((int16_t)(word16(ai, 0xa) * word16(cities, 0)) / 80);
    uint16_t gold = (uint16_t)(word16(side, 0) * 0x14);
    if (budget < 5)
        budget = 5;
    if (word16(ai, 0xe) < 5 && (int16_t)(budget * word16(ai, 0xe)) < word16(ai, 2))
        return;
    if (word16(sides, gold) < 500)
        return;
    int16_t type = word16(sides, gold) > 2000 ? word16(ai, 0x12) : word16(ai, 0x10);
    int16_t city = w2c_aiCityForType(type, side, cities, ai);
    if (city != -1 && word16(sides, gold) >= 500)
        (void)w2c_aiBuyCityProductionType(type, city, side, sides, cities, ai);
}

/* 1.02 5db9:0bd1 (ai_buy_production_type): with the army-type table locked (7087:1128), buys army type `type` in
   `city` when the side's gold is above its price (the fourth value 7087:138f gives) plus 30: the slot is chosen by
   623c:1ae9, the purchase made by 7087:1299 with the type's row, the AI's purchase count (+0x16) counted, the city's
   production (+0x2d) and its turns (+0x31) cleared and its AI state (+0x56 + city) set to 5. 1 when bought. The
   table's unlock (7087:11e2, mem_unlock) has no native effect. */
int16_t w2c_aiBuyCityProductionType(int16_t type, int16_t city, const uint8_t *side, const uint8_t *sides,
                                    uint8_t *cities, uint8_t *ai)
{
    int16_t a, b, c, price, e, bought = 0;
    uint16_t record = (uint16_t)(2 + (uint16_t)(city * 0x41));

    W2C_CALL(w2c_armyTypeLockL2)();
    int16_t row = W2C_CALL(w2c_armyTypeStatsPriceL2)(type, &a, &b, &c, &price, &e);
    price = (int16_t)(price + 30);
    if (word16(sides, (uint16_t)(word16(side, 0) * 0x14)) > price) {
        bought = 1;
        int16_t slot = W2C_CALL(w2c_productionSlotL2)(city);
        W2C_CALL(w2c_buyProductionL2)(city, slot, row);
        put16(ai, 0x16, (int16_t)(word16(ai, 0x16) + 1));
        cities[(uint16_t)(record + 0x2d)] = 0;
        put16(cities, (uint16_t)(record + 0x31), 0);
        ai[(uint16_t)(0x56 + city)] = 5;
    }
    return bought;
}

/* 1.02 623c:170c: while a human side plays (its type word at 3c04:0xd0 zero) the computer's move at x, y is shown:
   the focus (3c04:0x17d, 0x17f) is set, the tactical map drawn (8611:006c), the view region set to x, y, 1, 15
   (177b:0020) and redrawn (177b:005f), and `text` shown as a message of kind 0 that waits (5c52:0478). */
void w2c_showObservedAiFocus(const uint8_t *text, int16_t x, int16_t y, const uint8_t *side,
                             const uint8_t *sideTypes, uint8_t *focus)
{
    if (word16(sideTypes, (uint16_t)(word16(side, 0) * 2)) != 0)
        return;
    put16(focus, 0, x);
    put16(focus, 2, y);
    W2C_CALL(w2c_drawTacticalL2)();
    W2C_CALL(w2c_setViewRegionL2)(x, y, 1, 15);
    W2C_CALL(w2c_redrawViewL2)();
    W2C_CALL(w2c_showMessageL2)(text, 0, 1);
}

/* 1.02 5db9:0656: locks the shared block (5db9:05e6), then w2c_cityNeighbourListBlock (pilot_aa3b.c): city `city`'s
   six neighbour bytes (and their costs 600 on) copied to `neighbours` and `costs` when given, 1 when one is `key`.
   The unlock (5db9:063d) has no native effect. */
int16_t w2c_cityNeighbourListLockedBlock(int16_t city, uint16_t key, uint8_t *neighbours, uint8_t *costs,
                                         uint8_t *sharedAllocated, uint8_t *keepLock, uint8_t **sharedHandle,
                                         uint8_t **shared)
{
    const W2cAiMemory m = {NULL, sharedAllocated, keepLock, NULL, {NULL}, sharedHandle, shared, NULL, NULL};
    w2c_allocSharedAiScratch(&m);
    return w2c_cityNeighbourListBlock(city, key, neighbours, costs, *shared);
}

#ifndef W2C_COMPARE
/* Game builds: the army-type table callees are Lane 2 worker A's (in_game_lanes.h). */
void w2c_armyTypeLockL2(void)
{
    w2c_lockArmyTypeTable();
}

int16_t w2c_armyTypeStatsPriceL2(int16_t type, int16_t *a, int16_t *b, int16_t *c, int16_t *price, int16_t *e)
{
    return w2c_getArmyTypeStatsAndPrice(type, a, b, c, price, e);
}
#endif
