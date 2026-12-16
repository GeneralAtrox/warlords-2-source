#include "lane6_city.h"
#include "lane6_city_ops.h"
#include "lane6_calls.h"

#include <string.h>

/* The city dialog's opening, buttons and clicks (7204, WARLORD2.EXE 1.02). W3 0.10b: War3/Citydlg.cpp. */

enum { CD_SUB = 0xe, CD_VECTOR = 0x18, SITE_BYTES = 31 };
enum { CITY_X = 0, CITY_Y = 2, CITY_SIDE = 0x15, CITY_SLOTS = L6_CITY_TYPES, CITY_VECTORING = 0x2d, CITY_VECTOR_TO = 0x2c };
enum { BUTTON_MAP = 0xc1, BUTTON_SIDE = 0xc5, BUTTON_BUY = 0xc9, BUTTON_VECTOR = 0xd2 };

static const uint8_t *city_of(const uint8_t *cities, int index)
{
    return cities + (int16_t)(L6_CITY_BYTES * index);
}

/* A click on the map of the dialog: the pop-up when the right button is pressed, else the dialog or vector follows.
 * The mouse place is the original's local; the scratch is cleared on leaving, as in every checked rebuild. */
static void click_on_map(int16_t x, int16_t y, int16_t button, const uint8_t *state, uint8_t *hint, uint8_t *mouse)
{
    int16_t mode = l6_word(state, L6_CD_MODE);
    int first;
    W2C_CALL(w2c_l6MouseAt)(mouse);
    if ((uint16_t)mode > 4) return;
    switch (mode) {
    case 2:
        if (button != 2 || l6_word(hint, 0)) {
            W2C_CALL(w2c_l6CoSetDest)(x, y, button);
            return;
        }
        first = 4;
        break;
    case 3:
        if (button != 2 || l6_word(hint, 0)) {
            W2C_CALL(w2c_l6CoMapClick)(x, y, button);
            return;
        }
        first = 6;
        break;
    default:
        if (button != 2 || l6_word(hint, 0)) {
            W2C_CALL(w2c_l6CityDialog)(mode, x, y);
            return;
        }
        first = mode == 4 ? 2 : 0;
        break;
    }
    W2C_CALL(w2c_l6CoHint)(l6_word(mouse, 0), l6_word(mouse, 2), 0);
    uint32_t second = W2C_CALL(w2c_l6Text)(0x7a, (int16_t)(first + 1));
    uint32_t title = W2C_CALL(w2c_l6Text)(0x7a, (int16_t)first);
    W2C_CALL(w2c_l6CoPopup)(title, second);
    l6_put(hint, 0, 1);
}

void w2c_handleCityStrategicMapClick(int16_t x, int16_t y, int16_t button, const uint8_t *state, uint8_t *hint,
    uint8_t *mouse)
{
    click_on_map(x, y, button, state, hint, mouse);
    memset(mouse, 0, 4);
}

/* A click on one of the production slots: what the slot builds, or why there is nothing to show. */
void w2c_handleCityProdSlotClick(int16_t x, int16_t y, uint8_t *hint, const uint8_t *state, uint8_t *side,
    const uint8_t *flag, const uint8_t *tiles, const uint8_t *map, const uint8_t *cities)
{
    if (l6_word(hint, 0)) return;
    int slot = (int16_t)(x - 0x134) / 0x38;
    if (slot < 0) slot = 0;
    if (slot >= 4) slot = 4;
    int16_t index = l6_word(state, L6_CD_CITY);
    const uint8_t *city = city_of(cities, index);
    uint32_t name = L6_SCENARIO(0x1581 + L6_CITY_BYTES * index);
    if (tiles[map[(int16_t)(l6_word(city, CITY_Y) * 0xe0 + l6_word(city, CITY_X) * 2)]] == 10
        && (l6_word(flag, 0) == 0 || (int8_t)city[CITY_SIDE] == l6_word(side, 0))) {
        if ((int8_t)city[CITY_SLOTS + slot] >= 0) {
            int16_t kept = l6_word(side, 0);
            l6_put(side, 0, (int8_t)city[CITY_SIDE]);
            W2C_CALL(w2c_l6CoArmyInfo)((int8_t)city[CITY_SLOTS + slot], (int8_t)city[CITY_SLOTS + 4 + slot],
                (int8_t)city[CITY_SLOTS + 8 + slot], (int8_t)city[CITY_SLOTS + 16 + slot],
                (int8_t)city[CITY_SLOTS + 12 + slot], x, y);
            l6_put(side, 0, kept);
            l6_put(hint, 0, 1);
            return;
        }
        W2C_CALL(w2c_l6CoHint)(x, y, 0);
        W2C_CALL(w2c_l6CoPopup)(name, L6_DS(0xfcc));
    } else {
        W2C_CALL(w2c_l6CoHint)(x, y, 0);
        W2C_CALL(w2c_l6CoPopup)(name, L6_DS(0xfe7));
    }
    l6_put(hint, 0, 1);
}

