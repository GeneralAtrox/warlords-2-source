#ifndef WARLORDS2_CLASSIC_GAME_ORDERS_H
#define WARLORDS2_CLASSIC_GAME_ORDERS_H

#include "game_draw.h"

/* The human side's orders on the game screen (WARLORD2.EXE 1.02), each
 * ending as the original's handlers do, with 8065:0174 and the maps redrawn:
 * buttons through 17be:04d8, keys through 17be:0444 (digits and arrows) and
 * 17be:0064's table at 17be:0337, left clicks on the tactical map (1726:0009
 * to 740d:0000) and on the strategic map (1726:0009 to 8961:0227).
 * Each returns 1 when it did the original's order, 0 when it is not rebuilt. */
int w2c_gameOrderButton(W2cGameScreen *s, int id);
int w2c_gameOrderKey(W2cGameScreen *s, int key);
int w2c_gameMapClick(W2cGameScreen *s, int x, int y);

/* One log line at the end of a side's turn: round, gold, cities, armies. */
void w2c_gameSideReport(int side);

#endif
