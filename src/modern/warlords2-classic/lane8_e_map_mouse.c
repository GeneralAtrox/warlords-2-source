#include "lane8_e_map_mouse.h"
#include "lane8_e_calls.h"
#include "lane4_calls.h"
#include <string.h>

enum { WAITING = 0, POPUP = 2, PANNING = 4, PRESSES = 6, SPARE = 8 };
enum { AREA_BYTES = 14, AREA_KIND = 0, AREA_LIVE = 2, AREA_BOX = 4, AREA_ON_SCREEN = 12 };
enum { LEFT = 1, RIGHT = 2, ALT_HELD = 8, NEAR_ANY_SIDE = 14, WORK_BYTES = 12, POINT = 0, BOX = 4 };
enum {
    TACTICAL = 1, ARMY_INFO = 2, MENU_BAR = 3, CITY_MAP = 6, HERO_MAP = 8, STACK_PANEL = 9, HISTORY_A = 10,
    HISTORY_B = 11, HERO_ITEMS = 12, STRATEGIC = 13, PRODUCTION = 14, SECTOR_MAP = 15
};
/* The popup lines (offsets in texts, ds:0x117c on): top and bottom line of each right-click help. */
enum {
    STRATEGIC_TOP = 0x00, STRATEGIC_BOTTOM = 0x10, SECTOR_TOP = 0x2e, SECTOR_BOTTOM = 0x3d,
    HERO_TOP = 0x59, HERO_BOTTOM = 0x69, HISTORY_A_TOP = 0x80, HISTORY_A_BOTTOM = 0x90,
    HISTORY_B_TOP = 0xa7, HISTORY_B_BOTTOM = 0xb7
};

static int16_t get(const uint8_t *p, int offset)
{
    return (int16_t)(p[offset] | p[offset + 1] << 8);
}

static void put(uint8_t *p, int offset, int value)
{
    p[offset] = (uint8_t)value;
    p[offset + 1] = (uint8_t)(value >> 8);
}

/* The mouse place, read into work. */
static void mouse_at(uint8_t *work, int16_t *x, int16_t *y)
{
    W2C_CALL(w2c_l4MouseAt)(work + POINT);
    *x = get(work, POINT);
    *y = get(work, POINT + 2);
}

/* A popup box at the mouse with two lines of help. */
static void help_popup(uint8_t *state, const uint8_t *texts, int16_t x, int16_t y, int top, int bottom)
{
    W2C_CALL(w2c_l8eOpenPopupBox)(x, y, 0);
    W2C_CALL(w2c_l8eTwoLinePopup)(texts + top, texts + bottom);
    put(state, POPUP, 1);
}

/* Map cells of two pixels from a screen corner. */
static int16_t half(int16_t at, int corner)
{
    return (int16_t)((int16_t)(at - corner) / 2);
}

/* The press goes to an area of this kind; returns a menu key or 0. */
static int16_t press_area(int kind, int16_t button, uint8_t *state, const uint8_t *view, const uint8_t *shift,
    const uint8_t *texts, uint8_t *work)
{
    int16_t x, y;
    if (kind == MENU_BAR)
        return W2C_CALL(w2c_l8eRunMenu)(1);
    if (kind == PRODUCTION) {
        if (button == RIGHT) {
            mouse_at(work, &x, &y);
            W2C_CALL(w2c_l8eCityProdSlotClick)(x, y);
        }
        return 0;
    }
    mouse_at(work, &x, &y);
    if (kind == TACTICAL) {
        int16_t cx = half(x, 400), cy = half(y, 30);
        if (button == LEFT) {
            if (shift[0] & ALT_HELD) {
                W2C_CALL(w2c_l8eSetArmyDestination)(0, 1);
            } else {
                W2C_CALL(w2c_l8eDrawTileInfo)(cx, cy);
                W2C_CALL(w2c_l4DrawTactical)();
            }
        } else {
            int16_t city = W2C_CALL(w2c_nearestCityBlocks)(cx, cy, NEAR_ANY_SIDE, 1);
            if (W2C_CALL(w2c_cityVisibleAb5)(1, cx, cy)) {
                W2C_CALL(w2c_l8eOpenPopupBox)(x, y, 0);
                W2C_CALL(w2c_l8eOpenCityPopup)(city);
                put(state, POPUP, 1);
            }
        }
    } else if (kind == ARMY_INFO) {
        W2C_CALL(w2c_l8eOpenArmyPopup)((int16_t)(get(view, 2) + (int16_t)(x - 16) / 40),
            (int16_t)(get(view, 0) + (int16_t)(y - 30) / 40), button);
    } else if (kind == STRATEGIC) {
        if (button == LEFT) {
            W2C_CALL(w2c_l8eBeginMapPan)(x, y);
            put(state, PANNING, 1);
        } else
            help_popup(state, texts, x, y, STRATEGIC_TOP, STRATEGIC_BOTTOM);
    } else if (kind == STACK_PANEL) {
        if (button == RIGHT)
            W2C_CALL(w2c_l8eStackPanelClick)(x, y, (int16_t)((int16_t)(x - 16) / 90));
    } else if (kind == CITY_MAP) {
        W2C_CALL(w2c_l8eCityMapClick)(half(x, 80), half(y, 60), button);
    } else if (kind == SECTOR_MAP) {
        if (button == RIGHT)
            help_popup(state, texts, x, y, SECTOR_TOP, SECTOR_BOTTOM);
        else
            W2C_CALL(w2c_l4RevealSector)(half(x, 80), half(y, 60));
    } else if (kind == HERO_ITEMS) {
        if (button == RIGHT)
            W2C_CALL(w2c_l8eHeroItemWindow)(x, y);
    } else if (kind == HERO_MAP) {
        if (button == RIGHT)
            help_popup(state, texts, x, y, HERO_TOP, HERO_BOTTOM);
        else
            W2C_CALL(w2c_l8eHeroMapClick)(half(x, 80), half(y, 60));
    } else if (button == RIGHT) {
        if (kind == HISTORY_A)
            help_popup(state, texts, x, y, HISTORY_A_TOP, HISTORY_A_BOTTOM);
        else
            help_popup(state, texts, x, y, HISTORY_B_TOP, HISTORY_B_BOTTOM);
    } else
        W2C_CALL(w2c_l8eHistoryAtCursor)(0);
    return 0;
}

