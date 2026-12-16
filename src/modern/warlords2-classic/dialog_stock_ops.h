#ifndef WARLORDS2_CLASSIC_DIALOG_STOCK_OPS_H
#define WARLORDS2_CLASSIC_DIALOG_STOCK_OPS_H

#include <stdint.h>

/* The open dialogs, the list picker, the message box and the text prompt
 * (54f6, 796c, 7b4c and 79de, WARLORD2.EXE 1.02) in block form. */

/* 54f6:08bf: How many dialogs are open. */
int16_t w2c_openDialogDepth(const uint8_t *depth);
/* 54f6:08c7: Where the top dialog's title goes. */
int16_t w2c_topDialogTitleY(const uint8_t *depth, const uint8_t *open);
/* 54f6:08f6: The top dialog's corner; 0, 0 when none is open. */
void w2c_topDialogOrigin(uint8_t *x, uint8_t *y, const uint8_t *depth, const uint8_t *open, const uint8_t *places);
/* 54f6:093a: The top dialog's style; -1 when none is open. */
int16_t w2c_topDialogStyle(const uint8_t *depth, const uint8_t *open);
/* 796c:01ab: Closes the list and hands over the chosen line. */
void w2c_confirmListPickerSelection(uint8_t *menu_locked, const uint8_t *chosen, const uint8_t *rows);
/* 796c:01d4: Closes the list and hands over -1. */
void w2c_cancelListPickerSelection(uint8_t *menu_locked);
/* 7b4c:0000: Asks for a text. */
void w2c_openTextPromptBox(uint32_t title, uint32_t first, uint32_t second, const uint8_t *text, int32_t ok,
    int32_t cancel, int16_t id, int16_t limit, int16_t width, uint8_t *menu_locked, uint8_t *prompt);
/* 7b4c:00e2: Draws the prompt: a title, up to two lines and the text. */
void w2c_drawTextPromptBox(uint32_t title, uint32_t first, uint32_t second, const uint8_t *layout,
    const uint8_t *text);
/* 7b4c:0312: Closes the box and answers its caller. */
void w2c_completeMessageBoxChoice(int16_t yes, const uint8_t *kind);
/* 7b4c:0351: Calls what Yes means. */
void w2c_invokeMessageBoxOk(void);
/* 7b4c:035a: Calls what No means. */
void w2c_invokeMessageBoxCancel(void);
/* 7b4c:0363: Hands the text over. */
void w2c_invokeTextPromptOk(const uint8_t *text);
/* 7b4c:0373: Calls what Cancel means. */
void w2c_invokeTextPromptCancel(void);
/* 79de:004f: Does nothing. */
void w2c_noopStartupHook(void);

/* The prompt's words from ds:0x58ce on: ids and width it was opened with, whether a message or a prompt is open,
 * the length of the text, the text (ds:0x58d8) and the two routines to call. */
enum { PROMPT_ID = 0, PROMPT_KIND = 2, PROMPT_WIDTH = 4, PROMPT_LIMIT = 6, PROMPT_LENGTH = 8, PROMPT_TEXT = 10,
    PROMPT_CANCEL = 0x5a, PROMPT_OK = 0x5e };

#endif
