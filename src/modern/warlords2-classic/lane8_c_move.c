#include "lane8_c_move.h"

#include "map_anim_cursor.h"

W2C_CALLEE_HOOK(void, w2c_l8cCentreOnSelected, (void))
W2C_CALLEE_HOOK(void, w2c_l8cStepSelectedGroup, (int16_t direction))
W2C_CALLEE_HOOK(uint32_t, w2c_l8cNextComputerArmy, (void))
W2C_CALLEE_HOOK(void, w2c_l8cSelectArmyGroup, (uint32_t army))
W2C_CALLEE_HOOK(void, w2c_l8cChord, (void))
W2C_CALLEE_HOOK(void, w2c_l8cDing, (void))
W2C_CALLEE_HOOK(void, w2c_l8cDrawStackInfoPanel, (void))
W2C_CALLEE_HOOK(void, w2c_l8cRefreshCommandButtons, (void))
W2C_CALLEE_HOOK(void, w2c_l8cDrawTactical, (void))
W2C_CALLEE_HOOK(int16_t, w2c_l8cMoveStep, (int16_t *x, int16_t *y, int16_t direction))
W2C_CALLEE_HOOK(void, w2c_l8cSideProduction, (void))
W2C_CALLEE_HOOK(void, w2c_l8cCountCities, (void))
W2C_CALLEE_HOOK(void, w2c_l8cRecalcIncome, (void))
W2C_CALLEE_HOOK(void, w2c_l8cComputeUpkeep, (void))
W2C_CALLEE_HOOK(void, w2c_l8cClearSingleGroups, (void))
W2C_CALLEE_HOOK(void, w2c_l8cResetMovement, (void))
W2C_CALLEE_HOOK(void, w2c_l8cApplyIncome, (void))
W2C_CALLEE_HOOK(void, w2c_l8cResetOrderFlags, (void))

void w2c_calcMinimumGroupMoves(uint8_t *minMoves, const uint8_t *armies, const uint8_t *list, const uint8_t *flags,
                               int16_t count)
{
    w2c_l8cPut16(minMoves, 0, 100);
    for (int16_t i = 0; i < count; ++i) {
        int16_t moves;

        if (w2c_l8cGet16(flags, 2u * (uint16_t)i) == 0)
            continue;
        moves = (int8_t)armies[(uint16_t)(w2c_l8cGet16(list, 4u * (uint16_t)i) - 0x8880) + 7];
        if (moves < (int16_t)w2c_l8cGet16(minMoves, 0))
            w2c_l8cPut16(minMoves, 0, (uint16_t)moves);
    }
}

void w2c_handleKeypadDirectionMove(int16_t key)
{
    /* The jump table at 1c8c:01eb, for '1' to '9' ('5' is handled before it). */
    static const int8_t direction[9] = {5, 4, 3, 6, 0, 2, 7, 0, 1};
    int16_t index = (int16_t)((int8_t)key - 0x31);

    if ((int8_t)key == '5') {
        W2C_CALL(w2c_l8cCentreOnSelected)();
        return;
    }
    if ((uint16_t)index < 9)
        W2C_CALL(w2c_l8cStepSelectedGroup)(direction[index]);
}

int16_t w2c_selectFirstAvailableSideArmy(uint8_t *anim, uint8_t *leader)
{
    uint32_t army;

    w2c_clearMapSelectionBeacon(anim);
    w2c_stopMapCursorAnim(anim);
    army = W2C_CALL(w2c_l8cNextComputerArmy)();
    if (army == 0) {
        w2c_l8cPut16(leader, 0, 0);
        w2c_l8cPut16(leader, 2, 0);
        W2C_CALL(w2c_l8cChord)();
    } else {
        W2C_CALL(w2c_l8cSelectArmyGroup)(army);
        W2C_CALL(w2c_l8cDing)();
    }
    W2C_CALL(w2c_l8cDrawStackInfoPanel)();
    W2C_CALL(w2c_l8cRefreshCommandButtons)();
    return 1;
}

void w2c_runSideStartOfTurnRules(void)
{
    W2C_CALL(w2c_l8cSideProduction)();
    W2C_CALL(w2c_l8cCountCities)();
    W2C_CALL(w2c_l8cRecalcIncome)();
    W2C_CALL(w2c_l8cComputeUpkeep)();
    W2C_CALL(w2c_l8cClearSingleGroups)();
    W2C_CALL(w2c_l8cResetMovement)();
    W2C_CALL(w2c_l8cApplyIncome)();
    W2C_CALL(w2c_l8cResetOrderFlags)();
}

void w2c_andTrackIt(const uint8_t *mv, const uint8_t *path, uint16_t pathBase, uint8_t *view, uint8_t *anim)
{
    int16_t x = (int16_t)w2c_l8cGet16(mv, 0);
    int16_t y = (int16_t)w2c_l8cGet16(mv, 2);
    const uint8_t *step = path + (uint16_t)(w2c_l8cGet16(mv, 0xc) - pathBase);

    do {
        W2cCursorAnim cursor = {0};

        w2c_l8cPut16(view, 0, (uint16_t)x);
        w2c_l8cPut16(view, 2, (uint16_t)y);
        W2C_CALL(w2c_l8cDrawTactical)();
        w2c_startMapCursorAnim(&cursor, x, y, 1, 0xf);
        w2c_l8cPut16(anim, W2C_L8C_ANIM_KIND, (uint16_t)cursor.kind);
        w2c_l8cPut16(anim, W2C_L8C_ANIM_FRAME, (uint16_t)cursor.frame);
        w2c_l8cPut16(anim, W2C_L8C_ANIM_X, (uint16_t)cursor.x);
        w2c_l8cPut16(anim, W2C_L8C_ANIM_Y, (uint16_t)cursor.y);
        w2c_runMapCursorAnimCycle(anim);
        if (*step == 0xff)
            return;
    } while (W2C_CALL(w2c_l8cMoveStep)(&x, &y, *step++) != 0);
}
