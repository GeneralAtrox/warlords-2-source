#include "dlane18_d.h"

/* The handlers of the hero level dialog (0x1d) that 2.2.4 9056:0000 opens when a hero is promoted. */

enum { DIALOG = 0x1d, AREA = 1, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, KEY_CAPTURE = 0xf1 };
enum { EVENT_PAD_DOWN = 11, EVENT_PAD_UP = 12, EVENT_PAD_MOVE = 13 };

/* 2.2.4 9056:031b: the whole dialog is one area. */
void w2d_heroLevelLegal(void)
{
    W2D_CALL(w2d_l18d_enableArea)(AREA);
    W2D_CALL(w2d_l18d_refresh)();
}

/* 2.2.4 9056:032d: any other key, or event types 11..13, answer 1; the capture key captures and answers 0, as
   every other event does. */
int16_t w2d_heroLevelEvent(const int16_t *event)
{
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] != KEY_CAPTURE)
            return 1;
        W2D_CALL(w2d_l18d_screenCapture)();
        return 0;
    case EVENT_PAD_DOWN:
    case EVENT_PAD_UP:
    case EVENT_PAD_MOVE:
        return 1;
    default:
        return 0;
    }
}

/* 2.2.4 9056:037d. */
void w2d_heroLevelCursor(void)
{
    W2D_CALL(w2d_l18d_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 9056:038a: the shadow once opened, a view notice on phase 16 (a 16-entry jump table at 9056:03b6). */
void w2d_heroLevelPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l18d_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l18d_notifyView)();
}

/* 2.2.4 9056:03d6: the draw handler is empty. */
void w2d_heroLevelDraw(void)
{
}
