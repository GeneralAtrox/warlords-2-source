#ifndef WARLORDS2_CLASSIC_DIALOG_KIT_H
#define WARLORDS2_CLASSIC_DIALOG_KIT_H

#include "menu_bar.h"
#include "ui_kit.h"

/* Classic's two stock dialogs (WARLORD2.EXE 1.02): the question box with
 * OK and Cancel (7b4c:0088) and the five-row list picker (796c:0000) that
 * Load Game and the other slot lists use. Both run their own event loop
 * and close their dialog (54f6:069c) before returning; the caller then
 * draws its own screen again, as the original's callbacks do. */

enum { W2C_ANSWER_CLOSED = -1, W2C_ANSWER_NO = 0, W2C_ANSWER_YES = 1 };

/* 7b4c:0088: dialog 1 with the title in CHANCE36 and up to four lines in
 * CHANCE17 (a NULL line takes no row), then screen 5's OK and Cancel; the
 * field (191) stays hidden. OK is YES (the original's first callback). */
int w2c_messageBox(W2cUi *ui, W2cMenuBar *bar, const char *title, const char *const lines[4]);
/* 7b4c:01ad and 02c7, the box's drawing and its button looks. */
void w2c_messageBoxDraw(W2cUi *ui, const char *title, const char *const lines[4]);
void w2c_messageBoxLooks(W2cUi *ui);

enum { W2C_PICK_ROWS = 5, W2C_PICK_NAME = 32, W2C_PICK_CANCEL = -1, W2C_PICK_CLOSED = -2 };

typedef struct {
    const char *title;                      /* ds:0x4816 */
    const char (*names)[W2C_PICK_NAME];     /* ds:0x483c */
    int count;                              /* ds:0x482e */
    int shown[W2C_PICK_ROWS];               /* ds:0x4830: the entry on each row, -1 for none */
    int highlight;                          /* ds:0x483a: the highlighted row */
} W2cPicker;

/* 796c:0000: returns the entry on the highlighted row when OK is pressed
 * (-1 if that row is empty), W2C_PICK_CANCEL or W2C_PICK_CLOSED. A
 * highlight past the fifth row scrolls the list to bring it into view. */
int w2c_listPicker(W2cUi *ui, W2cMenuBar *bar, const char *title, const char (*names)[W2C_PICK_NAME], int count,
                   int highlight);
/* 00b2 (dialog 3 and its title), 00f3 (the rows), 0301 (button looks). */
void w2c_listPickerDraw(W2cUi *ui, const W2cPicker *p);
void w2c_listPickerRows(W2cUi *ui, const W2cPicker *p);
void w2c_listPickerLooks(W2cUi *ui, const W2cPicker *p);
/* Buttons 114-118 (018b), 121 (01f5), 122 (023e), 119 (0286), 120 (02be). */
void w2c_listPickerRow(W2cUi *ui, W2cPicker *p, int row);
void w2c_listPickerLineBack(W2cUi *ui, W2cPicker *p);
void w2c_listPickerLineForward(W2cUi *ui, W2cPicker *p);
void w2c_listPickerPageBack(W2cUi *ui, W2cPicker *p);
void w2c_listPickerPageForward(W2cUi *ui, W2cPicker *p);

/* 17c0:0064 while a dialog is up: capitals are ignored; Esc and Enter press
 * the first normal button of their lists (DS 0x1528, 0x1570); any other
 * key but Esc, Del and 0x181 dings (17c0:03ef). Returns the button or -1. */
int w2c_dialogKey(W2cUi *ui, int key);
/* Waits for a released button (its look set back to normal) or a key that
 * presses one; -1 when the window closes. */
int w2c_dialogNextPress(W2cUi *ui, W2cMenuBar *bar);

#endif
