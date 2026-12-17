#include <string.h>

#include "dlane25_f.h"

/* The message, wait, question and text-entry dialogs of Deluxe 2.2.4 segment bec9. Each sets the shared dialog
   globals its handlers read (bec9:02bd legal, 02f7 event, 03ad cursor, 03ba pre/post, 0403 draw), opens the dialog
   with those handlers (overlay stubs 4568:0043/0048/0034/0039/003e) and fills its text lines. */

enum { DIALOG_MESSAGE = 4, DIALOG_QUESTION = 5, DIALOG_TEXT = 6 };
enum { ANSWER_ANY = 1, ANSWER_YES = 2, FIELD = 1 };

#define EVENT_MASK 0x002dfe3eUL

static void open_dialog(int16_t dialog, uint8_t *buttons, uint8_t *modal, int16_t *topic, uint8_t has_buttons,
    uint8_t any_answers)
{
    *buttons = has_buttons;
    *modal = any_answers;
    *topic = dialog;
    if (!has_buttons)
        W2D_CALL(w2d_l25_f_setEventMask)(EVENT_MASK);
    W2D_CALL(w2d_l25_f_openDialog)(dialog, L25F_STUB(0x43), L25F_STUB(0x48), L25F_STUB(0x34), L25F_STUB(0x39),
        L25F_STUB(0x3e));
}

/* One line goes in the middle (text 2); two go in texts 3 and 4. */
static void message_lines(uint32_t first, uint32_t second)
{
    if (!second) {
        W2D_CALL(w2d_l25_f_setText)(2, first);
        return;
    }
    W2D_CALL(w2d_l25_f_setText)(3, first);
    W2D_CALL(w2d_l25_f_setText)(4, second);
}

/* 2.2.4 bec9:0000: a message box (dialog 4, help topic 4) with one or two far texts that any key or click
   closes; the event handler is cleared afterwards unless it answered 1. */
void w2d_showMessageBox(uint32_t first, uint32_t second, uint8_t *buttons, uint8_t *modal, int16_t *topic)
{
    open_dialog(DIALOG_MESSAGE, buttons, modal, topic, 0, 1);
    message_lines(first, second);
    W2D_CALL(w2d_l25_f_notifyView)();
    const int16_t answer = W2D_CALL(w2d_l25_f_eventPump)();
    W2D_CALL(w2d_l25_f_closeDialog)();
    if (answer != ANSWER_ANY)
        W2D_CALL(w2d_l25_f_clearHandler)();
}

/* 2.2.4 bec9:009c: the same message box left up while work goes on (keys and clicks do not answer); the caller
   takes it down. */
void w2d_showWaitMessage(uint32_t first, uint32_t second, uint8_t *buttons, uint8_t *modal, int16_t *topic)
{
    open_dialog(DIALOG_MESSAGE, buttons, modal, topic, 0, 0);
    message_lines(first, second);
    W2D_CALL(w2d_l25_f_notifyView)();
}

/* 2.2.4 bec9:011d: a question (dialog 5, help topic 5) with five far texts and two buttons; 1 when the first
   (yes) button answers 2. */
int16_t w2d_askYesNo(uint32_t line1, uint32_t line2, uint32_t line3, uint32_t line4, uint32_t line5,
    uint8_t *buttons, uint8_t *modal, int16_t *topic, uint8_t *second)
{
    open_dialog(DIALOG_QUESTION, buttons, modal, topic, 1, 0);
    W2D_CALL(w2d_l25_f_setText)(1, line1);
    W2D_CALL(w2d_l25_f_setText)(2, line2);
    W2D_CALL(w2d_l25_f_setText)(3, line3);
    W2D_CALL(w2d_l25_f_setText)(4, line4);
    W2D_CALL(w2d_l25_f_setText)(5, line5);
    *second = 1;
    W2D_CALL(w2d_l25_f_notifyView)();
    const int16_t answer = W2D_CALL(w2d_l25_f_eventPump)();
    W2D_CALL(w2d_l25_f_closeDialog)();
    return answer == ANSWER_YES ? 1 : 0;
}

/* 2.2.4 bec9:01d3: asks for a text (dialog 6, help topic 6): three far texts, an edit field on the caller's text
   of at most limit characters, the cancel button when cancel's low byte is set. The text is copied to the edit
   buffer (far pointer ds:0x33bb) and back when the first button answers 2; answers 1 then, else 0. */
int16_t w2d_askTextEntry(uint32_t line1, uint32_t line2, uint32_t line3, uint8_t *text, int16_t cancel,
    int16_t limit, uint8_t *buttons, uint8_t *modal, int16_t *topic, uint8_t *second, uint8_t *edit)
{
    open_dialog(DIALOG_TEXT, buttons, modal, topic, 1, 0);
    W2D_CALL(w2d_l25_f_setText)(1, line1);
    W2D_CALL(w2d_l25_f_setText)(2, line2);
    W2D_CALL(w2d_l25_f_setText)(3, line3);
    W2D_CALL(w2d_l25_f_setField)(FIELD, text);
    W2D_CALL(w2d_l25_f_setFieldLimit)(FIELD, limit);
    W2D_CALL(w2d_l25_f_activateField)(FIELD);
    *second = (uint8_t)cancel;
    W2D_CALL(w2d_l25_f_notifyView)();
    strcpy((char *)edit, (const char *)text);
    const int16_t answer = W2D_CALL(w2d_l25_f_eventPump)();
    W2D_CALL(w2d_l25_f_closeDialog)();
    if (answer == ANSWER_YES)
        strcpy((char *)text, (const char *)edit);
    return answer == ANSWER_YES ? 1 : 0;
}
