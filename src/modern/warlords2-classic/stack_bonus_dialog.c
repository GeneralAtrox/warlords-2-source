#include "combat_dialogs.h"

/* The stack's combat bonus list, WARLORD2.EXE 1.02 overlay 89e0 (War3/Popbon.cpp's
 * popbonEvent and popbonLegal are the later version). Each scroll ends as the
 * original's does: the list's drawing 89e0:1fd2(1), then 89e0:1f51. Sums are 16-bit,
 * as in the original. */

enum {
    BUTTON_CLOSE = 0x1ea, BUTTON_LINE_UP = 0x1eb, BUTTON_LINE_DOWN = 0x1ec, BUTTON_PAGE_UP = 0x1ed,
    BUTTON_PAGE_DOWN = 0x1ee, LOOK_NORMAL = 1, LOOK_GREY = 2
};

void w2c_setStackBonusDialogLooks(int16_t top, const W2cButtonOps *buttons)
{
    int up = top < 1 ? LOOK_GREY : LOOK_NORMAL;
    int down = (int16_t)(top + W2C_BONUS_PAGE) < W2C_BONUS_LINES ? LOOK_NORMAL : LOOK_GREY;
    buttons->look(buttons->context, BUTTON_CLOSE, LOOK_NORMAL);
    buttons->look(buttons->context, BUTTON_LINE_UP, up);
    buttons->look(buttons->context, BUTTON_PAGE_UP, up);
    buttons->look(buttons->context, BUTTON_LINE_DOWN, down);
    buttons->look(buttons->context, BUTTON_PAGE_DOWN, down);
}

static void redraw(int16_t top, const W2cDialogOps *ui)
{
    ui->draw(ui->context, 1);
    w2c_setStackBonusDialogLooks(top, ui->buttons);
}

void w2c_scrollStackBonusLineUp(int16_t *top, const W2cDialogOps *ui)
{
    *top = (int16_t)(*top - 1);
    redraw(*top, ui);
}

void w2c_scrollStackBonusLineDown(int16_t *top, const W2cDialogOps *ui)
{
    *top = (int16_t)(*top + 1);
    redraw(*top, ui);
}

void w2c_scrollStackBonusPageUp(int16_t *top, const W2cDialogOps *ui)
{
    *top = *top < W2C_BONUS_PAGE ? 0 : (int16_t)(*top - W2C_BONUS_PAGE);
    redraw(*top, ui);
}

void w2c_scrollStackBonusPageDown(int16_t *top, const W2cDialogOps *ui)
{
    int16_t next = (int16_t)(*top + W2C_BONUS_PAGE);
    *top = next < 0x16 ? next : W2C_BONUS_LAST_TOP;
    redraw(*top, ui);
}
