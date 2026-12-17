#include "setup_callbacks.h"
#include "lane4_calls.h"
#include "fe_logic.h"
#include <stdio.h>
#include <string.h>

enum { SETUP_MUSIC = 0, WAIT_STYLE = 0x17, SETUP_SCREEN = 3, SETUP_TEXTS = 7, HELP_FILES = 0x19, RANDOM_TEXTS = 0x88 };
enum { RANDOM_LETTERS = 6, TITLE_BYTES = 7, SETTINGS = 4, SETTING_CHANCE = 7, SIDE_PICTURE = 0xe0, PICTURE_LETTER = 0xc0 };
/* From ds:0x5d78 on: the scenario's three names. */
enum { SET_NAME = 0, SET_FOLDER = 0x28, SET_TITLE = 0x30 };

static void take_preset(const uint8_t *presets, uint8_t *options, int16_t preset, int words)
{
    memcpy(options, presets + preset * PRESET_BYTES, (size_t)words * 2);
}

void w2c_openPlayerSetupScreen(int16_t fresh, int16_t whole, int16_t load, int16_t origin, uint8_t *random_map,
    uint8_t *scenario_random, const uint8_t *quick_start, const uint8_t *presets, uint8_t *options,
    uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4MouseHide)();
    if (whole) {
        W2C_CALL(w2c_l4ResetPictures)();
        if (origin == 2)
            l4_put(random_map, 0, l4_word(scenario_random, 0));
        W2C_CALL(w2c_l4Quarters)(0);
        W2C_CALL(w2c_l4MenuTitles)(0);
    }
    W2C_CALL(w2c_l4PlayCue)(SETUP_MUSIC);
    if (origin != 1)
        W2C_CALL(w2c_l4DialogOpen)(WAIT_STYLE);
    if (load) {
        if (l4_word(random_map, 0) && fresh)
            W2C_CALL(w2c_l4RandomMap)();
        else
            W2C_CALL(w2c_l4PrepareScenario)(1);
    }
    l4_put(scenario_random, 0, l4_word(random_map, 0));
    if (origin != 1)
        W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4Palette)(1);
    if (l4_word(quick_start, 0)) {
        take_preset(presets, options, 0, PRESET_BYTES / 2);
        l4_put(menu_locked, 0, 0);
        W2C_CALL(w2c_l4MouseShow)();
        W2C_CALL(w2c_l4HelpPages)(W2C_CALL(w2c_l4FileText)(HELP_FILES, 8));
        W2C_CALL(w2c_l4ConfigureSides)();
        return;
    }
    if (origin != 1)
        W2C_CALL(w2c_l4ReadOptions)();
    if (whole) {
        W2C_CALL(w2c_l4Marble)(0, 0);
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        W2C_CALL(w2c_l4SetupSide)(-1, 0);
        W2C_CALL(w2c_l4SetupRating)();
        W2C_CALL(w2c_l4SetupLogo)();
        W2C_CALL(w2c_l4SetupQuote)();
    }
    l4_put(menu_locked, 0, 0);
    if (whole) {
        W2C_CALL(w2c_l4TextCentred)(0x200, 0x30, W2C_CALL(w2c_l4Text)(SETUP_TEXTS, 0));
        W2C_CALL(w2c_l4TextCentred)(0x200, 0xce, W2C_CALL(w2c_l4Text)(SETUP_TEXTS, 1));
    }
    W2C_CALL(w2c_l4UseScreen)(SETUP_SCREEN);
    W2C_CALL(w2c_l4SetupLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_openSetupEditOptions(void)
{
    W2C_CALL(w2c_l4GameOptions)();
}

void w2c_cancelSetupToStartScreen(void)
{
    W2C_CALL(w2c_l4OpenStart)(1);
}

void w2c_launchRandomMapFromSetup(const uint8_t *settings, const uint8_t *climate, const uint8_t *texts,
    const uint8_t *folder, uint8_t *set, uint8_t *scenario_climate, uint8_t *path)
{
    uint8_t title[TITLE_BYTES] = { 0 };
    uint32_t line[7];
    int16_t chosen[SETTINGS];
    for (int i = 0; i < RANDOM_LETTERS; i++)
        title[i] = (uint8_t)(W2C_CALL(w2c_l4Dice)(1, 90, 0) + ' ');
    for (int16_t i = 6; i >= 0; i--)
        line[i] = W2C_CALL(w2c_l4Text)(RANDOM_TEXTS, i);
    W2C_CALL(w2c_l4SevenTexts)(line[0], line[1], line[2], line[3], line[4], line[5], line[6]);
    W2C_CALL(w2c_l4MouseHide)();
    for (int i = 0; i < SETTINGS; i++) {
        chosen[i] = l4_word(settings, i * 2);
        if (chosen[i] == SETTING_CHANCE)
            chosen[i] = W2C_CALL(w2c_l4Dice)(1, SETTING_CHANCE, -1);
    }
    W2C_CALL(w2c_l4MakeWorld)(chosen[0], chosen[1], chosen[2], chosen[3]);
    strcpy((char *)set + SET_FOLDER, (const char *)texts);
    strcpy((char *)set + SET_NAME, (const char *)texts);
    strcpy((char *)set + SET_TITLE, (const char *)title);
    l4_put(scenario_climate, 0, l4_word(climate, 0));
    strcpy((char *)path, (const char *)folder);
    W2C_CALL(w2c_l4PrepareScenario)(0);
    W2C_CALL(w2c_l4SaveRandomMap)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_applyOptionsPresetSilent(int16_t preset, const uint8_t *presets, uint8_t *options)
{
    take_preset(presets, options, preset, GAME_OPTIONS);
    W2C_CALL(w2c_l4SetupRating)();
    W2C_CALL(w2c_l4SetupLooks)();
}

void w2c_toggleGameOptionButton(int16_t option, uint8_t *options)
{
    const int value = l4_word(options, option * 2);
    l4_put(options, option * 2, option ? !value : (value + 1) % 3);
    W2C_CALL(w2c_l4OptionsDraw)(option);
    W2C_CALL(w2c_l4OptionsLooks)();
}

void w2c_selectGameOptionsPreset(int16_t preset, const uint8_t *presets, uint8_t *options)
{
    take_preset(presets, options, preset, GAME_OPTIONS);
    W2C_CALL(w2c_l4OptionsDraw)(-1);
    W2C_CALL(w2c_l4OptionsLooks)();
}

static void back_to_setup(uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4DialogClose)();
    l4_put(menu_locked, 0, 0);
    W2C_CALL(w2c_l4OpenSetup)(0, 0, 0, SETUP_SAME_MAP);
}

void w2c_closeGameOptionsDialog(uint8_t *menu_locked)
{
    back_to_setup(menu_locked);
    W2C_CALL(w2c_l4SetupRating)();
}

void w2c_promptRenameSetupSide(const uint8_t *side, const uint8_t *scenario)
{
    W2C_CALL(w2c_l4TextInput)(0xe5, 0x8a, 0xbc, 0x16, scenario + l4_word(side, 0) * SCN_NAME_BYTES, 15, 0x80);
    W2C_CALL(w2c_l4SideLooks)();
}

void w2c_applySetupSideChanges(const uint8_t *side, const uint8_t *name, const uint8_t *portrait, uint8_t *scenario,
    uint8_t *menu_locked)
{
    strcpy((char *)scenario + l4_word(side, 0) * SCN_NAME_BYTES, (const char *)name);
    l4_put(scenario, SIDE_PICTURE + l4_word(side, 0) * 2, l4_word(portrait, 0));
    back_to_setup(menu_locked);
}

void w2c_cancelSetupSideDialog(const uint8_t *side, uint8_t *menu_locked)
{
    back_to_setup(menu_locked);
    W2C_CALL(w2c_l4SetupSide)(l4_word(side, 0), 1);
}

/* 7bab:223b / 7ee0:237b. Each option is a separate two-byte read. */
void w2c_readOptionsBlock(int16_t edition, uint8_t *options)
{
    int16_t file = W2C_CALL(w2c_l4Open)(W2C_CALL(w2c_l4FileText)(0x43, 0), 2);
    if (file < 0) return;
    int count = w2c_optionWordCount((W2cSearchEdition)edition);
    for (int i = 0; i < count; ++i)
        W2C_CALL(w2c_l4ReadInto)(file, options + 2 * i, 2);
    W2C_CALL(w2c_l4Close)(file);
}

void w2c_reloadSavedGameOptions(void)
{
    W2C_CALL(w2c_l4ReadOptions)();
    W2C_CALL(w2c_l4SetupRating)();
    W2C_CALL(w2c_l4SetupLooks)();
}

void w2c_formatCharacterFilePath(int16_t side, int16_t picture, uint8_t *path, const uint8_t *scenario,
    const uint8_t *letters, const uint8_t *extensions)
{
    /* scenario starts at its word for the side's level, 3c04:0xc0. */
    sprintf((char *)path, "CARDS\\%c%03d.%s", letters[l4_word(scenario, side * 2)],
        l4_word(scenario, SIDE_PICTURE - PICTURE_LETTER + side * 2), (const char *)extensions + (picture ? 0 : 4));
}
