#include "signpost_dialog.h"

enum { BUTTON_FIRST = 0x1a5, BUTTONS = 3, LOOK_NORMAL = 1 };

void w2c_setSignpostDialogLooks(const W2cButtonOps *buttons)
{
    for (int i = 0; i < BUTTONS; ++i)
        buttons->look(buttons->context, BUTTON_FIRST + i, LOOK_NORMAL);
}
