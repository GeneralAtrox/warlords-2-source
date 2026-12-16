#include "army_stack_dialogs.h"

/* The stack dialog of WARLORD2.EXE 1.02 (89e0:0c9c-1747; War3/stack.c's stackLegal is
 * the later version of 1425). */

enum {
    BUTTON_INFO = 0x14c, BUTTON_OK = 0x14d, BUTTON_UNGROUP = 0x14e, BUTTON_GROUP = 0x14f, BUTTON_ARMY = 0x150,
    BUTTON_ARMY_GROUP = 0x158, ROWS = 8, LOOK_NORMAL = 1, LOOK_GREY = 2
};

void w2c_setStackGroupDialogLooks(int16_t count, const W2cButtonOps *buttons)
{
    int pair = count < 2 ? LOOK_GREY : LOOK_NORMAL;
    int i = 0;
    buttons->look(buttons->context, BUTTON_INFO, LOOK_NORMAL);
    buttons->look(buttons->context, BUTTON_OK, LOOK_NORMAL);
    buttons->look(buttons->context, BUTTON_GROUP, pair);
    buttons->look(buttons->context, BUTTON_UNGROUP, pair);
    for (; i < count; ++i) {
        buttons->look(buttons->context, BUTTON_ARMY + i, LOOK_NORMAL);
        buttons->look(buttons->context, BUTTON_ARMY_GROUP + i, LOOK_NORMAL);
    }
    for (i = count; i < ROWS; ++i) {
        buttons->look(buttons->context, BUTTON_ARMY + i, LOOK_GREY);
        buttons->look(buttons->context, BUTTON_ARMY_GROUP + i, LOOK_GREY);
    }
}
