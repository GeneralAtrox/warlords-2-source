#ifndef WARLORDS2_CLASSIC_GAME_SAVE_H
#define WARLORDS2_CLASSIC_GAME_SAVE_H

#include "game_world.h"
#include "lane4_files.h"
#include "ui_data.h"

/* Writing the running game to SAVE\SAVEn.DAT, through the proven routines of save_game_writer.h (7721:0a46 and
 * 7721:0f4c). w2c_gameReadSave (game_world.h) and the original read the file back. */

/* The scenario segment as the original keeps it: the loaded bytes with every field the live structures hold
 * written back. The inverse of what w2c_gameConnect reads. */
void w2c_storeGameScenario(const W2cGame *game, uint8_t scenario[12001]);

/* A SCENARIO.DAT record (ds:0x5d64) from its fields; the inverse of w2c_parseScenario. */
void w2c_storeScenarioRecord(const W2cScenario *scenario, uint8_t record[84]);

/* Saves w2c_game in slot 0..9 under a name of at most 14 characters, marks the slot used and rewrites
 * DATA\SAVEINFO.DAT. Returns 0 when any part could not be written; the original does not check. */
int w2c_saveRunningGame(const W2cDataFiles *files, int slot, const char *name, const W2cScenario *scenario);

#endif
