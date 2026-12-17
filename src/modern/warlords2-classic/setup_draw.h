#ifndef WARLORDS2_CLASSIC_SETUP_DRAW_H
#define WARLORDS2_CLASSIC_SETUP_DRAW_H

#include "menu_bar.h"
#include "new_game.h"

/* Drawing for Begin's scroll and the player setup screen (WARLORD2.EXE 1.02a
 * segment 7ba0 and the primitives it calls). Positions and picture rectangles
 * are the original's DS tables (1.02a DS 23ea-2580). */

enum {
    W2C_PIC_MARBLE = 0x19, W2C_PIC_SETUPBU = 0x1f, W2C_PIC_SSG = 0x34,
    W2C_PIC_RMAPBAR = 0x36, W2C_PIC_SCROLL = 0x46,
    W2C_SCREEN_SETUP = 3
};

/* The three option presets (1.02a DS 239a, 1.11 DS 26e8 with razing in the last slot here): Beginner, Intermediate, Advanced. */
extern const int16_t w2c_optionPresets[3][W2C_OPTION_CAPACITY];
/* 7ee0:047a shifts the complete setup button range from 125..158 to 127..160. */
static inline int w2c_setupButtonShift(const W2cUi *ui)
{
    return ui->edition == W2C_CLASSIC_111 ? 2 : 0;
}

void w2c_applySetupPreset(W2cNewGame *game, int preset, W2cSearchEdition edition);

/* 212f:02bb / 02f2 lines, 2163:01bf outline, all in one colour. */
void w2c_drawHline(W2cUi *ui, int x, int y, int length, int color);
void w2c_drawVline(W2cUi *ui, int x, int y, int length, int color);
void w2c_drawOutline(W2cUi *ui, int x, int y, int w, int h, int color);
/* 1997:0129 (opaque) and 1997:027e for the pictures flagged 0x20 in the
 * picture table (BSCROLL, RMAPBAR): colour 10 is left out. */
void w2c_setupPicture(W2cUi *ui, int id, int sx, int sy, int w, int h, int dx, int dy);
void w2c_setupPictureKeyed(W2cUi *ui, int id, int sx, int sy, int w, int h, int dx, int dy);
/* The same with the picture's own transparent colour (DS 1f56 table: 1 for
 * picture 9's city markers and turn-strip shields). */
void w2c_setupPictureKey(W2cUi *ui, int id, int sx, int sy, int w, int h, int dx, int dy, int key);

/* 8065:0a10(0, 0): MARBLE.PCK over the side panel area at (16, 30). */
void w2c_setupMarble(W2cUi *ui);
/* 7ba0:0639: side -1 for all eight. redraw puts marble under the panel
 * first; a single side without redraw redraws only its pictures. */
void w2c_setupSide(W2cUi *ui, const W2cNewGame *game, int side, int redraw);
/* 7ba0:0bb0 difficulty_rating: the rating from the first six options and the
 * computer sides' levels; returns it. */
int w2c_setupRating(W2cUi *ui, const W2cNewGame *game);
/* 7ba0:10cc: SSG.PCK in the right panel. */
void w2c_setupLogo(W2cUi *ui);
/* 7ba0:0f8d: QUOTES.DAT; the quote is dice(1, count, 0) from the game's
 * dice, or game->quote when that is 1 or more. */
void w2c_setupQuote(W2cUi *ui, W2cNewGame *game);
/* 7ba0:1246: the first six options equal preset n. */
int w2c_setupPresetMatch(const W2cNewGame *game, int preset, W2cSearchEdition edition);
/* 7ba0:041b: every button's look and the menu items the screen allows. */
void w2c_setupLooks(W2cUi *ui, W2cMenuBar *bar, const W2cNewGame *game);

#endif