/* Which of the dialog's buttons are on view, disabled or marked. The look of a button: 0 pressed, 1 shown, 2 grey. */
void w2c_setCityDialogLooks(const uint8_t *state, const uint8_t *side, const uint8_t *counts, const uint8_t *cities)
{
    int16_t mode = l6_word(state, L6_CD_MODE), mine = l6_word(side, 0);
    const uint8_t *city = city_of(cities, l6_word(state, L6_CD_CITY));
    int looks[4] = {1, 1, 1, 1};
    int vectoring = (int8_t)city[CITY_VECTORING] > 0;
    int16_t list_count;
    uint64_t list;
    if (mode == 0) W2C_CALL(w2c_l6EnableArea)(0xe);
    else W2C_CALL(w2c_l6DisableArea)(0xe);
    if (mode == 4) {
        for (int i = 0; i < 4; ++i) W2C_CALL(w2c_l6Hide)((int16_t)(BUTTON_MAP + i));
    } else if (mode >= 0 && mode <= 3) {
        looks[mode] = 0;
    }
    if (l6_word(counts, 2 * mine) <= 0 || (int8_t)city[CITY_SIDE] != mine) looks[1] = looks[2] = looks[3] = 2;
    if (mode == 2) {
        for (int i = 0; i < 4; ++i) W2C_CALL(w2c_l6SetLook)((int16_t)(BUTTON_SIDE + i), 1);
        W2C_CALL(w2c_l6SetLook)(BUTTON_BUY, 1);
        W2C_CALL(w2c_l6RedrawLook)(0xca, vectoring ? 1 : 2);
        W2C_CALL(w2c_l6Hide)(0xc0);
    } else {
        W2C_CALL(w2c_l6SetLook)(0xc0, 1);
        W2C_CALL(w2c_l6Hide)(BUTTON_BUY);
        W2C_CALL(w2c_l6Hide)(0xca);
        for (int i = 0; i < 4; ++i) W2C_CALL(w2c_l6Hide)((int16_t)(BUTTON_SIDE + i));
    }
    if (mode == 3) {
        int16_t sub = l6_word(state, CD_SUB);
        if (l6_word(state, L6_CD_ALL)) {
            W2C_CALL(w2c_l6RedrawLook)(0xd8, 1);
            W2C_CALL(w2c_l6Hide)(0xd4);
        } else {
            W2C_CALL(w2c_l6RedrawLook)(0xd4, 1);
            W2C_CALL(w2c_l6Hide)(0xd8);
        }
        W2C_CALL(w2c_l6VectoringTo)(l6_word(state, L6_CD_CITY), &list, &list_count);
        if (sub == 0) {
            W2C_CALL(w2c_l6RedrawLook)(BUTTON_VECTOR, vectoring ? 1 : 2);
            W2C_CALL(w2c_l6RedrawLook)(0xd3, list_count > 0 ? 1 : 2);
            W2C_CALL(w2c_l6Hide)(0xd6);
            W2C_CALL(w2c_l6Hide)(0xd7);
        } else if (sub == 1) {
            W2C_CALL(w2c_l6RedrawLook)(0xd6, 1);
            W2C_CALL(w2c_l6RedrawLook)(0xd3, list_count > 0 ? 1 : 2);
            W2C_CALL(w2c_l6Hide)(BUTTON_VECTOR);
            W2C_CALL(w2c_l6Hide)(0xd7);
        } else if (sub == 2) {
            W2C_CALL(w2c_l6RedrawLook)(BUTTON_VECTOR, vectoring ? 1 : 2);
            W2C_CALL(w2c_l6RedrawLook)(0xd7, 1);
            W2C_CALL(w2c_l6Hide)(0xd6);
            W2C_CALL(w2c_l6Hide)(0xd3);
        }
    } else {
        for (int i = 0; i < 3; ++i) W2C_CALL(w2c_l6Hide)((int16_t)(BUTTON_VECTOR + i));
    }
    if (mode == 1) {
        W2C_CALL(w2c_l6SetLook)(0xcb, 1);
        W2C_CALL(w2c_l6SetLook)(0xcd, 1);
        W2C_CALL(w2c_l6SetLook)(0xcc, 1);
    } else {
        W2C_CALL(w2c_l6Hide)(0xcb);
        W2C_CALL(w2c_l6Hide)(0xcd);
        W2C_CALL(w2c_l6Hide)(0xcc);
    }
    if (mode != 4) {
        for (int i = 0; i < 4; ++i) W2C_CALL(w2c_l6SetLook)((int16_t)(BUTTON_MAP + i), (int16_t)looks[i]);
    }
}

