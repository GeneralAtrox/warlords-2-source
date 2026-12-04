#ifndef WARLORDS2_CLASSIC_CREATING_MAP_H
#define WARLORDS2_CLASSIC_CREATING_MAP_H

#include "new_game.h"
#include "ui_kit.h"

/* Begin's scroll (WARLORD2.EXE 1.02a 7ba0:0199 auto_file_x_scn_2 with its
 * argument 1): dialog 0x17 (BSCROLL.PCK at 160,55, 54b4:0000) shows "Loading a
 * new scenario" while the .SCN and .MAP are read (random_map_progress 0, 20,
 * 60, 100, then 10 ticks), then "Creating the strategic map" (8344:234b)
 * with 10% per tenth of the 112 map columns, and is taken down again
 * (54b4:06b8). game->scenario_data is then the loaded scenario with its
 * cities reset (623c:0000) and its unused sides marked.
 *
 * Returns W2C_SCREEN_DONE, W2C_SCREEN_MISSING if a scenario file can't be
 * read, or W2C_SCREEN_CLOSED. */
W2cScreenResult w2c_runCreatingMap(W2cUi *ui, W2cNewGame *game);

/* Lets ms pass on the screen's clock, presenting frames; input is dropped
 * as the busy original drops mouse clicks. 0 if the window closed. */
int w2c_uiWait(W2cUi *ui, double ms);

#endif
