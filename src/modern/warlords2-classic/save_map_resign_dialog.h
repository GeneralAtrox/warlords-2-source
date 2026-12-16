#ifndef WARLORDS2_CLASSIC_SAVE_MAP_RESIGN_DIALOG_H
#define WARLORDS2_CLASSIC_SAVE_MAP_RESIGN_DIALOG_H

#include <stdint.h>

/* Saved random maps and Resign (7721, WARLORD2.EXE 1.02). */

/* 7721:1116: Writes the saved random map names. */
void w2c_writeSavedMapNames(const uint8_t *maps, uint8_t *work);
/* 7721:11f3: Keeps the random map in its work file. */
void w2c_saveTempRandomMap(void);
/* 7721:1214: Lists the ten map slots, when the game is on a random map not saved yet. */
void w2c_openSaveRandomMapPicker(const uint8_t *scenario, const uint8_t *on_start, uint8_t *picker,
    const uint8_t *maps);
/* 7721:128a: Lists the used map slots. */
void w2c_openLoadRandomMapPicker(uint8_t *picker, const uint8_t *maps, const uint8_t *last);
/* 7721:12f2: Loads a saved random map and opens the setup screen; cancel goes back. */
void w2c_loadChosenRandomMap(uint8_t *on_start, uint8_t *playing, int16_t slot, uint8_t *slots,
    const uint8_t *side);
/* 7721:13c2: Asks for the name of a map slot; cancel goes back. */
void w2c_promptSaveRandomMapName(const uint8_t *on_start, const uint8_t *playing, int16_t slot, uint8_t *slots,
    const uint8_t *maps);
/* 7721:1463: Stores the random map under its name and goes back. */
void w2c_commitSavedRandomMap(const uint8_t *on_start, const uint8_t *playing, uint32_t name,
    const uint8_t *slots, uint8_t *maps, uint8_t *work);
/* 7721:150d: The Resign question of a side that still has a city. */
void w2c_openResignSideDialog(const uint8_t *side, const uint8_t *cities, uint8_t *menu_locked);
/* 7721:1608: Resigns: the side's cities become ruins, its armies go, its map is shown. */
void w2c_executeResignSideOption(int16_t choice, uint8_t *menu_locked, const uint8_t *scenario,
    const uint8_t *armies, uint8_t *overlay, uint8_t *marks);
/* 7721:1832: Closes the Resign question. */
void w2c_cancelResignSideDialog(uint8_t *menu_locked);

#endif