static int area_kind_pressed(int kind)
{
    return kind == TACTICAL || kind == ARMY_INFO || kind == MENU_BAR || kind == CITY_MAP ||
           (kind >= HERO_MAP && kind <= SECTOR_MAP);
}

static int16_t press(int16_t button, uint8_t *state, const uint8_t *count, const uint8_t *records,
    const uint8_t *view, const uint8_t *shift, const uint8_t *texts, uint8_t *work)
{
    int16_t x, y;
    if (get(state, POPUP))
        return 0;
    if (get(state, WAITING)) {
        int16_t presses = get(state, PRESSES);
        put(state, PRESSES, presses + 1);
        if (presses > 6) {
            mouse_at(work, &x, &y);
            W2C_CALL(w2c_l8eOrderAtCursor)(x, y);
            put(state, PRESSES, 7);
        }
        return 0;
    }
    if (get(state, PANNING)) {
        mouse_at(work, &x, &y);
        W2C_CALL(w2c_l8eBeginMapPan)(x, y);
        return 0;
    }
    for (uint16_t i = (uint16_t)get(count, 0); i-- != 0;) {
        const uint8_t *area = records + i * AREA_BYTES;
        if (get(area, AREA_LIVE) != 1)
            continue;
        W2C_CALL(w2c_l8eMakeRect)(work + BOX, get(area, AREA_BOX), get(area, AREA_BOX + 2),
            get(area, AREA_BOX + 4), get(area, AREA_BOX + 6));
        if (get(area, AREA_ON_SCREEN) == 0)
            W2C_CALL(w2c_l8eViewRect)(work + BOX);
        if (!W2C_CALL(w2c_l8eMouseInRect)(work + BOX))
            continue;
        int kind = get(area, AREA_KIND);
        if (area_kind_pressed(kind))
            return press_area(kind, button, state, view, shift, texts, work);
    }
    return 0;
}

int16_t w2c_handleGameMousePress(const uint8_t *held, uint8_t *state, const uint8_t *count, const uint8_t *records,
    const uint8_t *view, const uint8_t *shift, const uint8_t *texts, uint8_t *work)
{
    int16_t result = 0, button;
    if (get(held, 0))
        return 0;
    button = W2C_CALL(w2c_l8eMouseButtons)();
    if (button != 0) {
        result = press(button, state, count, records, view, shift, texts, work);
        memset(work, 0, WORK_BYTES);
        return result;
    }
    if (get(state, POPUP)) {
        put(state, POPUP, 0);
        W2C_CALL(w2c_l8eRestorePopupUnder)();
    }
    if (get(state, PANNING))
        put(state, PANNING, 0);
    if (get(state, WAITING)) {
        int16_t presses = get(state, PRESSES);
        put(state, WAITING, 0);
        put(state, PRESSES, presses + 1);
        if (presses > 6) {
            W2C_CALL(w2c_l8eOrderAtCursor)(-1, -1);
            put(state, PRESSES, 7);
        }
    }
    put(state, SPARE, 0);
    return result;
}
