#ifndef WARLORDS2_CLASSIC_DIALOG_DRAW_H
#define WARLORDS2_CLASSIC_DIALOG_DRAW_H

#include "setup_draw.h"

/* Classic's dialog boxes and the plain drawing calls the setup dialogs use
 * (WARLORD2.EXE 1.02a; 1.02 addresses in brackets where the docs use them).
 *
 * A dialog (54b4:0000 [54f6:0000]) saves the screen under it, 16 pixels
 * wider on each side, one row above and three below, then draws its picture
 * (MARBLE.PCK for most) over its rectangle with a black outline one pixel
 * outside it and a two-pixel black shadow on the right and below. Closing
 * (54b4:06b8 [54f6:069c]) puts the saved screen back. Up to three can be
 * open at once. Dialogs 13 and 23 (BACKUP and SCROLL) are drawn keyed with
 * no outline or shadow. Dialogs 2 and 6 need the game screen (2 shifts its
 * picture by the map's offset, DS 0x2a8c, and redraws the map; 6 frames
 * itself in the current side's colour) and are refused until it exists. */

enum { W2C_DIALOG_SETUP = 4, W2C_DIALOG_SCROLL = 23, W2C_DIALOG_DEPTH = 3 };

typedef struct {
    int x, y, w, h;
} W2cRect;

/* Opens a dialog by its number (the tables at DS 0x6a8 and 0x638).
 * Returns 0 for dialogs 2 and 6, an unknown number, or when three are open. */
int w2c_dialogOpen(W2cUi *ui, int dialog);
/* 54b4:06b8: closes the last dialog opened. */
void w2c_dialogClose(W2cUi *ui);
/* The open dialog's rectangle, or all zero when none is open. */
W2cRect w2c_dialogRect(void);
/* 54b4:0727 [54f6:070b]: redraws a part of the open dialog's picture;
 * x and y are relative to the dialog's corner. */
void w2c_dialogRestore(W2cUi *ui, int x, int y, int w, int h);

/* Lines and outlines are setup_draw.h's (212f:02bb, 02f2, 2163:01bf). */
/* 2493:0277: top and left edges in light, bottom and right in dark; the
 * corners where they meet take whichever is drawn last (light when light >
 * dark). */
void w2c_drawBevel(W2cUi *ui, W2cRect r, int light, int dark);
/* 7ec3:0058 [7ecb:0058]: a text field: filled with colour 3, a bevel of 4
 * and 2, the text at (x + 3, y + 2) in the current font. */
void w2c_drawField(W2cUi *ui, W2cFont *font, W2cRect r, const char *text);
/* 1a16:0001: a button drawn while a dialog is open that Enter presses
 * (DS 0x1570) gets two black outlines with cut corners, 2 and 3 pixels out. */
void w2c_drawDefaultFrame(W2cUi *ui, int id);
/* 860e:0bf7 [8611:0bf7] kind 0: the side's 40 by 40 shield from SHIELDS.PCK
 * (picture 5); side 15, the neutrals, is drawn as 8. */
void w2c_drawShield(W2cUi *ui, int side, int x, int y);

#endif
