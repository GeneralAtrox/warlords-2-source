/* Choosing and keeping the options of a random scenario (W2.EXE 2.2.4, a304). */
#include "dlane16_dialog.h"
#include "combat.h"
#include <ctype.h>

/* Event words: kind, message, and behind them the mouse button (a long) and position. */
enum { EVENT_KIND, EVENT_MESSAGE, EVENT_BUTTON = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { KIND_KEY = 5, KIND_BUTTON = 9, KIND_PRESS = 11, KIND_DRAG = 13, KIND_STRING = 14, KIND_HELP = 18, KEY_HELP = 0xf1 };
#define OPTIONS_FILE RANDMAP_DATA(0x2514)  /* "random.opt"; the write uses its own copy at 2595 */

/* A map size: its slider for the cities has SCALE pixels a city, from LEAST to MOST. */
static void chooseSize(uint8_t *dialog, int size)
{
    static const int16_t scale[3] = {6, 2, 2}, least[3] = {18, 27, 47}, most[3] = {35, 80, 100};
    randPut(dialog, RANDMAP_SIZE, size);
    randPut(dialog, RANDMAP_VALUE + 2 * SLIDER_CITIES, randWord(dialog, RANDMAP_SIZE_CITIES + 2 * size));
    randPut(dialog, RANDMAP_SHOWN + 2 * SLIDER_CITIES, 0);
    randPut(dialog, RANDMAP_SCALE, scale[size]);
    randPut(dialog, RANDMAP_LEAST, least[size]);
    randPut(dialog, RANDMAP_MOST, most[size]);
}

/* a304:00f6. The built-in options, then the player's last ones when random.opt is there. */
void w2d_initRandmap(uint8_t *dialog, const uint8_t *network)
{
    for (int i = 0; i < SLIDERS; ++i) {
        randPut(dialog, RANDMAP_RANDOM + 2 * i, 0);
        randPut(dialog, RANDMAP_SHOWN + 2 * i, 0);
    }
    randPut(dialog, RANDMAP_SIZE_CITIES, 25);
    randPut(dialog, RANDMAP_SIZE_CITIES + 2, 50);
    randPut(dialog, RANDMAP_SIZE_CITIES + 4, 80);
    chooseSize(dialog, 2);
    randPut(dialog, RANDMAP_SWITCH, 0);
    randPut(dialog, RANDMAP_VALUE, 11);
    randPut(dialog, RANDMAP_VALUE + 2, 11);
    randPut(dialog, RANDMAP_VALUE + 6, 15);
    randPut(dialog, RANDMAP_PIXEL, 0);
    strcpy((char *)dialog + RANDMAP_ARMIES, "erythea");
    strcpy((char *)dialog + RANDMAP_CITIES, "erythea");
    strcpy((char *)dialog + RANDMAP_SHIELDS, "erythea");
    strcpy((char *)dialog + RANDMAP_TERRAIN, "grass");
    int16_t file = W2D_CALL(w2d_l16_openFile)(OPTIONS_FILE, 0x8001);
    if (file >= 0) {
        W2D_CALL(w2d_l16_readOptions)(file, dialog + RANDMAP_OPTIONS, RANDMAP_OPTION_BYTES);
        W2D_CALL(w2d_l16_closeFile)(file);
    }
    strcpy((char *)dialog + RANDMAP_OPTIONS, *network ? "NetRand" : "Random");
}

static void openChooser(int16_t button, uint8_t *dialog, const uint8_t *network, uint8_t *record)
{
    if (!*network) W2D_CALL(w2d_l16_finishStre)();
    if (button == 3) W2D_CALL(w2d_l16_chooseTerrain)(dialog + RANDMAP_TERRAIN);
    if (button == 4) W2D_CALL(w2d_l16_chooseArmies)(dialog + RANDMAP_ARMIES);
    if (button == 5) W2D_CALL(w2d_l16_chooseCities)(dialog + RANDMAP_CITIES);
    if (button == 6) W2D_CALL(w2d_l16_chooseShields)(dialog + RANDMAP_SHIELDS);
    w2d_randmapSets(dialog, record);
}

static void pressButton(int16_t button, uint8_t *dialog, const uint8_t *network, uint32_t *seed, uint8_t *record)
{
    if (button < 1 || button > 15) return;
    if (button == 1) {
        w2d_startRandmap(dialog, seed);
        return;
    }
    if (button == 2) {
        dialog[RANDMAP_DONE] = 1;
        W2D_CALL(w2d_l16_closeDialog)();
        return;
    }
    if (button <= 6) {
        openChooser(button, dialog, network, record);
        return;
    }
    if (button <= 10) {
        randPut(dialog, RANDMAP_RANDOM + 2 * (button - 7), 1);
        randPut(dialog, RANDMAP_SHOWN + 2 * (button - 7), 0);
        W2D_CALL(w2d_l16_setButton)(button, BUTTON_LIT);
    } else if (button <= 13) chooseSize(dialog, button - 11);
    else randPut(dialog, RANDMAP_SWITCH, button == 14);
    W2D_CALL(w2d_l16_notifyView)();
}

static void help(const int16_t *event, const uint8_t *network)
{
    int16_t area = W2D_CALL(w2d_l16_areaAt)(event[EVENT_X], event[EVENT_Y]);
    if (!*network) W2D_CALL(w2d_l16_finishStre)();
    if (area >= 1 && area <= SLIDERS)
        W2D_CALL(w2d_l16_openHelp)(RANDMAP_DIALOG, (int16_t)(area + 100), event[EVENT_X], event[EVENT_Y]);
    else W2D_CALL(w2d_l16_viewHelp)(RANDMAP_DIALOG, (const uint8_t *)event);
}

/* A press picks the slider under the mouse, a drag keeps it. */
static void moveSlider(const int16_t *event, uint8_t *dialog)
{
    if (event[EVENT_KIND] != KIND_DRAG)
        randPut(dialog, RANDMAP_AREA, W2D_CALL(w2d_l16_areaAt)(event[EVENT_X], event[EVENT_Y]));
    int16_t area = randWord(dialog, RANDMAP_AREA), pixel = (int16_t)(event[EVENT_X] - SLIDER_LEFT);
    if (area < 1 || area > SLIDERS || !w2d_setRandmapSlider(area, pixel < 0 ? 0 : pixel, dialog)) return;
    w2d_drawRandmap(dialog);
    W2D_CALL(w2d_l16_refresh)();
}

/* a304:053b, with its jump tables up to 0843. typed is the edit line, ds:0xa81a. Always 0. */
int16_t w2d_randmapEvent(int16_t *event, uint8_t *dialog, const uint8_t *network, const uint8_t *typed, uint32_t *seed,
                         uint8_t *record)
{
    int16_t kind = event[EVENT_KIND];
    if (kind == KIND_KEY && event[EVENT_MESSAGE] == KEY_HELP) W2D_CALL(w2d_l16_helpTopics)();
    if (kind == KIND_STRING) {
        strcpy((char *)dialog + RANDMAP_OPTIONS, (const char *)typed);
        if (!dialog[RANDMAP_DONE]) w2d_startRandmap(dialog, seed);
    }
    if (kind == KIND_BUTTON) pressButton(event[EVENT_MESSAGE], dialog, network, seed, record);
    if ((kind == KIND_BUTTON || kind == KIND_PRESS) && event[EVENT_BUTTON] == 2 && event[EVENT_BUTTON + 1] == 0)
        kind = event[EVENT_KIND] = KIND_HELP;
    if (kind == KIND_HELP) help(event, network);
    if (kind == KIND_BUTTON || kind == KIND_PRESS || kind == KIND_DRAG) moveSlider(event, dialog);
    return 0;
}

/* a304:08a1. Whether anything is to be redrawn: not while the same number stays chosen. */
int16_t w2d_setRandmapSlider(int16_t area, int16_t pixel, uint8_t *dialog)
{
    static const int16_t least[SLIDERS] = {5, 5, 0, 9}, most[SLIDERS] = {18, 18, 0, 22};
    if (area >= 1 && area <= SLIDERS) {
        int i = area - 1, cities = i == SLIDER_CITIES;
        int16_t value = (int16_t)(pixel / (cities ? randWord(dialog, RANDMAP_SCALE) : 8) +
                                  (cities ? randWord(dialog, RANDMAP_LEAST) : least[i]));
        int16_t limit = cities ? randWord(dialog, RANDMAP_MOST) : most[i];
        if (value > limit) value = limit;
        randPut(dialog, RANDMAP_VALUE + 2 * i, value);
        if (!randWord(dialog, RANDMAP_RANDOM + 2 * i) && value == randWord(dialog, RANDMAP_SHOWN + 2 * i)) return 0;
        randPut(dialog, RANDMAP_RANDOM + 2 * i, 0);
        randPut(dialog, RANDMAP_SHOWN + 2 * i, 0);
        W2D_CALL(w2d_l16_setButton)((int16_t)(area + 6), BUTTON_UP);
    }
    randPut(dialog, RANDMAP_PIXEL, pixel > SLIDER_LAST ? SLIDER_LAST : pixel);
    return 1;
}

/* a304:0bc5 */
void w2d_saveRandmapOptions(const uint8_t *dialog)
{
    int16_t file = W2D_CALL(w2d_l16_openFile)(RANDMAP_DATA(0x2595), 0x8302);
    if (file < 0) return;
    W2D_CALL(w2d_l16_writeFile)(file, dialog + RANDMAP_OPTIONS, RANDMAP_OPTION_BYTES);
    W2D_CALL(w2d_l16_closeFile)(file);
}

/* a304:0bf9. The surprises are rolled after the options are kept, so random.opt stays a surprise. */
void w2d_startRandmap(uint8_t *dialog, uint32_t *seed)
{
    dialog[RANDMAP_DONE] = 1;
    W2D_CALL(w2d_l16_closeDialog)();
    if (!dialog[RANDMAP_OPTIONS]) {
        W2D_CALL(w2d_l16_say)(RANDMAP_DATA(0x25a0), 0, 0);  /* "You must type a name for the random scenario." */
        return;
    }
    w2d_saveRandmapOptions(dialog);
    int16_t least = randWord(dialog, RANDMAP_LEAST), range = (int16_t)(randWord(dialog, RANDMAP_MOST) - least);
    for (int i = 0; i < SLIDERS; ++i) {
        if (!randWord(dialog, RANDMAP_RANDOM + 2 * i)) continue;
        randPut(dialog, RANDMAP_VALUE + 2 * i, i == SLIDER_CITIES ? w2d_xDice(seed, 1, range, least)
                                                                  : w2d_xDice(seed, 1, 13, i == 3 ? 9 : 5));
    }
    for (uint8_t *at = dialog + RANDMAP_OPTIONS; *at; ++at) *at = (uint8_t)tolower(*at);
    W2D_CALL(w2d_l16_sendData)(0x3d, dialog + RANDMAP_OPTIONS, RANDMAP_OPTION_BYTES);
}
