#include "pilot_ab3.h"

#include "pilot_a.h"
#include "pilot_r.h"

/* The display of the original (dialogs, text, music) is reached through these; the checker's inputs keep
   the sides computer-controlled, so they are never entered there. */
W2C_CALLEE_HOOK(void, w2c_showMedalAwardab3, (uint8_t *army, int16_t strengthRaised))
W2C_CALLEE_HOOK(void, w2c_prepareHumanAttackUiab3, (void))
W2C_CALLEE_HOOK(void, w2c_attackHumanLandBlocksab3, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_showWarMessageab3, (int16_t defender))

static int regularUnit(const uint8_t *army, const uint8_t *traits)
{
    return army[4] != 0x1c && traits[(int16_t)(int8_t)army[4] * 6] == 0;
}

/* 1.02 1b62:0005 (add_army_strength) as proven in pilot_z.c: strength +8 plus the amount, at most 9 signed. */
static void addStrength(uint8_t *army, int8_t amount)
{
    army[8] = (uint8_t)(army[8] + (uint8_t)amount);
    if ((int8_t)army[8] > 9)
        army[8] = 9;
}

static uint8_t *armyAt(const uint8_t *group, int16_t slot, uint8_t *armies)
{
    return armies + (uint16_t)(w3Word(group, (uint16_t)(slot * 4)) - 0x8880);
}

/* 1.02 67cc:2274 (auto_ui_medal_effect, called with 1 after a won battle): counts the regular units of the
   fighting group (8 far pointers at ds:0x5e3e; type not 0x1c and traits byte +0 clear) and whether any is
   embarked (flag 0x1000 of word +0xc); counts the decorated regulars of the current side (type not 0x1c, traits
   clear, experience byte +10 above 0). The roll needed is 40 minus 5 per decorated, at least 12. A medal needs
   one of: both rosters at least 2 strong, or before turn 20 a defender roster of 1 or more whose first unit
   has strength 4 or more. With nothing embarked, a regular unit, a selected hero (dword ds:0x5e5e) and a
   100-roll below the threshold, one regular unit chosen by a second roll gains experience (below 4) and
   strength (add_army_strength 1, or movement +6 once strength is 15 or more); a human side is shown it. */
void w2c_checkRegularMedalsBlock(W2cRandom *r, int16_t won, const uint8_t *group, const uint8_t *traits,
                                 const uint8_t *armyCount, const uint8_t *side, const uint8_t *battle,
                                 const uint8_t *sideTypes, uint8_t *armies)
{
    int16_t regular = 0, decorated = 0, embarked = 0;
    for (int16_t i = 0; i < 8; i++) {
        if (w3Word(group, (uint16_t)(i * 4)) == 0 && w3Word(group, (uint16_t)(i * 4 + 2)) == 0)
            continue;
        const uint8_t *army = armyAt(group, i, armies);
        if (regularUnit(army, traits))
            regular++;
        if (w3Word(army, 0xc) & 0x1000)
            embarked = 1;
    }
    for (int16_t i = w3SWord(armyCount, 0); i > 0;) {
        const uint8_t *army = armies + (uint16_t)(--i * 0x16);
        if ((int8_t)army[5] == w3SWord(side, 0) && regularUnit(army, traits) && (int8_t)army[10] > 0)
            decorated++;
    }
    int16_t threshold = (int16_t)(0x28 - decorated * 5);
    if (threshold < 0xc)
        threshold = 0xc;
    int16_t eligible = (int8_t)battle[0xca] >= 2 && (int8_t)battle[0xcb] >= 2;
    if (W2C_CALL(w2c_gameTurnNumberBlocks)() < 0x14 && !eligible && (int8_t)battle[0xcb] >= 1 &&
        (int8_t)battle[0xaa] >= 4)
        eligible = 1;
    if (embarked || won != 1 || !eligible || regular <= 0 || W2C_ROLL(r, 1, 100, 0) >= threshold ||
        (w3Word(group, 0x20) == 0 && w3Word(group, 0x22) == 0))
        return;
    int16_t chosen = W2C_ROLL(r, 1, regular, -1);
    uint8_t *target = 0;
    int16_t seen = 0;
    for (int16_t i = 0; i < 8; i++) {
        if (w3Word(group, (uint16_t)(i * 4)) == 0 && w3Word(group, (uint16_t)(i * 4 + 2)) == 0)
            continue;
        uint8_t *army = armyAt(group, i, armies);
        if (!regularUnit(army, traits) || seen++ != chosen)
            continue;
        target = army;
        break;
    }
    if (target == 0 || (int8_t)target[10] >= 4)
        return;
    target[10]++;
    int16_t raised = (int8_t)target[8] < 0xf;
    if (raised)
        addStrength(target, 1);
    else
        target[6]++;
    if (w3SWord(sideTypes, (uint16_t)((int8_t)battle[0] * 2)) == 0)
        W2C_CALL(w2c_showMedalAwardab3)(target, raised);
}

