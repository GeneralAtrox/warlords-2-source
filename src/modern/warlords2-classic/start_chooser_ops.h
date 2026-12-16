#ifndef WARLORDS2_CLASSIC_START_CHOOSER_OPS_H
#define WARLORDS2_CLASSIC_START_CHOOSER_OPS_H

#include <stdint.h>

/* What the buttons of the first screen and of the scenario chooser do (7f77, WARLORD2.EXE 1.02) in block form. */

/* 7f77:0512: Moves a slider to the mouse, in eight steps; the first press only switches a feature on. */
void w2c_adjustRandomTerrainSlider(int16_t slider, uint8_t *settings, uint8_t *chosen, const uint8_t *places,
    uint8_t *work);
/* 7f77:0571: Leaves a feature to chance. */
void w2c_disableRandomTerrainFeature(int16_t slider, uint8_t *chosen);
/* 7f77:05e3: Loads a saved game. */
void w2c_startScreenLoadGameButton(void);
/* 7f77:05f5: Chooses a random world. */
void w2c_startScreenRandomMapButton(uint8_t *random_map);
/* 7f77:060f: Goes on to the setup screen. */
void w2c_startScreenContinueToSetup(uint8_t *first_screen, const uint8_t *random_map);
/* 7f77:063a: The next terrain set. */
void w2c_cycleRandomMapClimate(uint8_t *climate);
/* 7f77:0661: Shows or hides the new world's map. */
void w2c_toggleRandomMapPreview(uint8_t *hidden);
/* 7f77:067c: Takes a scenario, or none for a negative number, and goes back to the first screen. */
void w2c_applyChosenScenarioSlot(int16_t slot, const uint8_t *folder, const uint8_t *slash, uint8_t *path,
    uint8_t *current, uint8_t *random_map);
/* 7f77:0953: Closes the chooser and frees its lists. */
void w2c_closeChooserDialog(const uint8_t *numbers, const uint8_t *names, const uint8_t *rows,
    uint8_t *menu_locked);
/* 7f77:0b40: Puts the light on a line that holds a scenario. */
void w2c_selectChooserRow(int16_t row, uint8_t **rows, uint8_t *light, uint8_t *picked);
/* 7f77:0b7e: Takes the scenario under the light. */
void w2c_confirmChooserDialog(const uint8_t *picked);
/* 7f77:0b90: Keeps the scenario there was. */
void w2c_cancelChooserDialog(void);

#endif
