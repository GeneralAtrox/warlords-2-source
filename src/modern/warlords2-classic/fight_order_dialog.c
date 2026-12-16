#include "combat_dialogs.h"

/* Fighting Order dialog, WARLORD2.EXE 1.02 overlay 6a89 (War3/Ftorder.cpp is the later
 * version: ftorderLegal, ftorderEvent, defaultFightOrder). Each order handler ends as
 * the original's does: the dialog's drawing 6a89:0e4a(1), then 6a89:1067. */

enum {
    BUTTON_OK = 0x1a9, BUTTON_CANCEL = 0x1aa, BUTTON_DEFAULT = 0x1ab, BUTTON_EARLIER = 0x1ac,
    BUTTON_LATER = 0x1ad, BUTTON_RANK = 0x1ae, LOOK_NORMAL = 1, LOOK_GREY = 2
};

int w2c_fightingOrderFind(const uint8_t *order, int rank)
{
    int i = 0;
    while (i < W2C_FIGHT_TYPES && (int8_t)order[i] != rank)
        ++i;
    return i;
}

static void swap_ranks(uint8_t *order, int first, int second)
{
    int a = w2c_fightingOrderFind(order, first), b = w2c_fightingOrderFind(order, second);
    if (a == W2C_FIGHT_TYPES || b == W2C_FIGHT_TYPES)
        return; /* never in play: the order is a permutation of 0..28 */
    uint8_t rank = order[a];
    order[a] = order[b];
    order[b] = rank;
}

static void look(const W2cButtonOps *buttons, int id, int value)
{
    buttons->look(buttons->context, id, value);
}

void w2c_setFightingOrderLooks(int16_t selected, const W2cButtonOps *buttons)
{
    look(buttons, BUTTON_OK, LOOK_NORMAL);
    look(buttons, BUTTON_DEFAULT, LOOK_NORMAL);
    look(buttons, BUTTON_CANCEL, LOOK_NORMAL);
    look(buttons, BUTTON_EARLIER, selected <= 0 ? LOOK_GREY : LOOK_NORMAL);
    look(buttons, BUTTON_LATER, selected < 0 || selected == W2C_FIGHT_LAST_SHOWN ? LOOK_GREY : LOOK_NORMAL);
    for (int i = 0; i < W2C_FIGHT_SHOWN; ++i)
        look(buttons, BUTTON_RANK + i, LOOK_NORMAL);
}

static void redraw(int16_t selected, const W2cDialogOps *ui)
{
    ui->draw(ui->context, 1);
    w2c_setFightingOrderLooks(selected, ui->buttons);
}

void w2c_moveFightingOrderSlotEarlier(uint8_t *order, int16_t *selected, const W2cDialogOps *ui)
{
    swap_ranks(order, *selected, (int16_t)(*selected - 1));
    *selected = (int16_t)(*selected - 1);
    redraw(*selected, ui);
}

void w2c_moveFightingOrderSlotLater(uint8_t *order, int16_t *selected, const W2cDialogOps *ui)
{
    swap_ranks(order, *selected, (int16_t)(*selected + 1));
    *selected = (int16_t)(*selected + 1);
    redraw(*selected, ui);
}

void w2c_selectOrSwapFightingOrderSlot(uint8_t *order, int16_t *selected, int16_t rank, const W2cDialogOps *ui)
{
    if (*selected != rank && *selected < 0) {
        *selected = rank;
    } else {
        if (*selected != rank)
            swap_ranks(order, *selected, rank);
        *selected = -1;
    }
    redraw(*selected, ui);
}

void w2c_resetDefaultFightingOrder(uint8_t *order, const uint8_t *defaults, int16_t *selected,
                                   const W2cDialogOps *ui)
{
    for (int i = 0; i < W2C_FIGHT_TYPES; ++i)
        order[i] = defaults[i];
    *selected = -1;
    redraw(*selected, ui);
}
