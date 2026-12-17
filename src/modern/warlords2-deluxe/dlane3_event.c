#include <string.h>

#include "dlane3_calls.h"
#include "dlane3_city.h"
#include "dlane3_event.h"
#include "dlane3_info.h"
#include "dlane3_popup.h"

/* The dialog's words, and its modes. */
enum { MODE = 0, VECTORING = 2, CAN_VECTOR = 4, SHOWN = 6 };
enum { CITY_MODE = 0, HISTORY_MODE = 1, PRODUCTION_MODE = 2, VECTORING_MODE = 3, SITE_MODE = 4 };
enum { CITY = 0x157d, CITY_SIZE = 65, OWNER = 21, STANDING = 10, VIEW_ID = 11 };
enum { KEY = 5, BUTTON = 9, PRESS = 11, HOLD = 13, RIGHT_PRESS = 18, RIGHT_BUTTON = 2 };
/* A button's looks: on, off and pressed. */
enum { ON = 0, OFF = 2, PRESSED = 10 };

static const uint8_t *city_at(const uint8_t *state, const uint8_t *dialog)
{
    return state + CITY + CITY_SIZE * l3_word(dialog, SHOWN);
}

static int within(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

void w2d_handleCityProdSlotClick(int16_t slot, int16_t x, int16_t y, const uint8_t *dialog, const uint8_t *state,
    const uint8_t *tiles, const uint8_t *side, uint8_t *popup, const uint8_t *view, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *work)
{
    const uint8_t *city = city_at(state, dialog), *made = city + 22 + within(slot, 0, 4);
    const uint8_t owner[2] = {city[OWNER], (uint8_t)((int8_t)city[OWNER] < 0 ? 0xff : 0)};
    uint32_t name = L3_STATE(CITY + 4 + CITY_SIZE * l3_word(dialog, SHOWN));
    int standing = state[0x710 + tiles[224 * l3_word(city, 2) + 2 * l3_word(city, 0)]] == STANDING;
    if (!standing || (l3_word(state, 0x132) && (int8_t)city[OWNER] != l3_word(side, 0))) {
        w2d_openFloatingPopupBox(x, y, 0, popup, state, view);
        w2d_drawTwoLineInfoPopup(name, L3_DS(0x1030));  /* A picture of the city! */
    } else if ((int8_t)made[0] < 0) {
        w2d_openFloatingPopupBox(x, y, 0, popup, state, view);
        w2d_drawTwoLineInfoPopup(name, L3_DS(0x1015));  /* Info about city production */
    } else {
        w2d_drawArmyTypePopupBody((int8_t)made[0], (int8_t)made[4], (int8_t)made[8], (int8_t)made[16],
            (int8_t)made[12], x, y, popup, view, owner, abilities, ability_rects, work);
    }
}

/* Two lines of a string group, from line on. */
static void say_two(int16_t line, int16_t file, int16_t group, int16_t from)
{
    W2D_CALL(w2d_l3_setText)(line, W2D_CALL(w2d_l3_text)(file, group, from));
    W2D_CALL(w2d_l3_setText)((int16_t)(line + 1), W2D_CALL(w2d_l3_text)(file, group, (int16_t)(from + 1)));
}

void w2d_drawCityVectorHelp(int16_t which, const uint8_t *dialog, const uint8_t *files)
{
    int16_t choosing = l3_word(dialog, VECTORING), file = l3_word(files, 0);
    if (which == 0) say_two(0x25, file, 0x9c, choosing == 1 ? 2 : 0);
    else say_two(0x27, file, 0x9d, choosing == 2 ? 2 : 0);
}

/* One of the two vectoring buttons: pressed while its click is awaited, else on when it has something to change. */
static void vectoring_button(int16_t button, int pressed, int useful)
{
    if (pressed) W2D_CALL(w2d_l3_enableArea)(button);
    else W2D_CALL(w2d_l3_disableArea)(button);
    W2D_CALL(w2d_l3_setButton)(button, pressed ? PRESSED : useful ? ON : OFF);
}

static void vectoring_legal(const uint8_t *dialog, int producing)
{
    uint8_t from[8];
    int16_t count, choosing = l3_word(dialog, VECTORING);
    if (l3_word(dialog, CAN_VECTOR)) {
        W2D_CALL(w2d_l3_enableArea)(10);
        W2D_CALL(w2d_l3_setButton)(10, PRESSED);
    } else {
        W2D_CALL(w2d_l3_disableArea)(10);
        W2D_CALL(w2d_l3_setButton)(10, ON);
    }
    W2D_CALL(w2d_l3_vectorSources)(l3_word(dialog, SHOWN), from, &count);
    if (choosing < 0 || choosing > 2) return;
    vectoring_button(11, choosing == 1, producing);
    vectoring_button(12, choosing == 2, count > 0);
}

void w2d_cityDialogLegal(const uint8_t *dialog, const uint8_t *state, const uint8_t *side, const uint8_t *sides)
{
    const uint8_t *city = city_at(state, dialog);
    int16_t mode = l3_word(dialog, MODE), me = l3_word(side, 0);
    int producing = (int8_t)city[45] > 0;
    int theirs = l3_word(sides, 2 * me) <= 0 || (int8_t)city[OWNER] != me;
    /* Buttons 2 to 5 choose these modes; all but the first are for the side's own cities. */
    static const int16_t mode_of[4] = {CITY_MODE, HISTORY_MODE, PRODUCTION_MODE, VECTORING_MODE};
    if (mode == SITE_MODE)
        for (int16_t button = 2; button < 6; button++) W2D_CALL(w2d_l3_hideButton)(button);
    if (mode == CITY_MODE)
        for (int16_t area = 2; area < 6; area++) W2D_CALL(w2d_l3_enableArea)(area);
    if (mode == PRODUCTION_MODE) {
        for (int16_t area = 6; area < 10; area++) W2D_CALL(w2d_l3_enableArea)(area);
        W2D_CALL(w2d_l3_setButton)(9, producing ? ON : OFF);
    }
    if (mode == VECTORING_MODE) vectoring_legal(dialog, producing);
    if (mode == HISTORY_MODE) {
        W2D_CALL(w2d_l3_setButton)(6, ON);
        W2D_CALL(w2d_l3_setButton)(7, l3_word(state, 0x114) == 15 ? ON : OFF);
        W2D_CALL(w2d_l3_setButton)(8, ON);
    }
    for (int16_t k = 0; mode != SITE_MODE && k < 4; k++)
        W2D_CALL(w2d_l3_setButton)((int16_t)(k + 2), k && theirs ? OFF : mode == mode_of[k] ? PRESSED : ON);
    W2D_CALL(w2d_l3_enableArea)(1);
    W2D_CALL(w2d_l3_setButton)(1, ON);
    W2D_CALL(w2d_l3_refresh)();
}

static void press_button(int16_t button, const uint8_t *dialog, uint8_t *state, const uint8_t *files, uint8_t *work)
{
    switch (button) {
    case 1: w2d_closeCityDialog(state, files); break;
    case 2: w2d_switchCityDialogToInfoMode(dialog); break;
    case 3: w2d_switchCityDialogToBuildMode(dialog); break;
    case 4: w2d_switchCityDialogToProdMode(dialog); break;
    case 5: w2d_switchCityDialogToVectorMode(dialog); break;
    case 6: w2d_promptRenameCity(dialog, state, work); break;
    case 7: W2D_CALL(w2d_l3_buildDialog)(); break;
    case 8: W2D_CALL(w2d_l3_beginVectoring)(); break;
    case 9: W2D_CALL(w2d_l3_stopProduction)(); break;
    case 10: W2D_CALL(w2d_l3_holdVectoring)(2); break;
    case 11: W2D_CALL(w2d_l3_holdVectoring)(0); break;
    case 12: W2D_CALL(w2d_l3_holdVectoring)(1); break;
    default: break;
    }
}

int16_t w2d_cityDialogEvent(uint8_t *event, uint8_t *held, const uint8_t *dialog, uint8_t *state,
    const uint8_t *files, const uint8_t *side, const uint8_t *tiles, uint8_t *popup, const uint8_t *view,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *work)
{
    int16_t x = l3_word(event, 14), y = l3_word(event, 16), area;
    switch (l3_word(event, 0)) {
    case KEY:
        if (l3_word(event, 2) == 0xf1) W2D_CALL(w2d_l3_helpKey)();
        return 0;
    case BUTTON:
        press_button(l3_word(event, 2), dialog, state, files, work);
        return 0;
    case PRESS:
        if (l3_word(event, 6) != RIGHT_BUTTON || l3_word(event, 8)) {
            area = W2D_CALL(w2d_l3_areaAt)(x, y);
            l3_put(held, 0, area);
            l3_put(held, 2, l3_word(event, 6) == 1 && l3_word(event, 8) == 0 ? 1 : 2);
            if (area == 1) w2d_cityDialogMapMouse(event, l3_word(held, 2), dialog, popup, state, view, files);
            else if (area >= 6 && area < 10) W2D_CALL(w2d_l3_chooseProduction)((int16_t)(area - 6));
            else if (area >= 10 && area < 13) press_button(area, dialog, state, files, work);
            return 0;
        }
        l3_put(event, 0, RIGHT_PRESS);
        break;
    case HOLD:
        if (l3_word(held, 0) == 1) w2d_cityDialogMapMouse(event, l3_word(held, 2), dialog, popup, state, view, files);
        return 0;
    case RIGHT_PRESS:
        break;
    default:
        return 0;
    }
    area = W2D_CALL(w2d_l3_areaAt)(x, y);
    if (area == 1)
        w2d_cityDialogMapMouse(event, RIGHT_BUTTON, dialog, popup, state, view, files);
    else if (area >= 2 && area < 10)
        w2d_handleCityProdSlotClick((int16_t)(area < 6 ? area - 2 : area - 6), x, y, dialog, state, tiles, side, popup,
            view, abilities, ability_rects, work);
    else
        W2D_CALL(w2d_l3_inspectDialog)(9, event);
    return 0;
}

void w2d_cityDialogCursor(void)
{
    W2D_CALL(w2d_l3_cursor)(1);
}

void w2d_cityDialogPrePost(int16_t message, const uint8_t *dialog, const uint8_t *state, const uint8_t *side)
{
    if (message == 2) W2D_CALL(w2d_l3_help)(9);
    if (message != 16) return;
    if (l3_word(dialog, MODE) == CITY_MODE) {
        W2D_CALL(w2d_l3_drawCityDialog)(1);
        w2d_drawCityStrategicMapMode(dialog);
    } else if (l3_word(dialog, MODE) != SITE_MODE) {
        if ((int8_t)city_at(state, dialog)[OWNER] != l3_word(side, 0)) w2d_switchCityDialogToInfoMode(dialog);
        w2d_drawCityStrategicMapMode(dialog);
    }
    W2D_CALL(w2d_l3_notifyView)();
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_cityDialogDraw(void)
{
}

void w2d_cityDialogMapMouse(const uint8_t *event, int16_t button, const uint8_t *dialog, uint8_t *popup,
    const uint8_t *state, const uint8_t *view, const uint8_t *files)
{
    int16_t x = l3_word(event, 14), y = l3_word(event, 16);
    if (button != RIGHT_BUTTON) {
        x = (int16_t)within((int16_t)(x - 20) / 2, 0, 112);
        y = (int16_t)within((int16_t)(y - 20) / 2, 0, 156);
    }
    w2d_handleCityStrategicMapClick(x, y, button, dialog, popup, state, view, files);
}

void w2d_promptRenameCity(const uint8_t *dialog, uint8_t *state, uint8_t *text)
{
    int16_t shown = l3_word(dialog, SHOWN);
    char *name = (char *)state + CITY + 4 + CITY_SIZE * shown;
    strcpy((char *)text, name);
    if (W2D_CALL(w2d_l3_askText)(L3_DS(0x104c), L3_DS(0x1058), L3_DS(0x106e), text, 1, 15, 128)) {
        strcpy(name, (const char *)text);
        W2D_CALL(w2d_l3_cityRenamed)(shown);
        W2D_CALL(w2d_l3_cityEvent)(l3_word(state, 0x110), shown, 4);
    }
    memset(text, 0, 16);
    w2d_switchCityDialogToBuildMode(dialog);
}

void w2d_refreshSiteDialog(int16_t site, const uint8_t *dialog)
{
    int again = W2D_CALL(w2d_l3_viewId)() == VIEW_ID && site == l3_word(dialog, SHOWN)
        && l3_word(dialog, MODE) == SITE_MODE;
    if (again) W2D_CALL(w2d_l3_drawCityDialog)(1);
    else if (W2D_CALL(w2d_l3_viewId)() != VIEW_ID || l3_word(dialog, MODE) != SITE_MODE) return;
    w2d_drawCityStrategicMapMode(dialog);
    W2D_CALL(w2d_l3_notifyView)();
    W2D_CALL(w2d_l3_refresh)();
}

void w2d_tellCityLoss(int16_t city, int16_t what, const uint8_t *dialog)
{
    /* This city has been attacked!, razed!, pillaged!, sacked!, altered! */
    static const uint16_t message[] = {0x1078, 0x10cd, 0x1095, 0x10b2, 0x10e7};
    if (W2D_CALL(w2d_l3_viewId)() == VIEW_ID && city == l3_word(dialog, SHOWN) && l3_word(dialog, MODE) != SITE_MODE) {
        if (what >= 0 && what <= 4) W2D_CALL(w2d_l3_messageAt)(L3_DS(message[what]), 0, 0);
    } else if (W2D_CALL(w2d_l3_viewId)() == VIEW_ID && l3_word(dialog, MODE) != SITE_MODE) {
        w2d_drawCityStrategicMapMode(dialog);
    }
}
