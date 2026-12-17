#include "dlane24.h"

/* The sign editor of Deluxe 2.2.4 (segment ade8, dialog 0x18): the two text lines of the sign the selected army
   stands on. The scenario's signs are 0x68-byte records (x, y, two lines) in an EMS block. */

enum { SIGN_SIZE = 0x68, SIGN_LINE1 = 4, SIGN_LINE2 = 0x36, SIGN_CHARS = 0x1e };
enum { STRE_LINE1 = 1, STRE_LINE2 = 2, BUTTON_OK = 1, BUTTON_CANCEL = 2 };

/* Borland strncpy: the text, then zeros up to the length. */
static void copy_padded(uint8_t *to, const uint8_t *from, int16_t length)
{
    int16_t i = 0;
    for (; i < length && from[i]; ++i)
        to[i] = from[i];
    for (; i < length; ++i)
        to[i] = 0;
}

/* 2.2.4 ade8:04e7: keeps a text as the edited sign's first line. */
void w2d_setSignFirstLine(const uint8_t *text, const int16_t *handle, uint8_t *signs, const int16_t *index)
{
    W2D_CALL(w2d_l24_map)(*handle);
    copy_padded(signs + (uint16_t)(*index * SIGN_SIZE) + SIGN_LINE1, text, SIGN_CHARS);
}

/* 2.2.4 ade8:051a: keeps a text as the edited sign's second line. */
void w2d_setSignSecondLine(const uint8_t *text, const int16_t *handle, uint8_t *signs, const int16_t *index)
{
    W2D_CALL(w2d_l24_map)(*handle);
    copy_padded(signs + (uint16_t)(*index * SIGN_SIZE) + SIGN_LINE2, text, SIGN_CHARS);
}

/* 2.2.4 ade8:054d: the OK button: closes the dialog, sends the edited sign to the other machines and frees the
   sign block (signs, its EMS handle in the original). */
void w2d_acceptSign(uint8_t *closing, uint8_t *signs, const int16_t *index, uint8_t *block)
{
    *closing = 1;
    W2D_CALL(w2d_l24_closeDialog)();
    W2D_CALL(w2d_l24_sendSign)(signs + (uint16_t)(*index * SIGN_SIZE));
    w2c_blockFree(signs);
    l24_wr32(block, 0, 0);
}

/* 2.2.4 ade8:05a7: the Cancel button: closes the dialog and releases the sign block. */
void w2d_cancelSign(uint8_t *closing, uint8_t *signs, uint8_t *block)
{
    *closing = 1;
    W2D_CALL(w2d_l24_closeDialog)();
    w2c_blockFree(signs);
    l24_wr32(block, 0, 0);
}

/* 2.2.4 ade8:05c9: both buttons are always up. */
void w2d_signLegal(void)
{
    W2D_CALL(w2d_l24_setButton)(BUTTON_OK, L24_BUTTON_UP);
    W2D_CALL(w2d_l24_setButton)(BUTTON_CANCEL, L24_BUTTON_UP);
    W2D_CALL(w2d_l24_refresh)();
}

/* 2.2.4 ade8:05eb: the sign dialog's events. A finished text (typed is ds:0xa81a) is kept as its line; then Enter
   moves on to line 2 and, from there, accepts the sign, while Tab on line 2 (closing set) goes back to line 1. */
int16_t w2d_signEvent(const int16_t *event, const uint8_t *typed, uint8_t *closing)
{
    const int16_t message = event[1];
    if (event[0] == L24_EVENT_KEY) {
        if (message == L24_KEY_CAPTURE) {
            W2D_CALL(w2d_l24_capture)();
        } else if (message == L24_KEY_TAB) {
            if (W2D_CALL(w2d_l24_activeStre)() == STRE_LINE2)
                *closing = 1;
            W2D_CALL(w2d_l24_finishStre)();
        }
    } else if (event[0] == L24_EVENT_BUTTON) {
        if (message == BUTTON_OK)
            W2D_CALL(w2d_l24_acceptSign)();
        else if (message == BUTTON_CANCEL)
            W2D_CALL(w2d_l24_cancelSign)();
    } else if (event[0] == L24_EVENT_TEXT) {
        if (message == STRE_LINE1) {
            W2D_CALL(w2d_l24_setSignFirst)(typed);
            if (!*closing)
                W2D_CALL(w2d_l24_activateStre)(STRE_LINE2);
        } else {
            W2D_CALL(w2d_l24_setSignSecond)(typed);
            if (!*closing)
                W2D_CALL(w2d_l24_acceptSign)();
            else
                W2D_CALL(w2d_l24_activateStre)(STRE_LINE1);
        }
        *closing = 0;
    }
    return 0;
}

/* 2.2.4 ade8:06a5: the pointer over the sign dialog. */
void w2d_signCursor(void)
{
    W2D_CALL(w2d_l24_setCursor)(1);
}

/* 2.2.4 ade8:06b2: the sign dialog's phases: the border when it has opened, the view when it is uncovered. */
void w2d_signPrePost(int16_t phase)
{
    if (phase == L24_PHASE_OPENED)
        W2D_CALL(w2d_l24_dropShadow)(0x18);
    else if (phase == L24_PHASE_REDRAW)
        W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 ade8:06fe: the sign dialog draws nothing itself. */
void w2d_signDraw(void)
{
}
