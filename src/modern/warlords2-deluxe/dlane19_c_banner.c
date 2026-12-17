#include "dlane19_c.h"

/* The handlers of the start of turn banner (dialog 7, 'Turn %d') that 2.2.4 b77b:043d opens through the overlay
   stubs 4532:0066 (pre/post), 006b (draw), 0057 (event), 005c (legal) and 0061 (cursor). */

enum { AREA = 1, CURSOR_POINTER = 1, PHASE_ON_TOP = 16 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, KEY_CAPTURE = 0xf1 };
enum { EVENT_PAD_DOWN = 11, EVENT_PAD_UP = 12, EVENT_PAD_MOVE = 13 };

/* 2.2.4 b77b:12b0: the whole banner is one area. */
void w2d_turnBannerLegal(void)
{
    W2D_CALL(w2d_l19_c_enableArea)(AREA);
    W2D_CALL(w2d_l19_c_refresh)();
}

/* 2.2.4 b77b:12c2: any other key, or event types 11..13, answer 1; the capture key captures and answers 0, as every
   other event does (a 9-entry jump table at b77b:1300). */
int16_t w2d_turnBannerEvent(const int16_t *event)
{
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] != KEY_CAPTURE)
            return 1;
        W2D_CALL(w2d_l19_c_screenCapture)();
        return 0;
    case EVENT_PAD_DOWN:
    case EVENT_PAD_UP:
    case EVENT_PAD_MOVE:
        return 1;
    default:
        return 0;
    }
}

/* 2.2.4 b77b:1312. */
void w2d_turnBannerCursor(void)
{
    W2D_CALL(w2d_l19_c_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 b77b:131f: a view notice on phase 16 (a 16-entry jump table at b77b:1343); every other phase does nothing. */
void w2d_turnBannerPrePost(int16_t phase)
{
    if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l19_c_notifyView)();
}

/* 2.2.4 b77b:1363: the draw handler is empty. */
void w2d_turnBannerDraw(void)
{
}
