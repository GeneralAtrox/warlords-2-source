#include "dlane23_d.h"

/* The list chooser of Deluxe 2.2.4 (segment 98ae, dialog 0x2a): a list box of names with okay and cancel. The
   caller gives a title, a far routine that is told the chosen row (-1 for none) and a far routine that hands out
   the rows one at a time, each with a flag that marks the row to select first. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x444c, offset)

enum { DIALOG = 0x2a, LIST = 1, TITLE = 1, CURSOR_POINTER = 1, NOTHING_CHOSEN = -1 };
enum { BUTTON_OKAY = 1, BUTTON_CANCEL = 2, BUTTON_UP = 0 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_MESSAGE_HIGH = 2, EVENT_LINE = 3 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_SELECT = 16, EVENT_DOUBLE = 17, KEY_CAPTURE = 0xf1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { ROW_FLAG = 0x21, SHOWN_ROWS = 10, ROWS_ABOVE = 5 };

/* 2.2.4 98ae:0000: keeps the title and the routine told the choice, opens the dialog and fills its list. */
void w2d_openListChooser(uint16_t chosenOffset, uint16_t chosenSegment, uint16_t rowsOffset, uint16_t rowsSegment,
    const uint8_t *title, uint8_t *heading, uint16_t *chosen)
{
    W2D_CALL(w2d_l23_d_strcpy)(heading, title);
    chosen[0] = chosenOffset;
    chosen[1] = chosenSegment;
    W2D_CALL(w2d_l23_d_openDialog)(DIALOG, HANDLER(0x43), HANDLER(0x48), HANDLER(0x34), HANDLER(0x39),
        HANDLER(0x3e));
    W2D_CALL(w2d_l23_d_setStrv)(TITLE, title);
    W2D_CALL(w2d_l23_d_fillList)(rowsOffset, rowsSegment);
    W2D_CALL(w2d_l23_d_notifyView)();
}

/* 2.2.4 98ae:006a: every row the row routine gives into the list box; the last flagged row is selected and, in a
   long list, scrolled to about the middle. The row routine is the hook bound to the caller's far routine. */
void w2d_fillListChooser(int16_t *selected, uint8_t *frame)
{
    int16_t count = 0;
    W2D_CALL(w2d_l23_d_resetList)(LIST);
    *selected = 0;
    while ((uint8_t)W2D_CALL(w2d_l23_d_nextRow)(frame, frame + ROW_FLAG) != 0) {
        W2D_CALL(w2d_l23_d_addListQuiet)(LIST, frame);
        if (frame[ROW_FLAG] != 0)
            *selected = count;
        ++count;
    }
    W2D_CALL(w2d_l23_d_addList)(LIST, 0);
    W2D_CALL(w2d_l23_d_selectList)(LIST, *selected);
    if (count > SHOWN_ROWS) {
        int16_t top = (int16_t)(*selected - ROWS_ABOVE);
        if (top < 0)
            top = 0;
        if (top >= count - SHOWN_ROWS)
            top = (int16_t)(count - SHOWN_ROWS);
        W2D_CALL(w2d_l23_d_listTop)(LIST, top);
    }
}

/* 2.2.4 98ae:0114: the routine at ds:0x8d30 is told the selected row. */
void w2d_listChooserChoose(const int16_t *selected)
{
    W2D_CALL(w2d_l23_d_chosen)(*selected);
}

/* 2.2.4 98ae:0122: the routine at ds:0x8d30 is told nothing was chosen. */
void w2d_listChooserCancel(void)
{
    W2D_CALL(w2d_l23_d_chosen)(NOTHING_CHOSEN);
}

/* 2.2.4 98ae:012e: okay and cancel up. */
void w2d_listChooserLegal(void)
{
    W2D_CALL(w2d_l23_d_setButton)(BUTTON_OKAY, BUTTON_UP);
    W2D_CALL(w2d_l23_d_setButton)(BUTTON_CANCEL, BUTTON_UP);
    W2D_CALL(w2d_l23_d_refresh)();
}

/* 2.2.4 98ae:0150: the capture key (its message read as a dword), okay, cancel, a selected line and a
   double-clicked line. Always 0. */
int16_t w2d_listChooserEvent(const int16_t *event, int16_t *selected)
{
    const int16_t message = event[EVENT_MESSAGE];
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE && event[EVENT_MESSAGE_HIGH] == 0)
            W2D_CALL(w2d_l23_d_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (message == BUTTON_OKAY) {
            W2D_CALL(w2d_l23_d_closeDialog)();
            W2D_CALL(w2d_l23_d_choose)();
        } else if (message == BUTTON_CANCEL) {
            W2D_CALL(w2d_l23_d_closeDialog)();
            W2D_CALL(w2d_l23_d_cancel)();
        }
        break;
    case EVENT_SELECT:
        *selected = event[EVENT_LINE];
        break;
    case EVENT_DOUBLE:
        *selected = event[EVENT_LINE];
        W2D_CALL(w2d_l23_d_closeDialog)();
        W2D_CALL(w2d_l23_d_choose)();
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 98ae:020f. */
void w2d_listChooserCursor(void)
{
    W2D_CALL(w2d_l23_d_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 98ae:021c: the shadow once opened, a view notice on phase 16 (jump table at 98ae:0248). */
void w2d_listChooserPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l23_d_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l23_d_notifyView)();
}

/* 2.2.4 98ae:0268: the draw handler is empty. */
void w2d_listChooserDraw(void)
{
}
