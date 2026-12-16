#ifndef WARLORDS2_CLASSIC_SAVE_GAME_DIALOG_H
#define WARLORDS2_CLASSIC_SAVE_GAME_DIALOG_H

#include <stdint.h>

/* Save Game, Quit, About and New Game (7721, WARLORD2.EXE 1.02).
 * games is ds:0x4712: ten used flags, then ten 15-byte names; maps is the same table at ds:0x4672.
 * picker is the list picker's block at ds:0x482e: row count, 32-byte rows at 14, row values at 0x3ce. */

/* 7715:006a: Reads the first 103 bytes of a scenario file. */
void w2c_readScenarioHeaderRecord(int16_t scenario, uint8_t *header, uint8_t *path);
/* 7721:0000: Asks before leaving a game; with no game under way it leaves at once. */
void w2c_confirmQuitWarlords(const uint8_t *playing);
/* 7721:0072: Says goodbye and leaves. */
void w2c_exitToDosWithSplash(void);
/* 7721:0084: The About box: version and free memory. */
void w2c_openAboutVersionDialog(const uint8_t *version, uint8_t *work);
/* 7721:019d: Asks before giving up the game for a new one. */
void w2c_confirmStartNewGame(void);
/* 7721:0203: Clears the world and opens the start screen. */
void w2c_resetWorldForNewGame(uint8_t *playing, uint8_t *menu_locked);
/* 7721:093b: Lists the ten save slots. */
void w2c_openSaveGamePicker(uint8_t *picker, const uint8_t *games, const uint8_t *last);
/* 7721:0995: Asks for the name of the chosen slot; cancel goes back to the game. */
void w2c_promptSaveGameName(int16_t slot, uint8_t *slots, const uint8_t *games);
/* 7721:0a09: Saves to a slot without a dialog. */
void w2c_quickSaveGameToSlot(uint32_t name, int16_t slot, uint8_t *slots);
/* 7721:0a25: Saves under the typed name and goes back to the game. */
void w2c_confirmSaveGameAndResume(uint32_t name);

#endif
