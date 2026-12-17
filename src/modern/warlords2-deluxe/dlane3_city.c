#include "dlane3_calls.h"
#include "dlane3_city.h"
#include "dlane3_popup.h"

/* The dialog's words, and its modes. */
enum { MODE = 0, VECTORING = 2, SHOWN = 6, SHOWN_X = 8, SHOWN_Y = 10, MAKES = 12 };
enum { CITY_MODE = 0, HISTORY_MODE = 1, PRODUCTION_MODE = 2, VECTORING_MODE = 3, SITE_MODE = 4 };
enum { CITY = 0x157d, CITY_SIZE = 65, SITE = 0x811, SITE_SIZE = 31, TUTORIAL = 0x12e, TOLD = 0x134, ANY_SIDE = 14 };

/* A message of the tutorial, once. */
static void tell(uint8_t *state, const uint8_t *files, uint8_t told, int16_t line)
{
    if (state[TOLD] & told) return;
    state[TOLD] |= told;
    W2D_CALL(w2d_l3_tutorial)(6, W2D_CALL(w2d_l3_text)(l3_word(files, 2), 0x19, line));
}

void w2d_openCityDialog(int16_t mode, int16_t x, int16_t y, uint8_t *dialog, uint8_t *state, const uint8_t *opened,
    const uint8_t *side, const uint8_t *sides, const uint8_t *files)
{
    int16_t me = l3_word(side, 0), shown;
    l3_put(dialog, VECTORING, 0);
    if (mode == SITE_MODE) shown = W2D_CALL(w2d_l3_nearestSite)(x, y, 1);
    else shown = W2D_CALL(w2d_l3_nearestCity)(x, y, mode == CITY_MODE ? ANY_SIDE : me, 1);
    if (shown == -1) return;
    if (l3_word(dialog, MODE) == mode && l3_word(dialog, SHOWN) == shown && l3_word(opened, 0) > 0
        && mode != HISTORY_MODE) {
        W2D_CALL(w2d_l3_notifyView)();
        return;
    }
    l3_put(dialog, SHOWN, shown);
    const uint8_t *at = mode == SITE_MODE ? state + SITE + SITE_SIZE * shown : state + CITY + CITY_SIZE * shown;
    if (mode != SITE_MODE && mode != CITY_MODE) l3_put(dialog, MAKES, (int8_t)at[45] > 0 ? (int8_t)at[44] : -1);
    l3_put(dialog, SHOWN_X, l3_word(at, 0));
    l3_put(dialog, SHOWN_Y, l3_word(at, 2));
    if (shown < 0) return;
    l3_put(dialog, MODE, mode);
    W2D_CALL(w2d_l3_drawCityDialog)(1);
    w2d_drawCityStrategicMapMode(dialog);
    W2D_CALL(w2d_l3_notifyView)();
    if (l3_word(state, TUTORIAL) == 0) return;
    tell(state, files, 2, 1);
    if (l3_word(sides, 2 * me) >= 2) tell(state, files, 0x20, 6);
}

void w2d_closeCityDialog(uint8_t *state, const uint8_t *files)
{
    W2D_CALL(w2d_l3_closeDialog)();
    W2D_CALL(w2d_l3_redrawMain)(1, 1, 1);
    if (l3_word(state, TUTORIAL)) tell(state, files, 4, 2);
}

/* The dialog in another mode, for the same square. */
static void switch_to(int16_t mode, const uint8_t *dialog)
{
    if (l3_word(dialog, MODE) != mode) w2d_clearCityDialogTexts(dialog);
    W2D_CALL(w2d_l3_openCityDialog)(mode, l3_word(dialog, SHOWN_X), l3_word(dialog, SHOWN_Y));
}

void w2d_switchCityDialogToInfoMode(const uint8_t *dialog)
{
    switch_to(CITY_MODE, dialog);
}

void w2d_switchCityDialogToSitesMode(const uint8_t *dialog)
{
    W2D_CALL(w2d_l3_openCityDialog)(SITE_MODE, l3_word(dialog, SHOWN_X), l3_word(dialog, SHOWN_Y));
}

void w2d_switchCityDialogToProdMode(const uint8_t *dialog)
{
    switch_to(PRODUCTION_MODE, dialog);
}

