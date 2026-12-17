#include "dlane22_e.h"

/* The handlers of the hero list dialog of Deluxe 2.2.4 (dialog 0x12, opened by 8ece:0000 w2d_openHerolst). */

enum { DIALOG = 0x12, BUTTON_CLOSE = 1, BUTTON_UP = 0, CURSOR_POINTER = 1 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_BUTTON = 9, KEY_CAPTURE = 0xf1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

/* 2.2.4 8ece:03f8: the close button up. */
void w2d_herolstLegal(void)
{
    W2D_CALL(w2d_l22_e_setButton)(BUTTON_CLOSE, BUTTON_UP);
    W2D_CALL(w2d_l22_e_refresh)();
}

/* 2.2.4 8ece:040e: the capture key and the close button. Always 0. */
int16_t w2d_herolstEvent(const int16_t *event)
{
    const int16_t message = event[EVENT_MESSAGE];
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l22_e_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (message == BUTTON_CLOSE)
            W2D_CALL(w2d_l22_e_closeDialog)();
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 8ece:0451. */
void w2d_herolstCursor(void)
{
    W2D_CALL(w2d_l22_e_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 8ece:045e: the shadow once opened, a view notice on phase 16 (jump table at 8ece:048a). */
void w2d_herolstPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l22_e_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l22_e_notifyView)();
}

/* 2.2.4 8ece:04aa: the draw handler is empty. */
void w2d_herolstDraw(void)
{
}
