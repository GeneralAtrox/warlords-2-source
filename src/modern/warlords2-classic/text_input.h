#ifndef WARLORDS2_CLASSIC_TEXT_INPUT_H
#define WARLORDS2_CLASSIC_TEXT_INPUT_H

#include "ui_kit.h"

/* WARLORD2.EXE 1.02a 7b41:03a6: typing a line into the field (x, y, w, h).
 * The field starts empty; letters from space to 'z' are added while the line
 * has fewer than max_chars - 1 of them and is narrower than max_width pixels
 * before the new letter (the original measures the line without it),
 * Backspace takes the last off, Enter keeps the line and Esc (or Del) keeps
 * text as it was. A '`' after the line is the cursor, white and blue in
 * turn whenever half a second passes without a key (7ec3:020d). The mouse
 * cursor is hidden and the mouse not read meanwhile. Text is CHANCE17 white
 * on colour 3. Returns 0 if the window closed, else 1 with text holding the
 * result. */
int w2c_textInput(W2cUi *ui, int x, int y, int w, int h, char *text, int max_chars, int max_width);

#endif
