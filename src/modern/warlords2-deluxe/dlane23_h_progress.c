#include "dlane23_h.h"

/* The progress dialog of Deluxe 2.2.4 (segment a95a, dialog 0x25; W3 0.10b War3/Progres.cpp is its successor). When
   another dialog is already open the progress is drawn into it: ds:0x2842 remembers that, so the dialog is then
   neither opened nor closed here. */

enum { DIALOG = 0x25, HANDLERS = 0x44c8, STRING_FILE = 0x8b, CURSOR_POINTER = 1 };
enum { EVENT_KEY = 5, KEY_CAPTURE = 0xf1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { TEXT_START = 0x2843, TEXT_TAIL = 0x2844, TEXT_END = 0x2845 };

/* 2.2.4 a95a:0000: opens the dialog unless one is open (ds:0x37e2 counts them), gives it strings 1-4 of string
   file 0x8b (the original fetches them from the last) between three empty data-segment strings, prepares the map
   picture and draws progress 0. */
void w2d_openProgressDialog(const int16_t *dialogs, uint8_t *shared, const int16_t *texts)
{
    *shared = *dialogs > 0;
    if (!*shared)
        W2D_CALL(w2d_l23_h_openDialog)(DIALOG, L23H_FAR(HANDLERS, 0x2f), L23H_FAR(HANDLERS, 0x34),
            L23H_FAR(HANDLERS, 0x20), L23H_FAR(HANDLERS, 0x25), L23H_FAR(HANDLERS, 0x2a));
    const uint32_t fourth = W2D_CALL(w2d_l23_h_stringText)(*texts, STRING_FILE, 4);
    const uint32_t third = W2D_CALL(w2d_l23_h_stringText)(*texts, STRING_FILE, 3);
    const uint32_t second = W2D_CALL(w2d_l23_h_stringText)(*texts, STRING_FILE, 2);
    const uint32_t first = W2D_CALL(w2d_l23_h_stringText)(*texts, STRING_FILE, 1);
    W2D_CALL(w2d_l23_h_progressTexts)(L23H_DATA(TEXT_START), first, second, third, fourth, L23H_DATA(TEXT_TAIL),
        L23H_DATA(TEXT_END));
    W2D_CALL(w2d_l23_h_prepareMap)();
    W2D_CALL(w2d_l23_h_drawProgress)(0);
}

/* 2.2.4 a95a:00b4: closes the dialog the open routine opened. */
void w2d_closeProgressDialog(const uint8_t *shared)
{
    if (!*shared)
        W2D_CALL(w2d_l23_h_closeDialog)();
}

/* 2.2.4 a95a:00c7: draws the progress bar at a percentage. */
void w2d_showProgress(int16_t percent)
{
    W2D_CALL(w2d_l23_h_drawProgress)(percent);
}

/* 2.2.4 a95a:00d5: the dialog's six texts (the first far text is not used), then a refresh. */
void w2d_setProgressTexts(uint32_t title, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth,
    uint32_t tail, uint32_t end)
{
    (void)title;
    W2D_CALL(w2d_l23_h_setStrv)(1, first);
    W2D_CALL(w2d_l23_h_setStrv)(2, second);
    W2D_CALL(w2d_l23_h_setStrv)(3, third);
    W2D_CALL(w2d_l23_h_setStrv)(4, fourth);
    W2D_CALL(w2d_l23_h_setStrv)(5, tail);
    W2D_CALL(w2d_l23_h_setStrv)(6, end);
    W2D_CALL(w2d_l23_h_refresh)();
}

/* 2.2.4 a95a:013f: the legal handler refreshes. */
void w2d_progressLegal(void)
{
    W2D_CALL(w2d_l23_h_refresh)();
}

/* 2.2.4 a95a:0149: the event handler. Event words: type, message. Key 0xf1 saves a picture of the screen. */
int16_t w2d_progressEvent(const int16_t *event)
{
    if (event[0] == EVENT_KEY && event[1] == KEY_CAPTURE)
        W2D_CALL(w2d_l23_h_screenCapture)();
    return 0;
}

/* 2.2.4 a95a:017a: the cursor handler, the pointer. */
void w2d_progressCursor(void)
{
    W2D_CALL(w2d_l23_h_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 a95a:0187: the pre/post handler (16-word jump table at a95a:01b3; phases 1, 3, 4 and 8 do nothing). */
void w2d_progressPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l23_h_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l23_h_notifyView)();
}

/* 2.2.4 a95a:01d3: the draw handler is empty. */
void w2d_progressDraw(void)
{
}
