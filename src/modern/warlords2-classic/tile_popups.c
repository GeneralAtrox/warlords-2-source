#include "tile_popups.h"
#include "lane7_calls.h"
#include "popup_box.h"
#include <string.h>

enum { MAP_ROW = 0xe0, TERRAIN_CLASS = 0x710, CLASS_CITY = 10, TILE_SEARCHED = 0x40 };
enum { CITIES = 0x157d, CITY_BYTES = 65, CITY_NAME = 4, CITY_DEFENCE = 0x14, CITY_OWNER = 0x15, CITY_INCOME = 0x2a };
enum { SITES = 0x811, SITE_BYTES = 31, SITE_NAME = 4, SITE_KIND = 0x18, TEMPLE = 1 };
enum { STANDARDS = 0x193, STANDARD_BYTES = 20, SIDES = 8, NEUTRAL = 15, HALF = 12, ARMY_SPACE = 24, ARMY_BYTES = 22,
    ARMIES_AT = 0x8880 };
enum { TEXT_RAZED = 0x10d8, TEXT_INCOME = 0x10df, TEXT_DEFENCE = 0x10e2, TEXT_TEMPLE = 0x10e5, TEXT_UNEXPLORED = 0x10f9,
    TEXT_EXPLORED = 0x1105 };
#define DS_TEXT(at) (0x31250000u | (uint32_t)(at))

static void line(const uint8_t *popup, int16_t down, uint32_t text)
{
    W2C_CALL(w2c_l4TextCentred)(w2c_popupMiddle(popup), l4_word(popup, POPUP_Y) + down, text);
}

static void side_font(const uint8_t *scenario, int16_t side)
{
    W2C_CALL(w2c_l4Font)(2, l4_word(scenario, SCN_INK + 2 * side), l4_word(scenario, SCN_EDGE + 2 * side), 3);
}

/* A shield at both ends of the heading. */
static void two_shields(const uint8_t *popup, int16_t side, int16_t kind, int16_t left, int16_t right)
{
    int16_t x = l4_word(popup, POPUP_X), y = (int16_t)(l4_word(popup, POPUP_Y) + 10);
    W2C_CALL(w2c_l4Shield)(side, kind, L4_SCREEN, x + left, y);
    W2C_CALL(w2c_l4Shield)(side, kind, L4_SCREEN, x + l4_word(popup, POPUP_WIDTH) - right, y);
}

/* An icon and its number; both stand at the height of the first. */
static void city_number(const uint8_t *popup, const uint8_t *layout, int which, int format, int16_t value, uint8_t *text)
{
    const uint8_t *icon = layout + POPUP_ICONS + 8 * which;
    int16_t x = (int16_t)(l4_word(layout, POPUP_ICONS_AT + 4 * which) + l4_word(popup, POPUP_AT_X));
    int16_t y = (int16_t)(l4_word(layout, POPUP_ICONS_AT + 2) + l4_word(popup, POPUP_AT_Y));
    W2C_CALL(w2c_l4Part)(8, l4_word(icon, 0), l4_word(icon, 2), l4_word(icon, 4), l4_word(icon, 6), x, y);
    W2C_CALL(w2c_l4FormatCount)(text, DS_TEXT(format), value);
    W2C_CALL(w2c_l4TextAtOwn)(x + 0x20, y - 3, text);
}

static void standing_city(const uint8_t *popup, const uint8_t *layout, const uint8_t *city, uint8_t *work)
{
    int8_t owner = (int8_t)city[CITY_OWNER];
    if (owner < SIDES) two_shields(popup, owner, 3, 0x18, 0x30);
    city_number(popup, layout, 0, TEXT_INCOME, l4_word(city, CITY_INCOME), work);
    city_number(popup, layout, 1, TEXT_DEFENCE, (int8_t)city[CITY_DEFENCE], work);
}