void w2d_switchCityDialogToVectorMode(const uint8_t *dialog)
{
    switch_to(VECTORING_MODE, dialog);
}

void w2d_switchCityDialogToBuildMode(const uint8_t *dialog)
{
    switch_to(HISTORY_MODE, dialog);
}

/* Empties lines of the dialog; each line has its own empty text, from empty on. */
static void empty_lines(int16_t first, int16_t last, uint16_t empty)
{
    while (first <= last) W2D_CALL(w2d_l3_setTextAt)(first++, L3_DS(empty++));
}

void w2d_clearCityDialogTexts(const uint8_t *dialog)
{
    switch (l3_word(dialog, MODE)) {
    case CITY_MODE:
        empty_lines(7, 12, 0xff3);
        for (int16_t area = 2; area < 6; area++) W2D_CALL(w2d_l3_disableArea)(area);
        break;
    case HISTORY_MODE:
        empty_lines(13, 21, 0x100c);
        for (int16_t button = 6; button < 9; button++) W2D_CALL(w2d_l3_hideButton)(button);
        break;
    case PRODUCTION_MODE:
        empty_lines(22, 22, 0xff9);
        empty_lines(24, 25, 0xffa);
        empty_lines(23, 23, 0xffc);
        empty_lines(26, 32, 0xffd);
        for (int16_t area = 6; area < 10; area++) W2D_CALL(w2d_l3_disableArea)(area);
        W2D_CALL(w2d_l3_hideButton)(9);
        break;
    case VECTORING_MODE:
        empty_lines(33, 40, 0x1004);
        for (int16_t button = 10; button < 13; button++) {
            W2D_CALL(w2d_l3_hideButton)(button);
            W2D_CALL(w2d_l3_disableArea)(button);
        }
        break;
    case SITE_MODE:
        empty_lines(2, 6, 0xfee);
        break;
    default:
        break;
    }
    W2D_CALL(w2d_l3_refreshRect)(0xf5, 0x32, 0x208, 0x11d);
}

void w2d_drawCityStrategicMapMode(const uint8_t *dialog)
{
    switch (l3_word(dialog, MODE)) {
    case CITY_MODE:
    case HISTORY_MODE:
        W2D_CALL(w2d_l3_mapBox)(1, 1, 0, 0);
        W2D_CALL(w2d_l3_mapCities)(0, 0, l3_word(dialog, SHOWN));
        W2D_CALL(w2d_l3_mapShow)(0, 0);
        break;
    case SITE_MODE:
        W2D_CALL(w2d_l3_mapSites)(0, 0, l3_word(dialog, SHOWN));
        W2D_CALL(w2d_l3_mapShow)(0, 0);
        break;
    case PRODUCTION_MODE:
    case VECTORING_MODE:
        W2D_CALL(w2d_l3_vectorMap)();
        break;
    default:
        break;
    }
}

void w2d_handleCityStrategicMapClick(int16_t x, int16_t y, int16_t button, const uint8_t *dialog, uint8_t *popup,
    const uint8_t *state, const uint8_t *view, const uint8_t *files)
{
    /* The line of string group 0x7b that tells what the map is for in each mode; the next line goes with it. */
    static const int16_t about[] = {0, 0, 4, 6, 2};
    int16_t mode = l3_word(dialog, MODE);
    if (mode < CITY_MODE || mode > SITE_MODE) return;
    if (button == 2) {
        w2d_openFloatingPopupBox(x, y, 0, popup, state, view);
        uint32_t line = W2D_CALL(w2d_l3_text)(l3_word(files, 0), 0x7b, (int16_t)(about[mode] + 1));
        w2d_drawTwoLineInfoPopup(W2D_CALL(w2d_l3_text)(l3_word(files, 0), 0x7b, about[mode]), line);
    } else if (mode == PRODUCTION_MODE) {
        W2D_CALL(w2d_l3_clickProduction)(x, y, button);
    } else if (mode == VECTORING_MODE) {
        W2D_CALL(w2d_l3_clickVectoring)(x, y, button);
    } else {
        W2D_CALL(w2d_l3_openCityDialog)(mode, x, y);
    }
}
