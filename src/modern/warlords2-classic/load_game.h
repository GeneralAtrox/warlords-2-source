#ifndef WARLORDS2_CLASSIC_LOAD_GAME_H
#define WARLORDS2_CLASSIC_LOAD_GAME_H

#include "menu_bar.h"
#include "new_game.h"

/* Load Game from the start screen (WARLORD2.EXE 1.02, overlay 7721).
 * Saved games are read from ui->saves, laid out like the install
 * (DATA\SAVEINFO.DAT and SAVE\SAVEn.DAT). */

/* 7721:026b: the used slots of SAVEINFO.DAT (7721:0e5f) in the list picker
 * titled STRING 0x2f; then 7721:02d3 with the answer. Cancel is
 * W2C_SCREEN_DONE (the start screen is drawn again, 7f77:0000(0)); a loaded
 * game is W2C_SCREEN_START_GAME with game->from_save set. */
W2cScreenResult w2c_runLoadGame(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game);
/* 7721:02d3 up to the game screen: remembers the list position (DS 0x128e,
 * 0x128c) and loads it. As in the original the position is used as the slot
 * number, so with an unused slot before it another file is read. */
W2cScreenResult w2c_loadGameChosen(W2cUi *ui, W2cNewGame *game, int position);
/* 7721:0414(slot, 1), its start only: SAVE\SAVEn.DAT (FILE.DAT 0x1c) gives
 * the 84-byte scenario record and the 12001-byte scenario segment, which
 * fill game->record and scenario_data. The rest of the file (army, map and
 * history blocks) belongs to the game screen. Returns 0 if it can't be read. */
int w2c_loadSavedGame(W2cUi *ui, W2cNewGame *game, int slot);
/* The same from a named file (WAR2 SAVE on the command line); slot -1. */
int w2c_loadSavedFile(W2cNewGame *game, const char *path, int slot);

#endif
