#include "pilot_ab7.h"

#include <string.h>

W2C_CALLEE_HOOK(void, w2c_turnStep0d39Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_turnStep1558Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_turnStep2200Blocksab7, (int16_t side))
W2C_CALLEE_HOOK(void, w2c_turnStep0000Blocksab7, (uint32_t a, uint32_t b))
W2C_CALLEE_HOOK(void, w2c_formatTurnTitleBlocksab7, (uint8_t *dest, const uint8_t *format, const uint8_t *name))
W2C_CALLEE_HOOK(void, w2c_showTurnTitleBlocksab7, (const uint8_t *text, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_step1291Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_step131bBlocksab7, (int16_t value))
W2C_CALLEE_HOOK(void, w2c_diplomacyApplyBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_step03f9Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_drawTurnStripBlocksab7, (uint32_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_heroOfferCheckBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_heroOfferShowBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_heroCheckPromotionsBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_applyIncomeBlocksab7, (void))
W2C_CALLEE_HOOK(int16_t, w2c_cityProductionTurnBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_step0d85Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_resetMovementBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_fortifyStationaryBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_step0113Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_aiTurnBlocksab7, (int16_t flag))
W2C_CALLEE_HOOK(void, w2c_step0e68Blocksab7, (void))
W2C_CALLEE_HOOK(int16_t, w2c_gameTurnBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_stage1fbdBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_stage1f68Blocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_musicCueBlocksab7, (int16_t cue))
W2C_CALLEE_HOOK(void, w2c_heroEmergesBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_cityDialogShowBlocksab7, (int16_t mode, int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_productionDialogBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_checkQuestBlocksab7, (int16_t kind, int16_t a, int16_t b, int16_t c, int16_t d))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 8cc6:0000 (start_of_turn, FUN_8cc6_0000): the start of `side`'s turn. ds:0x3254 is 1 when exactly one
   side is human (has a city word at 3c04:0x137 and type 0 at 0xd0) in a game with 3c04:0x124 set; 3c04:0x159
   copies the side's word at 0x147, is 1 when no side is human, and 0 for several humans when the side's own word
   is 0. With 0x124 set the turn is "human": 8611:0d39 and 8611:1558 run, and 834b:2200 when nobody is human or
   0x159 is set without 0x3254. 834b:0000 follows on the same condition. The side's name is formatted
   (sprintf) and shown (8065:11d1), then 8065:1291, 8065:131b(5), diplomacy_apply and 828e:03f9. A side whose
   word at ds:0x5dea is below 1 only draws the turn strip and the 8065:131b steps (0x19, 0x32, 0x4b, 0x64);
   otherwise the hero offer, promotions, income, production, movement reset, fortify, quest check and AI turn
   run, the selection (list, leader, ds:0x5e5e) is cleared and 8611:0e68 runs for a human turn. */
void w2c_startOfTurnBlock(int16_t side, const uint8_t *w147, uint8_t *w159, const uint8_t *w137,
                          const uint8_t *sideTypes, const uint8_t *w124, uint8_t *w3254, const uint8_t *w5dea,
                          const uint8_t *format, const uint8_t *names, uint8_t *leader, uint8_t *marked,
                          uint8_t *list)
{
    int16_t humans = 0, noHuman = 1, human = 0, i;
    uint8_t title[80];

    put16(w159, 0, word16(w147, (uint16_t)(2 * side)));
    for (i = 0; i < 8; i++) {
        if (word16(w137, (uint16_t)(2 * i)) != 0 && word16(sideTypes, (uint16_t)(2 * i)) == 0) {
            humans++;
            noHuman = 0;
        }
    }
    put16(w3254, 0, humans == 1 && word16(w124, 0) != 0);
    if (noHuman)
        put16(w159, 0, 1);
    if (humans > 1 && word16(w124, 0) != 0 && word16(w147, (uint16_t)(2 * side)) == 0)
        put16(w159, 0, 0);
    if (word16(w124, 0) != 0) {
        human = 1;
        W2C_CALL(w2c_turnStep0d39Blocksab7)();
        W2C_CALL(w2c_turnStep1558Blocksab7)();
        if (noHuman || (word16(w159, 0) != 0 && word16(w3254, 0) == 0))
            W2C_CALL(w2c_turnStep2200Blocksab7)(side);
    }
    if (noHuman || (word16(w159, 0) != 0 && word16(w3254, 0) == 0))
        W2C_CALL(w2c_turnStep0000Blocksab7)(0x10001, 0);
    W2C_CALL(w2c_formatTurnTitleBlocksab7)(title, format, names + (uint16_t)(side * 0x14));
    W2C_CALL(w2c_showTurnTitleBlocksab7)(title, 0);
    W2C_CALL(w2c_step1291Blocksab7)();
    W2C_CALL(w2c_step131bBlocksab7)(5);
    W2C_CALL(w2c_diplomacyApplyBlocksab7)();
    W2C_CALL(w2c_step03f9Blocksab7)();
    if ((int16_t)word16(w5dea, (uint16_t)(2 * side)) < 1) {
        W2C_CALL(w2c_drawTurnStripBlocksab7)(0);
        W2C_CALL(w2c_step1291Blocksab7)();
        W2C_CALL(w2c_step131bBlocksab7)(0x19);
        W2C_CALL(w2c_step131bBlocksab7)(0x32);
        W2C_CALL(w2c_step131bBlocksab7)(0x4b);
        W2C_CALL(w2c_step131bBlocksab7)(0x64);
        return;
    }
    if (W2C_CALL(w2c_heroOfferCheckBlocksab7)() != 0)
        W2C_CALL(w2c_heroOfferShowBlocksab7)();
    W2C_CALL(w2c_heroCheckPromotionsBlocksab7)();
    W2C_CALL(w2c_applyIncomeBlocksab7)();
    (void)W2C_CALL(w2c_cityProductionTurnBlocksab7)();
    W2C_CALL(w2c_step0d85Blocksab7)();
    W2C_CALL(w2c_resetMovementBlocksab7)();
    W2C_CALL(w2c_fortifyStationaryBlocksab7)();
    W2C_CALL(w2c_step03f9Blocksab7)();
    W2C_CALL(w2c_step0113Blocksab7)();
    W2C_CALL(w2c_checkQuestBlocksab7)(-1, 0, 0, 0, 0);
    W2C_CALL(w2c_aiTurnBlocksab7)(1);
    memset(list, 0, 32);
    memset(leader, 0, 4);
    memset(marked, 0, 4);
    W2C_CALL(w2c_hideStackMarkerBlocksab7)();
    if (human)
        W2C_CALL(w2c_step0e68Blocksab7)();
}

/* 1.02 8cc6:04bd (show_turn_tutorial_events): with turn number t (8065:225b). A pending stage (3c04:0x15b set,
   0x157 clear) runs 8065:1fbd and ends; likewise 0x15d set, 0x15f clear runs 8065:1f68. Stage 0: hero promotions
   and the hero offer; an offer cues music 4 (when 0x15b is clear), shows the hero and ends; no offer cues music 1.
   Stages 0 and 1 on turn 1 show the city dialog (2, the side's x and y at 3c04:0x189 + 0x14 * side) and end.
   Otherwise stages up to 2 run the production dialog when city_production_turn (6f8c:0000) says so, the group
   panel and buttons are redrawn, and on turn 2 with the tutorial on (0x12e) the hint of bit 0x40 shows once. */
void w2c_humanProductionPhaseBlock(int16_t stage, const uint8_t *side, const uint8_t *w15b, const uint8_t *w157,
                                   const uint8_t *w15d, const uint8_t *w15f, const uint8_t *w12e,
                                   uint8_t *bits134, const uint8_t *cityPos)
{
    int16_t turn = W2C_CALL(w2c_gameTurnBlocksab7)();

    if (word16(w15b, 0) != 0 && word16(w157, 0) == 0) {
        W2C_CALL(w2c_stage1fbdBlocksab7)();
        return;
    }
    if (word16(w15d, 0) != 0 && word16(w15f, 0) == 0) {
        W2C_CALL(w2c_stage1f68Blocksab7)();
        return;
    }
    if (stage < 1) {
        W2C_CALL(w2c_heroCheckPromotionsBlocksab7)();
        if (W2C_CALL(w2c_heroOfferCheckBlocksab7)() != 0) {
            if (word16(w15b, 0) == 0)
                W2C_CALL(w2c_musicCueBlocksab7)(4);
            W2C_CALL(w2c_heroEmergesBlocksab7)();
            return;
        }
        if (word16(w15b, 0) == 0)
            W2C_CALL(w2c_musicCueBlocksab7)(1);
    }
    if (stage < 2 && turn == 1) {
        W2C_CALL(w2c_cityDialogShowBlocksab7)(2, (int16_t)word16(cityPos, (uint16_t)(word16(side, 0) * 0x14)),
                                              (int16_t)word16(cityPos, (uint16_t)(word16(side, 0) * 0x14 + 2)));
        return;
    }
    if (stage < 3 && W2C_CALL(w2c_cityProductionTurnBlocksab7)() != 0)
        W2C_CALL(w2c_productionDialogBlocksab7)();
    W2C_CALL(w2c_drawGroupPanelBlocksab7)();
    W2C_CALL(w2c_refreshCommandButtonsBlocksab7)();
    if (word16(w12e, 0) != 0 && turn == 2 && (bits134[0] & 0x40) == 0) {
        bits134[0] |= 0x40;
        W2C_CALL(w2c_showMessageBlocksab7)(W2C_CALL(w2c_getFileStringBlocksab7)(0x70019));
    }
}
