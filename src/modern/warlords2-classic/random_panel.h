#ifndef WARLORDS2_CLASSIC_RANDOM_PANEL_H
#define WARLORDS2_CLASSIC_RANDOM_PANEL_H

#include "new_game.h"
#include "ui_kit.h"

/* The start screen's Random Map panel (WARLORD2.EXE 1.02a 7f6f:0332 random
 * branch, the random half of 011e, and the handlers 063a, 0661, 0512 and
 * 0571 of buttons 104 to 113): four sliders (Water, Hills, Cities, Forest)
 * each with a "?" button that makes it random, the terrain type from
 * DATA\TERRAIN.DAT (104) and "Cities can produce allies" (105). */

enum { W2C_PANEL_ALL = -1, W2C_PANEL_TERRAIN = 4, W2C_PANEL_ALLIES = 5 };

/* The settings the program starts with (1.02a DS 28ee to 2903). */
void w2c_randomMapDefaults(W2cRandomMap *map);
/* 7f6f:0332 with the random map on: part W2C_PANEL_ALL (the whole panel),
 * a slider 0 to 3, W2C_PANEL_TERRAIN or W2C_PANEL_ALLIES. */
void w2c_randomPanelDraw(W2cUi *ui, const W2cRandomMap *map, int part);
/* The random half of 7f6f:011e: buttons 104 to 113 shown, the "?" buttons
 * pressed while their slider is random. */
void w2c_randomPanelButtons(W2cUi *ui, const W2cRandomMap *map);
/* The other half: buttons 104 to 113 hidden. */
void w2c_randomPanelHide(W2cUi *ui);
/* The handler of button id (104 to 113) released with the mouse at x.
 * Returns the panel part it changed (to draw), or -2 for none. */
int w2c_randomPanelAct(W2cUi *ui, W2cRandomMap *map, int id, int x);

#endif
