#include "start_chooser_ops.h"
#include "lane4_calls.h"
#include <string.h>

#define SCENARIO_RECORD 0x31255d64u /* ds:0x5d64 */
#define CHOOSER_PICTURE 0x31252a0eu /* ds:0x2a0e */
enum { SLIDER_STEPS = 7, PLACE_BYTES = 8, WHOLE_PANEL = -1, CLIMATE_LINE = 4, PREVIEW_LINE = 5, SPEECH_HELLO = 0 };

static void redraw_panel(int16_t line)
{
    W2C_CALL(w2c_l4Panel)(line);
    W2C_CALL(w2c_l4StartLooks)();
}

void w2c_adjustRandomTerrainSlider(int16_t slider, uint8_t *settings, uint8_t *chosen, const uint8_t *places,
    uint8_t *work)
{
    if (l4_word(chosen, slider * 2)) {
        const uint8_t *place = places + slider * PLACE_BYTES;
        W2C_CALL(w2c_l4MouseAt)(work);
        l4_put(settings, slider * 2,
            (int16_t)((l4_word(work, 0) - l4_word(place, 0)) * SLIDER_STEPS) / l4_word(place, 4));
        memset(work, 0, 4);
    } else
        l4_put(chosen, slider * 2, 1);
    redraw_panel(slider);
}

void w2c_disableRandomTerrainFeature(int16_t slider, uint8_t *chosen)
{
    l4_put(chosen, slider * 2, 0);
    redraw_panel(slider);
}

void w2c_startScreenLoadGameButton(void)
{
    W2C_CALL(w2c_l4LoadSaved)();
    W2C_CALL(w2c_l4Palette)(1);
}

void w2c_startScreenRandomMapButton(uint8_t *random_map)
{
    l4_put(random_map, 0, 1);
    W2C_CALL(w2c_l4Panel)(WHOLE_PANEL);
    W2C_CALL(w2c_l4StartTitle)();
    W2C_CALL(w2c_l4StartLooks)();
}

void w2c_startScreenContinueToSetup(uint8_t *first_screen, const uint8_t *random_map)
{
    l4_put(first_screen, 0, 0);
    if (l4_word(random_map, 0))
        W2C_CALL(w2c_l4PlaySpeech)(SPEECH_HELLO);
    W2C_CALL(w2c_l4OpenSetup)(1, 1, 1, 0);
}

void w2c_cycleRandomMapClimate(uint8_t *climate)
{
    l4_put(climate, 0, (l4_word(climate, 0) + 1) % W2C_CALL(w2c_l4TerrainSets)());
    redraw_panel(CLIMATE_LINE);
}

void w2c_toggleRandomMapPreview(uint8_t *hidden)
{
    l4_put(hidden, 0, !l4_word(hidden, 0));
    redraw_panel(PREVIEW_LINE);
}

void w2c_applyChosenScenarioSlot(int16_t slot, const uint8_t *folder, const uint8_t *slash, uint8_t *path,
    uint8_t *current, uint8_t *random_map)
{
    if (slot >= 0) {
        W2C_CALL(w2c_l4ReadScenario)(slot, SCENARIO_RECORD);
        strcpy((char *)path, (const char *)folder);
        strcat((char *)path, (const char *)slash);
        l4_put(current, 0, slot);
        l4_put(random_map, 0, 0);
    }
    W2C_CALL(w2c_l4OpenStart)(0);
}

void w2c_closeChooserDialog(const uint8_t *numbers, const uint8_t *names, const uint8_t *rows, uint8_t *menu_locked)
{
    W2C_CALL(w2c_l4Free)(l4_long(numbers, 0));
    W2C_CALL(w2c_l4Free)(l4_long(names, 0));
    W2C_CALL(w2c_l4Free)(l4_long(rows, 0));
    W2C_CALL(w2c_l4BoxFree)(CHOOSER_PICTURE);
    W2C_CALL(w2c_l4DialogClose)();
    l4_put(menu_locked, 0, 0);
}

void w2c_selectChooserRow(int16_t row, uint8_t **rows, uint8_t *light, uint8_t *picked)
{
    if (l4_word(*rows, row * 2) >= 0) {
        l4_put(light, 0, row);
        W2C_CALL(w2c_l4ChooserRows)();
        l4_put(picked, 0, l4_word(*rows, row * 2));
        W2C_CALL(w2c_l4ChooserInfo)(1);
    }
    W2C_CALL(w2c_l4ChooserLooks)();
}

void w2c_confirmChooserDialog(const uint8_t *picked)
{
    W2C_CALL(w2c_l4CloseChooser)();
    W2C_CALL(w2c_l4ApplyScenario)(l4_word(picked, 0));
}

void w2c_cancelChooserDialog(void)
{
    W2C_CALL(w2c_l4CloseChooser)();
    W2C_CALL(w2c_l4ApplyScenario)(-1);
}
