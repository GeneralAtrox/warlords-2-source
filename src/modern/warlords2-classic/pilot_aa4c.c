#include "pilot_aa4.h"

W2C_CALLEE_HOOK(void, w2c_loadComputerCardBlocksaa4, (int16_t side, uint8_t *buffer))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)((uint16_t)value >> 8);
}

/* Writes the settings words of a preset: +0x10, +0x12 limits, +0x26..+0x36 policy words (nine, from `policy`). */
static void presetWords(uint8_t *ai, int16_t limitA, int16_t limitB, const int16_t policy[9])
{
    put16(ai, 0x10, limitA);
    put16(ai, 0x12, limitB);
    for (int i = 0; i < 9; ++i)
        put16(ai, (uint16_t)(0x26 + 2 * i), policy[i]);
}

/* 1.02 59bf:0d7b (ai_init_player_settings): gives the side the settings of difficulty preset `mode` (0, 1 or 2;
   other values set none) in the AI block (the far pointer at ds:0x40ee): +0x0a, +0x48, four dice words at
   +0x18/+0x1a/+0x1c/+0x1e (7ecb:02bf rolls, original), the plan count +0x24a, +0x38, +0x10, +0x12, the nine
   words +0x26..+0x36, +0x42 and +0x44. Then, when the side's card was loaded (word 3c04:0x137 + 2 * side) and
   its level (3c04:0xd0 + 2 * side) is 1, the side's card file is read (7715:006a, original) into `card` (0x68
   bytes, which stand for the stack buffer and end zero) and overrides them: the four dice words roll 1 to the
   card words at 85, 89, 87 and 91; plan count (8), +0x38 (101), +0x0c bit 0 (10), +0x48 (43), +0x10 (45),
   +0x12 (47), +0x0a (49), the policy words (69..77, 83, 81, 79, 95), +0x42 (97) and +0x44 (card word 99 times ten
   plus a 1d10 roll); the 29 bytes at card +14 become the side's unit grades (3c04:0x60b + side * 29). */
void w2c_applyComputerCardBlock(W2cRandom *r, int16_t mode, int16_t side, uint8_t *ai, const uint8_t *loaded,
                                const uint8_t *levels, uint8_t *grades, uint8_t *card)
{
    static const int16_t policyEasy[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    static const int16_t policyMiddle[9] = {5, 10, 20, 1, 5, 0, 0, 0, 0};
    static const int16_t policyHard[9] = {5, 10, 20, 5, 50, 0, 0, 0, 50};
    static const uint8_t policyFrom[9] = {69, 71, 73, 75, 77, 83, 81, 79, 95};
    static const uint8_t rollFrom[4] = {85, 89, 87, 91};
    static const uint8_t rollAt[4] = {0x18, 0x1a, 0x1c, 0x1e};

    if (mode == 0) {
        put16(ai, 0x0a, 30);
        put16(ai, 0x48, 1);
        put16(ai, 0x18, W2C_ROLL(r, 1, 4, 0));
        put16(ai, 0x1e, W2C_ROLL(r, 1, 4, 0));
        put16(ai, 0x1a, W2C_ROLL(r, 1, 4, 0));
        put16(ai, 0x24a, 1);
        put16(ai, 0x38, 0);
        presetWords(ai, 3, 3, policyEasy);
        put16(ai, 0x42, 0);
        put16(ai, 0x44, 0x50);
    } else if (mode == 1) {
        put16(ai, 0x0a, 20);
        put16(ai, 0x48, 0);
        put16(ai, 0x18, W2C_ROLL(r, 1, 4, 0));
        put16(ai, 0x1e, W2C_ROLL(r, 1, 4, 0));
        put16(ai, 0x1c, W2C_ROLL(r, 1, 8, 0));
        put16(ai, 0x0c, (int16_t)(word16(ai, 0x0c) | 1));
        put16(ai, 0x38, 0);
        put16(ai, 0x24a, 2);
        presetWords(ai, 6, 0x12, policyMiddle);
        put16(ai, 0x42, 0);
        put16(ai, 0x44, 0x23);
    } else if (mode == 2) {
        put16(ai, 0x0a, 10);
        put16(ai, 0x48, 0);
        put16(ai, 0x18, W2C_ROLL(r, 1, 10, 0));
        put16(ai, 0x1a, W2C_ROLL(r, 1, 8, 0));
        put16(ai, 0x1c, W2C_ROLL(r, 1, 6, 0));
        put16(ai, 0x24a, 4);
        put16(ai, 0x38, 1);
        put16(ai, 0x0c, (int16_t)(word16(ai, 0x0c) | 1));
        presetWords(ai, 7, 0, policyHard);
        put16(ai, 0x42, 1);
        put16(ai, 0x44, 0x23);
    }
    if (word16(loaded, (uint16_t)(side * 2)) == 0 || word16(levels, (uint16_t)(side * 2)) != 1)
        return;
    W2C_CALL(w2c_loadComputerCardBlocksaa4)(side, card);
    for (int i = 0; i < 4; ++i)
        put16(ai, rollAt[i], W2C_ROLL(r, 1, (int16_t)word16(card, rollFrom[i]), 0));
    put16(ai, 0x24a, (int16_t)word16(card, 8));
    put16(ai, 0x38, (int16_t)word16(card, 101));
    if (word16(card, 10) != 0)
        put16(ai, 0x0c, (int16_t)(word16(ai, 0x0c) | 1));
    put16(ai, 0x48, (int16_t)word16(card, 43));
    put16(ai, 0x10, (int16_t)word16(card, 45));
    put16(ai, 0x12, (int16_t)word16(card, 47));
    put16(ai, 0x0a, (int16_t)word16(card, 49));
    for (int i = 0; i < 9; ++i)
        put16(ai, (uint16_t)(0x26 + 2 * i), (int16_t)word16(card, policyFrom[i]));
    put16(ai, 0x42, (int16_t)word16(card, 97));
    put16(ai, 0x44, (int16_t)((int16_t)word16(card, 99) * 10 + W2C_ROLL(r, 1, 10, 0)));
    for (int i = 0; i < 29; ++i)
        grades[(uint16_t)(side * 0x1d + i)] = card[14 + i];
    for (int i = 0; i < 0x68; ++i)
        card[i] = 0;
}
