#include "pilot_ab3.h"
#include <string.h>
#include "combat.h"
#include "image_bridge_g2.h"
#include "image_bridge_g3.h"
#include "image_bridge_g4.h"

#include "pilot_a.h"
#include "pilot_r.h"

/* The display of the original (dialogs, text, music) is reached through these; the checker's inputs keep
   the sides computer-controlled, so they are never entered there. */
W2C_CALLEE_HOOK(void, w2c_showMedalAwardab3, (uint8_t *army, int16_t strengthRaised))
W2C_CALLEE_HOOK(void, w2c_prepareHumanAttackUiab3, (void))
W2C_CALLEE_HOOK(void, w2c_attackHumanLandBlocksab3, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_showWarMessageab3, (int16_t defender))

/* 1.02 67cc:2274 (auto_ui_medal_effect). The live caller runs it only after a won battle, as the original's caller
   passes won = 1. group is the 8 far army pointers at ds:0x5e3e and the selected hero's at +0x20; battle the
   record at ds:0x41fa (counts +0xca/+0xcb, the first defender's strength +0xaa); turn the word at 3c04:0x135. */
static W2cSelectedArmy *armyAt(W2cBridge *b, const uint8_t *group, uint16_t at)
{
    if (w2c_bridgeWord(group, at) == 0 && w2c_bridgeWord(group, at + 2u) == 0)
        return NULL;
    return &b->armies[(uint16_t)(w2c_bridgeWord(group, at) - 0x8880) / W2C_BRIDGE_ARMY];
}

void w2c_checkRegularMedalsBlock(W2cRandom *r, const uint8_t *group, const uint8_t *traits, const uint8_t *armyCount,
                                 const uint8_t *side, const uint8_t *battle, const uint8_t *turn, uint8_t *armies)
{
    static W2cBattle fight;
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_g4Turn(b, NULL);
    int16_t count = w2c_bridgeWord(armyCount, 0);
    t->computer->random = r;
    w2c_bridgeArmiesIn(b, count, armies);
    w2c_g3TraitsIn(b, traits);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    t->round = (uint16_t)w2c_bridgeWord(turn, 0);
    for (uint16_t i = 0; i < 8; ++i) {
        W2cSelectedArmy *a = armyAt(b, group, (uint16_t)(i * 4));
        if (a)
            b->selection.armies[b->world.group_count++] = a;
    }
    t->selected_hero = armyAt(b, group, 0x20);
    memset(&fight, 0, sizeof(fight));
    fight.attacker_count = (int8_t)battle[0xca];
    fight.defender_count = (int8_t)battle[0xcb];
    fight.defenders[0].strength = (int8_t)battle[0xaa];
    w2c_checkRegularMedals(t, &fight);
    w2c_bridgeArmiesOut(b, count, armies);
}

/* 1.02 67cc:20a8 (auto_ui_diplomacy_events). encounter is y, x at ds:0x415c; map the tile words at 2e1d:0; score
   the 8 words at 3c04:0x10e3; history the 8 event records at 3c04:0x13e3 and the relation bytes after them. */
void w2c_declareCityWarBlock(W2cRandom *r, const uint8_t *encounter, const uint8_t *map, const uint8_t *side,
                             uint8_t *score, uint8_t *history)
{
    static W2cHeroBattleRecords heroes;
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *t = w2c_g4Turn(b, NULL);
    t->computer->random = r;
    t->computer->combat->heroes = &heroes;
    memset(&heroes, 0, sizeof(heroes));
    memcpy(heroes.history, history, sizeof(heroes.history));
    memcpy(b->diplomacy, history + sizeof(heroes.history), sizeof(b->diplomacy));
    w2c_bridgeWords8(t->diplomacy_score, score);
    w2c_g2TilesIn(b, map, 2);
    b->world.encounter.y = w2c_bridgeWord(encounter, 0);
    b->world.encounter.x = w2c_bridgeWord(encounter, 2);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_declareCityWar(t);
    memcpy(history, heroes.history, sizeof(heroes.history));
    memcpy(history + sizeof(heroes.history), b->diplomacy, sizeof(b->diplomacy));
    w2c_bridgePutWords8(score, t->diplomacy_score);
}
