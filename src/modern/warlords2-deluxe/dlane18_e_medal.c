#include "dlane18_e.h"

/* The medal dialog of Deluxe 2.2.4 (overlay segment 96b4), W3 0.10b War3/Medal.cpp. 96b4:0000 opens it as dialog
   0x1b with these handlers (thunks 4437:0034 prePost, 0039 draw, 0025 event, 002a legal, 002f cursor). */

enum { DIALOG = 0x1b, DONE_AREA = 1, CURSOR_POINTER = 1 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_PAD_DOWN = 11, EVENT_PAD_MOVE = 13, KEY_CAPTURE = 0xf1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

/* 2.2.4 96b4:04b2, W3 medalLegal: the done area, then a refresh. */
void w2d_medalLegal(void)
{
    W2D_CALL(w2d_l18e_enableArea)(DONE_AREA);
    W2D_CALL(w2d_l18e_refresh)();
}

/* 2.2.4 96b4:04c4, W3 medalEvent: the capture key saves the screen. Event types 5 to 13 go through a jump table at
   96b4:0502: a key other than capture and the pad events (11 to 13) answer 1, everything else 0. */
int16_t w2d_medalEvent(const int16_t *event)
{
    const int16_t type = event[EVENT_TYPE];
    if (type == EVENT_KEY) {
        if (event[EVENT_MESSAGE] != KEY_CAPTURE)
            return 1;
        W2D_CALL(w2d_l18e_screenCapture)();
        return 0;
    }
    return type >= EVENT_PAD_DOWN && type <= EVENT_PAD_MOVE;
}

/* 2.2.4 96b4:0514, W3 medalCursor: the pointer cursor. */
void w2d_medalCursor(void)
{
    W2D_CALL(w2d_l18e_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 96b4:0521, W3 medalPrePost: the shadow once opened and a view notice when on top again, through a 16-entry
   jump table at 96b4:054d (the bytes Ghidra decodes as code). */
void w2d_medalPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l18e_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l18e_notifyView)();
}

/* 2.2.4 96b4:056d, W3 medalDraw: the dialog has nothing to draw; the original is an empty function. */
void w2d_medalDraw(void)
{
}
