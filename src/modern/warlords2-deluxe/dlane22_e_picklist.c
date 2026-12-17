#include "dlane22_e.h"

/* The pick list of Deluxe 2.2.4 (segment 9095, dialog 3): a list box of names with okay and cancel. The caller
   gives a title, the first selection and a far routine that is told the chosen line (-1 for none). */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x4413, offset)

enum { DIALOG = 3, LIST = 1, TITLE = 1, NAME_SIZE = 32, CURSOR_POINTER = 1 };
enum { BUTTON_OKAY = 1, BUTTON_CANCEL = 2, BUTTON_UP = 0, NOTHING_CHOSEN = -1 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_LINE = 3 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_SELECT = 16, EVENT_DOUBLE = 17, KEY_CAPTURE = 0xf1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

/* 2.2.4 9095:0000: keeps the title, the routine and the first selection, opens the dialog and fills its list. */
void w2d_openPickList(uint16_t offset, uint16_t segment, const uint8_t *title, int16_t selection,
    uint8_t *heading, uint16_t *chosen, int16_t *first, int16_t *selected)
{
    W2D_CALL(w2d_l22_e_strcpy)(heading, title);
    *first = selection;
    chosen[0] = offset;
    chosen[1] = segment;
    W2D_CALL(w2d_l22_e_openDialog)(DIALOG, HANDLER(0x48), HANDLER(0x4d), HANDLER(0x39), HANDLER(0x3e),
        HANDLER(0x43));
    W2D_CALL(w2d_l22_e_setStrv)(TITLE, title);
    W2D_CALL(w2d_l22_e_fillList)();
    *selected = selection;
    W2D_CALL(w2d_l22_e_selectList)(LIST, selection);
    W2D_CALL(w2d_l22_e_notifyView)();
}

/* 2.2.4 9095:0079: the names into the list box, then the end mark (0:0) that shows it. */
void w2d_fillPickListBox(const int16_t *count, const uint8_t *names)
{
    W2D_CALL(w2d_l22_e_resetList)(LIST);
    for (int16_t i = 0; i < *count; ++i)
        W2D_CALL(w2d_l22_e_addListQuiet)(LIST, names + NAME_SIZE * i);
    W2D_CALL(w2d_l22_e_addList)(LIST, 0);
}

/* 2.2.4 9095:00b5: the routine at ds:0x87be is told the selection. */
void w2d_pickListChoose(const int16_t *selected)
{
    W2D_CALL(w2d_l22_e_chosen)(*selected);
}

/* 2.2.4 9095:00c3: the routine at ds:0x87be is told nothing was chosen. */
void w2d_pickListCancel(void)
{
    W2D_CALL(w2d_l22_e_chosen)(NOTHING_CHOSEN);
}

/* 2.2.4 9095:04a9: okay and cancel up. */
void w2d_pickListLegal(void)
{
    W2D_CALL(w2d_l22_e_setButton)(BUTTON_OKAY, BUTTON_UP);
    W2D_CALL(w2d_l22_e_setButton)(BUTTON_CANCEL, BUTTON_UP);
    W2D_CALL(w2d_l22_e_refresh)();
}

/* 2.2.4 9095:04cb: the capture key, okay, cancel, a selected line and a double-clicked line. Always 0. */
int16_t w2d_pickListEvent(const int16_t *event, int16_t *selected)
{
    const int16_t message = event[EVENT_MESSAGE];
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l22_e_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (message == BUTTON_OKAY) {
            W2D_CALL(w2d_l22_e_closeDialog)();
            W2D_CALL(w2d_l22_e_choose)();
        } else if (message == BUTTON_CANCEL) {
            W2D_CALL(w2d_l22_e_closeDialog)();
            W2D_CALL(w2d_l22_e_cancel)();
        }
        break;
    case EVENT_SELECT:
        *selected = event[EVENT_LINE];
        break;
    case EVENT_DOUBLE:
        *selected = event[EVENT_LINE];
        W2D_CALL(w2d_l22_e_closeDialog)();
        W2D_CALL(w2d_l22_e_choose)();
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 9095:055a. */
void w2d_pickListCursor(void)
{
    W2D_CALL(w2d_l22_e_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 9095:0567: the shadow once opened, a view notice on phase 16 (jump table at 9095:0593). */
void w2d_pickListPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l22_e_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l22_e_notifyView)();
}

/* 2.2.4 9095:05b3: the draw handler is empty. */
void w2d_pickListDraw(void)
{
}