/* Does the dialog already show this city, in this mode? */
static int shows(const uint8_t *state, const uint8_t *locked, int16_t mode, int16_t found)
{
    return l6_word(state, L6_CD_MODE) == mode && l6_word(state, L6_CD_CITY) == found && l6_word(locked, 0);
}

/* Opens the dialog at a map place: finds the city or site there, draws everything and starts the tutorial help. */
void w2c_openCityDialog(int16_t mode, int16_t x, int16_t y, uint8_t *state, const uint8_t *cities, const uint8_t *sites,
    const uint8_t *side, uint8_t *tutorial, const uint8_t *counts, uint8_t *locked)
{
    int16_t found;
    const uint8_t *place;
    l6_put(state, CD_SUB, 0);
    if (mode == 4) {
        found = W2C_CALL(w2c_l6CoNearestSite)(x, y, 1);
        place = sites + (int16_t)(SITE_BYTES * found);
        if (!W2C_CALL(w2c_l6CoVisible)(1, l6_word(place, 0), l6_word(place, 2))) return;
        if (shows(state, locked, mode, found)) {
            W2C_CALL(w2c_l6CityLooks)();
            return;
        }
    } else if (mode == 0) {
        found = W2C_CALL(w2c_l6CoNearestCity)(x, y, 0xe, 1);
        place = city_of(cities, found);
        int16_t cx = l6_word(place, CITY_X), cy = l6_word(place, CITY_Y);
        if (!W2C_CALL(w2c_l6CoVisible)(1, cx, cy) && !W2C_CALL(w2c_l6CoVisible)(1, (int16_t)(cx + 1), cy)
            && !W2C_CALL(w2c_l6CoVisible)(1, cx, (int16_t)(cy + 1))
            && !W2C_CALL(w2c_l6CoVisible)(1, (int16_t)(cx + 1), (int16_t)(cy + 1))) return;
        if (shows(state, locked, mode, found)) {
            W2C_CALL(w2c_l6CityLooks)();
            return;
        }
    } else {
        found = W2C_CALL(w2c_l6CoNearestCity)(x, y, l6_word(side, 0), 1);
        place = city_of(cities, found);
        if (mode != 1 && shows(state, locked, mode, found)) {
            W2C_CALL(w2c_l6CityLooks)();
            return;
        }
        l6_put(state, L6_CD_CITY, found);
        l6_put(state, CD_VECTOR, (int8_t)place[CITY_VECTORING] > 0 ? (int8_t)place[CITY_VECTOR_TO] : -1);
    }
    l6_put(state, L6_CD_CITY, found);
    l6_put(state, L6_CD_X, l6_word(place, 0));
    l6_put(state, L6_CD_Y, l6_word(place, 2));
    if (found < 0) return;
    l6_put(state, L6_CD_MODE, mode);
    W2C_CALL(w2c_l6MouseHide)();
    W2C_CALL(w2c_l6CityInfo)(1);
    W2C_CALL(w2c_l6CityMap)();
    W2C_CALL(w2c_l6UseScreen)(6);
    l6_put(locked, 0, 1);
    W2C_CALL(w2c_l6CityLooks)();
    W2C_CALL(w2c_l6MouseShow)();
    if (l6_word(tutorial, 0) == 0) return;
    if (!(tutorial[6] & 2)) {
        tutorial[6] |= 2;
        W2C_CALL(w2c_l6HelpPages)(W2C_CALL(w2c_l6FileText)(0x19, 1));
    }
    if (!(tutorial[6] & 0x20) && l6_word(counts, 2 * l6_word(side, 0)) >= 2) {
        tutorial[6] |= 0x20;
        W2C_CALL(w2c_l6HelpPages)(W2C_CALL(w2c_l6FileText)(0x19, 6));
    }
}
