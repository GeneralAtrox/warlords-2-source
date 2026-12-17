#include <string.h>

#include "dlane25_f.h"

/* The five handlers bec9:0000, 009c, 011d and 01d3 open their dialogs with (Deluxe 2.2.4 segment bec9). */

enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_PRESS = 11, EVENT_RELEASE = 12, EVENT_HOLD = 13, EVENT_TEXT = 14 };
enum { KEY_CAPTURE = 0xf1, CURSOR_POINTER = 1, PHASE_SHOWN = 2, AREA_DIALOG = 1 };
enum { BUTTON_FIRST = 1, BUTTON_SECOND = 2 };

/* 2.2.4 bec9:02bd: the legal handler: a dialog with answer buttons (ds:0x33ba) sets button 1, and button 2 when
   shown (ds:0x33bf); a message box enables its area instead; then refreshes. */
void w2d_messageBoxLegal(const uint8_t *buttons, const uint8_t *second)
{
    if (*buttons) {
        W2D_CALL(w2d_l25_f_setButton)(BUTTON_FIRST, 0);
        if (*second)
            W2D_CALL(w2d_l25_f_setButton)(BUTTON_SECOND, 0);
    } else {
        W2D_CALL(w2d_l25_f_enableArea)(AREA_DIALOG);
    }
    W2D_CALL(w2d_l25_f_refresh)();
}

/* 2.2.4 bec9:02f7: the event handler (types 5-14, jump table at bec9:0399). A key: the capture key saves the
   screen, any other answers 1 when keys answer (ds:0xa5c6); button 1 answers 2, button 2 answers 3 (the message
   dword at event+2, searched in the table at bec9:038d); a press, release or hold answers 1;
   the edit field's text (ds:0xa81a) goes to the edit buffer and answers 2. Anything else answers 0. */
int16_t w2d_messageBoxEvent(const uint8_t *event, const uint8_t *modal, uint8_t *edit, const uint8_t *entered)
{
    switch (l25f_rd16(event, 0)) {
    case EVENT_KEY:
        if (l25f_rd16(event, 2) == KEY_CAPTURE) {
            W2D_CALL(w2d_l25_f_capture)();
            return 0;
        }
        return *modal ? 1 : 0;
    case EVENT_BUTTON:
        switch (l25f_rd32(event, 2)) {
        case BUTTON_FIRST: return 2;
        case BUTTON_SECOND: return 3;
        default: return 0;
        }
    case EVENT_PRESS:
    case EVENT_RELEASE:
    case EVENT_HOLD:
        return 1;
    case EVENT_TEXT:
        strcpy((char *)edit, (const char *)entered);
        return 2;
    default:
        return 0;
    }
}

/* 2.2.4 bec9:03ad: the cursor handler: always the pointer. */
void w2d_messageBoxCursor(void)
{
    W2D_CALL(w2d_l25_f_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 bec9:03ba: the pre/post handler (16-entry jump table at bec9:03e3, every other phase empty): phase 2
   runs b15b:0000 with the dialog's help topic (ds:0xa5c4). */
void w2d_messageBoxPrePost(int16_t phase, const int16_t *topic)
{
    if (phase == PHASE_SHOWN)
        W2D_CALL(w2d_l25_f_dialogStage)(*topic);
}

/* 2.2.4 bec9:0403: the draw handler: draws nothing (PUSH BP; MOV BP,SP; POP BP; RETF). */
void w2d_messageBoxDraw(void)
{
}
