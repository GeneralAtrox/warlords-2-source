#include "lane5_calls.h"

/* 89e0:0000 */
void w2c_openGroupPanelThunk(void)
{
    W2C_CALL(w2c_l5OpenGroup)();
}

/* 8065:0ec9 */
void w2c_commandNextArmyGroup(void)
{
    W2C_CALL(w2c_l5Next)();
    W2C_CALL(w2c_l5Buttons)();
}

/* 8065:0ef4 */
void w2c_commandDefendGroup(void)
{
    W2C_CALL(w2c_l5Defend)();
    W2C_CALL(w2c_l5Buttons)();
}

/* 8065:0f26 */
void w2c_commandDeselectGroup(void)
{
    W2C_CALL(w2c_l5Deselect)(1, 1, 1);
    W2C_CALL(w2c_l5Buttons)();
}

/* 8065:0ed7 */
void w2c_commandSkipOrNextGroup(const uint8_t *leader)
{
    if (l4_long(leader, 0))
        W2C_CALL(w2c_l5Skip)();
    else
        W2C_CALL(w2c_l5Next)();
    W2C_CALL(w2c_l5Buttons)();
}

/* 8065:0f02 */
void w2c_commandCenterOnSelected(const uint8_t *leader, const uint8_t *army)
{
    if (l4_long(leader, 0) == 0) return;
    W2C_CALL(w2c_l5Center)(l4_word(army, 0), l4_word(army, 2));
    W2C_CALL(w2c_l5Buttons)();
}

/* 8065:011f */
void w2c_restoreGameScreenControls(int16_t tactical, int16_t strategic, int16_t panel,
    uint8_t *menu, uint8_t *active)
{
    l4_put(active, 0, 1);
    l4_put(menu, 0, 0);
    W2C_CALL(w2c_l4UseScreen)(0);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l5Buttons)();
    if (tactical) W2C_CALL(w2c_l4DrawTactical)();
    if (strategic) W2C_CALL(w2c_l4DrawMap)(1, 1, 0, 0);
    if (panel) W2C_CALL(w2c_l5PanelDraw)();
    W2C_CALL(w2c_l4MouseShow)();
}
