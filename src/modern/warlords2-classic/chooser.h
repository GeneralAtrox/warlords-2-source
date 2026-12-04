#ifndef WARLORDS2_CLASSIC_CHOOSER_H
#define WARLORDS2_CLASSIC_CHOOSER_H

#include "menu_bar.h"
#include "new_game.h"

/* New Scenario's chooser (WARLORD2.EXE 1.02a 7f6f:058d, 0725 and the
 * handlers of buttons 470 to 482): the list of SCENARIO.DAT with the picked
 * scenario's name, description, cities, ruins and players. OK stores the
 * pick in game->scenario and game->record; Cancel leaves them. Either way
 * the dialog's background is put back before it returns W2C_SCREEN_DONE. */
W2cScreenResult w2c_runChooser(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game);

#endif
