#include "lane8_c_turn.h"

W2C_CALLEE_HOOK(void, w2c_l8cApplyDiplomacyOffers, (void))
W2C_CALLEE_HOOK(void, w2c_l8cLoadSideExploration, (void))
W2C_CALLEE_HOOK(void, w2c_l8cFillVisibilityGaps, (void))
W2C_CALLEE_HOOK(void, w2c_l8cRebuildFog, (int16_t side))
W2C_CALLEE_HOOK(void, w2c_l8cDrawStrategicMap, (int16_t a, int16_t b, int16_t c, int16_t d))
W2C_CALLEE_HOOK(void, w2c_l8cDrawArmyPanel, (void))
W2C_CALLEE_HOOK(void, w2c_l8cFortifyStationary, (void))
W2C_CALLEE_HOOK(void, w2c_l8cDrawTurnStrip, (int16_t a, int16_t b))
W2C_CALLEE_HOOK(void, w2c_l8cCentreViewAt, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8cMouseHide, (void))
W2C_CALLEE_HOOK(void, w2c_l8cMouseShow, (void))
W2C_CALLEE_HOOK(void, w2c_l8cDialogOpen, (int16_t dialog))
W2C_CALLEE_HOOK(void, w2c_l8cDialogClose, (void))
W2C_CALLEE_HOOK(void, w2c_l8cSetFont, (int16_t a, int16_t b, int16_t c, int16_t d))
W2C_CALLEE_HOOK(void, w2c_l8cTextCentred, (int16_t x, int16_t y, const uint8_t *text))
W2C_CALLEE_HOOK(int16_t, w2c_l8cGameTurn, (void))
W2C_CALLEE_HOOK(void, w2c_l8cFormatTurn, (uint8_t *text, const uint8_t *format, int16_t turn))
W2C_CALLEE_HOOK(void, w2c_l8cPlayTurnSound, (void))
W2C_CALLEE_HOOK(void, w2c_l8cFlushKeys, (void))
W2C_CALLEE_HOOK(void, w2c_l8cWaitForClick, (void))
W2C_CALLEE_HOOK(void, w2c_l8cSampleWait, (void))
W2C_CALLEE_HOOK(void, w2c_l8cMemoryTrim, (void))
W2C_CALLEE_HOOK(void, w2c_l8cSinkUnsupported, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_l8cCheckQuest, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e))
W2C_CALLEE_HOOK(void, w2c_l8cPlayAdvisorSpeech, (int16_t cue))
W2C_CALLEE_HOOK(void, w2c_l8cHumanProduction, (int16_t flag))

enum { HUMAN = 0xd0, CURRENT = 0x110, FOG = 0x124, ALIVE = 0x137, MOVED = 0x147, TURN = 0x159, VIEW_X = 0x189,
       VIEW_Y = 0x18b, SIDES = 8, SIDE_RECORD = 0x14 };

static int16_t word(const uint8_t *block, unsigned at)
{
    return (int16_t)w2c_l8cGet16(block, at);
}

static void centre_on_side(const uint8_t *sides, int16_t side)
{
    W2C_CALL(w2c_l8cCentreViewAt)(word(sides, VIEW_X + (uint16_t)(side * SIDE_RECORD)),
                                  word(sides, VIEW_Y + (uint16_t)(side * SIDE_RECORD)));
}

void w2c_runSideTurnAnnouncementsAndUi(int16_t side, uint8_t *sides, uint8_t *w166a, uint8_t *w16a6,
                                       uint8_t *w3254, uint8_t *w325e, const uint8_t *format, uint8_t *anim)
{
    uint8_t text[0x32] = {0};
    int16_t whole_map = 1;
    int16_t humans = 0;

    w2c_l8cPut16(w3254, 0, 0);
    if (word(w16a6, 0) != 0) {
        w2c_l8cPut16(w16a6, 0, 0);
        for (unsigned i = 0; i < SIDES; ++i)
            if (word(sides, ALIVE + 2 * i) != 0)
                w2c_l8cPut16(sides, MOVED + 2 * i, 1);
    }
    for (unsigned i = 0; i < SIDES; ++i)
        if (word(sides, ALIVE + 2 * i) != 0 && word(sides, HUMAN + 2 * i) == 0)
            ++humans;
    if (humans > 1 && word(sides, FOG) != 0)
        whole_map = 0;
    w2c_l8cPut16(sides, TURN, 1);
    W2C_CALL(w2c_l8cApplyDiplomacyOffers)();
    W2C_CALL(w2c_l8cLoadSideExploration)();
    W2C_CALL(w2c_l8cCountCities)();
    W2C_CALL(w2c_l8cRecalcIncome)();
    W2C_CALL(w2c_l8cComputeUpkeep)();
    if (word(sides, FOG) != 0)
        W2C_CALL(w2c_l8cFillVisibilityGaps)();
    if (word(sides, FOG) != 0)
        W2C_CALL(w2c_l8cRebuildFog)(side);
    w2c_l8cPut16(w325e, 0, (uint16_t)side);
    if (whole_map)
        W2C_CALL(w2c_l8cDrawStrategicMap)(1, 1, 0, 0);
    W2C_CALL(w2c_l8cDrawArmyPanel)();
    W2C_CALL(w2c_l8cClearSingleGroups)();
    W2C_CALL(w2c_l8cResetMovement)();
    W2C_CALL(w2c_l8cFortifyStationary)();
    W2C_CALL(w2c_l8cApplyIncome)();
    W2C_CALL(w2c_l8cResetOrderFlags)();
    w2c_clearMapSelectionBeacon(anim);
    W2C_CALL(w2c_l8cDrawTurnStrip)(0, 0);
    if (whole_map) {
        centre_on_side(sides, side);
        W2C_CALL(w2c_l8cDrawStackInfoPanel)();
    }
    W2C_CALL(w2c_l8cMouseHide)();
    W2C_CALL(w2c_l8cDialogOpen)(6);
    W2C_CALL(w2c_l8cSetFont)(1, 0xf, 0, 3);
    W2C_CALL(w2c_l8cTextCentred)(0x140, 0x55, sides + (uint16_t)(word(sides, CURRENT) * SIDE_RECORD));
    W2C_CALL(w2c_l8cFormatTurn)(text, format, W2C_CALL(w2c_l8cGameTurn)());
    W2C_CALL(w2c_l8cTextCentred)(0x140, 0x82, text);
    W2C_CALL(w2c_l8cPlayTurnSound)();
    W2C_CALL(w2c_l8cFlushKeys)();
    W2C_CALL(w2c_l8cMouseShow)();
    w2c_l8cPut16(w166a, 0, 1);
    W2C_CALL(w2c_l8cWaitForClick)();
    w2c_l8cPut16(w166a, 0, 0);
    W2C_CALL(w2c_l8cMouseHide)();
    W2C_CALL(w2c_l8cDialogClose)();
    W2C_CALL(w2c_l8cSampleWait)();
    W2C_CALL(w2c_l8cMemoryTrim)();
    if (!whole_map) {
        W2C_CALL(w2c_l8cDrawStrategicMap)(1, 1, 0, 0);
        centre_on_side(sides, side);
    }
    W2C_CALL(w2c_l8cDrawTactical)();
    W2C_CALL(w2c_l8cMouseShow)();
    W2C_CALL(w2c_l8cSinkUnsupported)(-1, -1);
    W2C_CALL(w2c_l8cCheckQuest)(-1, 0, 0, 0, 0);
    W2C_CALL(w2c_l8cPlayAdvisorSpeech)(5);
    W2C_CALL(w2c_l8cHumanProduction)(0);
}
