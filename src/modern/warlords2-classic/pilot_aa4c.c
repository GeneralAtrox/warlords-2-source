#include "pilot_aa4.h"
#include "image_bridge.h"
#include <string.h>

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

/* 1.02 59bf:0d7b (ai_init_player_settings): runs the live w2c_applyComputerCard for `side` with difficulty `mode`
   (0, 1 or 2) on the AI record. The word at 3c04:0x137 + 2 * side says the side is loaded and 0xd0 + 2 * side is
   its level; when both ask for it the side's card file is read (7715:006a, original) into `card` and the live
   code takes it from there (the buffer ends zero, as the original's stack buffer does). */
void w2c_applyComputerCardBlock(W2cRandom *r, int16_t mode, int16_t side, uint8_t *ai, const uint8_t *loaded,
                                const uint8_t *levels, uint8_t *grades, uint8_t *card)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int reads = word16(loaded, (uint16_t)(side * 2)) != 0 && word16(levels, (uint16_t)(side * 2)) == 1;
    g->ai.random = r;
    w2c_bridgeAiPlayerIn(g, side, ai);
    memcpy(g->grades, grades, 120);
    w2c_bridgeWordsIn(g->b->turn.active, loaded, 8);
    w2c_bridgeWordsIn(g->b->turn.levels, levels, 8);
    if (reads) {
        W2C_CALL(w2c_loadComputerCardBlocksaa4)(side, card);
        memcpy(g->ai.card[side], card, W2C_CARD_BYTES);
    }
    w2c_applyComputerCard(&g->b->turn, side, mode);
    w2c_bridgeAiPlayerOut(g, side, ai);
    memcpy(grades, g->grades, 120);
    if (reads)
        memset(card, 0, 0x68);
}