/* The side whose standard is planted at the city, or -1. */
static int16_t standard_of(const uint8_t *scenario, const uint8_t *city)
{
    for (int16_t side = 0; side < SIDES; ++side)
        if (!memcmp(scenario + STANDARDS + STANDARD_BYTES * side, city, 4)) return side;
    return -1;
}

void w2c_drawCityTilePopup(int16_t city, const uint8_t *popup, const uint8_t *layout, const uint8_t *scenario,
    const uint8_t *map, uint8_t *work)
{
    const uint8_t *record = scenario + CITIES + CITY_BYTES * city;
    uint8_t terrain = map[MAP_ROW * l4_word(record, 2) + 2 * l4_word(record, 0)];
    int razed = scenario[TERRAIN_CLASS + terrain] != CLASS_CITY;
    int8_t owner = (int8_t)record[CITY_OWNER];
    side_font(scenario, owner == NEUTRAL ? l4_word(scenario, SCN_SIDE) : owner);
    line(popup, 11, L4_SCENARIO + CITIES + CITY_NAME + (uint32_t)(CITY_BYTES * city));
    if (razed) line(popup, 35, DS_TEXT(TEXT_RAZED));
    else standing_city(popup, layout, record, work);
    memset(work, 0, 10);
    int16_t side = standard_of(scenario, record);
    if (side < 0) return;
    if (razed) two_shields(popup, side, 4, 0x10, 0x38);
    else W2C_CALL(w2c_l4Shield)(side, 4, L4_SCREEN, w2c_popupMiddle(popup) - 0x10, l4_word(popup, POPUP_Y) + 0x2c);
}

void w2c_drawSiteTilePopup(int16_t site, const uint8_t *popup, const uint8_t *scenario, const uint8_t *map)
{
    const uint8_t *record = scenario + SITES + SITE_BYTES * site;
    side_font(scenario, l4_word(scenario, SCN_SIDE));
    line(popup, 11, L4_SCENARIO + SITES + SITE_NAME + (uint32_t)(SITE_BYTES * site));
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    if (record[SITE_KIND] == TEMPLE)
        line(popup, 35, DS_TEXT(TEXT_TEMPLE));
    else if (map[MAP_ROW * l4_word(record, 2) + 2 * l4_word(record, 0) + 1] & TILE_SEARCHED)
        line(popup, 33, DS_TEXT(TEXT_EXPLORED));
    else
        line(popup, 35, DS_TEXT(TEXT_UNEXPLORED));
}

void w2c_drawTwoLineInfoPopup(uint32_t heading, uint32_t text, const uint8_t *popup)
{
    W2C_CALL(w2c_l4Font)(2, 7, 0, 3);
    line(popup, 11, heading);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    line(popup, 35, text);
}

void w2c_drawTwoLineCenteredPopup(uint32_t heading, uint32_t text, const uint8_t *popup)
{
    w2c_drawTwoLineInfoPopup(heading, text, popup);
}

void w2c_openTileStackPopup(int16_t x, int16_t y, const uint8_t *popup, const uint8_t *group, const uint8_t *armies,
    uint8_t *work)
{
    W2C_CALL(w2c_l4ArmiesAt)(x, y, work);
    int16_t count = l4_word(work, 0);
    l4_put(work, 0, 0);
    if (!count) return;
    W2C_CALL(w2c_l4SortGroup)(count, 0);
    int16_t left = (int16_t)(l4_word(popup, POPUP_X) + l4_word(popup, POPUP_WIDTH) / 2 - count * ARMY_SPACE / 2 - HALF);
    int16_t at = (int16_t)(left >> 3 << 3), down = (int16_t)(l4_word(popup, POPUP_Y) + 16);
    for (int i = 0; i < count; ++i) {
        const uint8_t *army = armies + (uint16_t)(l4_word(group, 4 * i) - ARMIES_AT);
        W2C_CALL(w2c_l4ArmySprite)((int8_t)army[4], (int8_t)army[5], L4_SCREEN, (int16_t)(at + ARMY_SPACE * i), down, 0, 0,
            (int8_t)army[7], (int8_t)army[8], 0, 0, 0);
    }
}
