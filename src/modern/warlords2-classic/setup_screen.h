#ifndef WARLORDS2_CLASSIC_SETUP_SCREEN_H
#define WARLORDS2_CLASSIC_SETUP_SCREEN_H

#include "menu_bar.h"
#include "new_game.h"

/* The start screen's Begin (1.02a 7f6f:060f, auto_ui_options_menu): loads
 * the chosen scenario under the "Creating the strategic map" scroll, then
 * runs the player setup screen (eight sides, options, difficulty rating,
 * quote) until its Begin (W2C_SCREEN_START_GAME, game filled in), its Main
 * Menu (W2C_SCREEN_MAIN_MENU) or Quit. */
W2cScreenResult w2c_runNewGameSetup(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game);

#endif
