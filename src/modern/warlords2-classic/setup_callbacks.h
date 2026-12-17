#ifndef WARLORDS2_CLASSIC_SETUP_CALLBACKS_H
#define WARLORDS2_CLASSIC_SETUP_CALLBACKS_H

#include <stdint.h>

void w2c_readOptionsBlock(int16_t edition, uint8_t *options);

/* What the buttons of the setup screen and of its two dialogs do (7bab, WARLORD2.EXE 1.02) in block form.
 * options is ds:0x23b4; side is ds:0x2563, the side whose dialog is open. */

/* 7bab:0000: Opens the setup screen, after making or reading the scenario; the quick start only shows help and begins. */
void w2c_openPlayerSetupScreen(int16_t fresh, int16_t whole, int16_t load, int16_t origin, uint8_t *random_map,
    uint8_t *scenario_random, const uint8_t *quick_start, const uint8_t *presets, uint8_t *options,
    uint8_t *menu_locked);
/* 7bab:0cf4: Opens the game options. */
void w2c_openSetupEditOptions(void);
/* 7bab:0edb: Goes back to the first screen. */
void w2c_cancelSetupToStartScreen(void);
/* 7bab:10e8: Makes a random world under a random name and says so meanwhile. */
void w2c_launchRandomMapFromSetup(const uint8_t *settings, const uint8_t *climate, const uint8_t *texts,
    const uint8_t *folder, uint8_t *set, uint8_t *scenario_climate, uint8_t *path);
/* 7bab:1273: Takes one of the three sets of options. */
void w2c_applyOptionsPresetSilent(int16_t preset, const uint8_t *presets, uint8_t *options);
/* 7bab:1650: Steps an option: the first has three values, the others two. */
void w2c_toggleGameOptionButton(int16_t option, uint8_t *options);
/* 7bab:1694: Takes a set of options in the options dialog. */
void w2c_selectGameOptionsPreset(int16_t preset, const uint8_t *presets, uint8_t *options);
/* 7bab:16c6: Back to the setup screen. */
void w2c_closeGameOptionsDialog(uint8_t *menu_locked);
/* 7bab:1f8a: Lets the side's name be typed. */
void w2c_promptRenameSetupSide(const uint8_t *side, const uint8_t *scenario);
/* 7bab:1fd7: Keeps the name and the character chosen for a side. */
void w2c_applySetupSideChanges(const uint8_t *side, const uint8_t *name, const uint8_t *portrait,
    uint8_t *scenario, uint8_t *menu_locked);
/* 7bab:2024: Closes the side's dialog without a change. */
void w2c_cancelSetupSideDialog(const uint8_t *side, uint8_t *menu_locked);
/* 7bab:2229: Takes the options of the last game. */
void w2c_reloadSavedGameOptions(void);
/* 7bab:21c1: The file of a side's character: its picture or its description. */
void w2c_formatCharacterFilePath(int16_t side, int16_t picture, uint8_t *path, const uint8_t *scenario,
    const uint8_t *letters, const uint8_t *extensions);

enum { GAME_OPTIONS = 6, PRESET_BYTES = 20, SETUP_SAME_MAP = 1 };

#endif
