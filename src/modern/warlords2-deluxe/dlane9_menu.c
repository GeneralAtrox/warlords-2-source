#include "dlane9_local.h"

#define MENU_HANDLER(offset) L9_FAR(0x43da, offset)
enum { DIALOG_INTERRUPT = 0x2d };

/* Asks what to do after a shift, control or alt key stopped the computer players. */
int16_t w2d_openInterrupt(void)
{
    W2D_CALL(w2d_l9_openDialog)(DIALOG_INTERRUPT, MENU_HANDLER(0x34), MENU_HANDLER(0x39), MENU_HANDLER(0x25),
        MENU_HANDLER(0x2a), MENU_HANDLER(0x2f));
    W2D_CALL(w2d_l9_notifyView)();
    const int16_t answer = W2D_CALL(w2d_l9_eventPump)();
    W2D_CALL(w2d_l9_closeDialog)();
    return answer;
}

void w2d_interruptLegal(void)
{
    for (int16_t button = 1; button <= 3; button++)
        W2D_CALL(w2d_l9_setButton)(button, BUTTON_UP);
    W2D_CALL(w2d_l9_refresh)();
}

int16_t w2d_interruptEvent(const int16_t *event)
{
    if (event[EVENT_TYPE] == EVENT_KEY) {
        if (event[EVENT_MESSAGE] == KEY_CAPTURE) W2D_CALL(w2d_l9_screenCapture)();
    } else if (event[EVENT_TYPE] == EVENT_BUTTON) {
        switch (l9_long(event, EVENT_MESSAGE)) {
        case 1: return W2D_INTERRUPT_PLAYERS;
        case 2: return W2D_INTERRUPT_TELL;
        case 3: return W2D_INTERRUPT_CONTINUE;
        }
    }
    return 0;
}

void w2d_interruptCursor(void)
{
    W2D_CALL(w2d_l9_setCursor)(CURSOR_POINTER);
}

void w2d_interruptPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED) W2D_CALL(w2d_l9_dropShadow)(DIALOG_INTERRUPT);
}

void w2d_interruptDraw(void)
{
}

enum { HELP_RECORD = 0x68, HELP_DIALOG = 0, HELP_CONTROL = 2, HELP_TITLE = 4, HELP_TEXT = 0x36 };
enum { HELP_FILE = 0x1caa, HELP_MISSING = 0x1cbc, HELP_REINSTALL = 0x1cd0 }; /* texts in the data segment */

/* Looks a dialog's control up in WARLORD2.HLP, one record at a time, and shows its title and text at x, y. */
void w2d_openHelp(int16_t dialog, int16_t control, int16_t x, int16_t y, uint8_t *count, uint8_t *record)
{
    const int16_t file = W2D_CALL(w2d_l9_openFile)(L9_DATA(HELP_FILE), 0x8001);
    if (file < 0) {
        W2D_CALL(w2d_l9_popup)(x, y, 0);
        W2D_CALL(w2d_l9_popupNotice)(L9_DATA(HELP_MISSING), L9_DATA(HELP_REINSTALL));
        return;
    }
    W2D_CALL(w2d_l9_readFile)(file, count, 2);
    int found, read = 0;
    do {
        W2D_CALL(w2d_l9_readFile)(file, record, HELP_RECORD);
        found = l9_word(record, HELP_DIALOG) == dialog && l9_word(record, HELP_CONTROL) == control;
        read++;
    } while (!found && read < l9_word(count, 0));
    W2D_CALL(w2d_l9_closeFile)(file);
    if (found) {
        W2D_CALL(w2d_l9_popup)(x, y, 0);
        W2D_CALL(w2d_l9_popupLines)(record + HELP_TITLE, record + HELP_TEXT);
    }
}

/* Whether map square x, y is in view; view is its top, left, bottom and right squares. */
uint8_t w2d_isSquareInView(int16_t x, int16_t y, const int16_t *view)
{
    return view[1] <= x && x <= view[3] && view[0] <= y && y <= view[2];
}