/* 1.02 67cc:20a8 (auto_ui_diplomacy_events, an attack on a city of another side): the defender is the owner
   nibble of the tile word's high byte at the encounter (y word ds:0x415c, x word ds:0x415e); 15 ends it. The
   attacker's diplomacy byte for the defender (ds 3c04:0x153b + side*8 + defender) adds to the side's score
   (3c04:0x10e3, by side): 100 plus a 1d100 roll at peace (low bits 0), 10 plus 1d15 at 1, nothing at 2 or 3. Both
   directions are then set to war (bits 0-1 = 2, bits 2-3 = 2). A human turn starts the attack on the tile (the
   original's own display and attack routines), a computer turn shows a message when the flag word 3c04:0x159
   is set; the battle history gets a priority 8 event whose name is the string at address 0:0 (the original passes a
   null far pointer: addressZero is that memory; a game build may pass an empty string). */
void w2c_declareCityWarBlock(W2cRandom *r, const uint8_t *encounter, const uint8_t *map, const uint8_t *side,
                             const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *visible,
                             uint8_t *score, uint8_t *history, const uint8_t *addressZero)
{
    uint8_t *diplomacy = history + 0x158;
    int16_t me = w3SWord(side, 0);
    int16_t defender = map[(uint16_t)(w3SWord(encounter, 0) * 0xe0 + w3SWord(encounter, 2) * 2 + 1)] & 0xf;
    if (defender == 0xf)
        return;
    int16_t bonus;
    int16_t relation = diplomacy[me * 8 + defender] & 3;
    if (relation == 0) {
        bonus = (int16_t)(W2C_ROLL(r, 1, 100, 0) + 100);
        w3Put(score, (uint16_t)(me * 2), (int16_t)(w3SWord(score, (uint16_t)(me * 2)) + bonus));
    } else if (relation == 1) {
        bonus = (int16_t)(W2C_ROLL(r, 1, 15, 0) + 10);
        w3Put(score, (uint16_t)(me * 2), (int16_t)(w3SWord(score, (uint16_t)(me * 2)) + bonus));
    }
    diplomacy[me * 8 + defender] = (uint8_t)((diplomacy[me * 8 + defender] & 0xfc) | 2);
    diplomacy[defender * 8 + me] = (uint8_t)((diplomacy[defender * 8 + me] & 0xfc) | 2);
    diplomacy[me * 8 + defender] = (uint8_t)((diplomacy[me * 8 + defender] & 0xf3) | 8);
    diplomacy[defender * 8 + me] = (uint8_t)((diplomacy[defender * 8 + me] & 0xf3) | 8);
    if (!w2c_isComputerTurn(side, sideTypes, humanOverride)) {
        W2C_CALL(w2c_prepareHumanAttackUiab3)();
        W2C_CALL(w2c_attackHumanLandBlocksab3)(w3SWord(encounter, 2), w3SWord(encounter, 0));
    }
    if (w2c_isComputerTurn(side, sideTypes, humanOverride) && w3SWord(visible, 0) != 0)
        W2C_CALL(w2c_showWarMessageab3)(defender);
    w2c_recordBattleHistoryBlock(me, 8, me, defender, addressZero, history);
}
