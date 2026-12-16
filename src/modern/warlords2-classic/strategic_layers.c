#include "strategic_layers.h"
#include "lane7_calls.h"
#include "strategic_paint.h"
#include <string.h>

enum { COMPUTER_SIDES = 0xd0, HIDDEN_MAP = 0x124, SHOW_PLAY = 0x159, ARMY_COUNT = 0x181, TERRAIN_CLASS = 0x710,
    CITY_COUNT = 0x157b, SITE_COUNT = 0x80f };
enum { SITES = 0x811, SITE_BYTES = 31, SITE_KIND = 0x18, SITE_GUARDED = 0x1b, SITE_KNOWN = 0x1d, TEMPLE = 1 };
enum { CITIES = 0x157d, CITY_BYTES = 65, CITY_OWNER = 0x15, CLASS_CITY = 10, NEUTRAL = 15, NEUTRAL_MARK = 8 };
enum { ARMY_BYTES = 22, ARMY_TYPE = 4, ARMY_SIDE = 5 };
enum { PICTURE_MAP = 7, PICTURE_SIGNS = 9, MAP_ROW = 0xe0, MAP_WIDTH = 112, MAP_BYTES = 0x8880 };
/* A square's second byte, and the bits of a seen square: explored, and explored by the one human side. */
enum { TILE_ARMIES = 0x10, TILE_SEARCHED = 0x40, EXPLORED = 0x20, EXPLORED_HUMAN = 0x80 };
#define SMALL_PICTURE 0x31252ceau

static void sign(const uint8_t *place, const uint8_t *size, int16_t shift, uint32_t target, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l4LoadPicture)(PICTURE_SIGNS);
    W2C_CALL(w2c_l7LockSet)(PICTURE_SIGNS);
    w2c_strategicSign(place, size, shift, target, x, y);
}

static void whole_sign(const uint8_t *mark, int16_t shift, uint32_t target, int16_t x, int16_t y)
{
    sign(mark, mark + 4, shift, target, x, y);
    W2C_CALL(w2c_l7UnlockSet)(PICTURE_SIGNS);
}

static uint8_t seen_at(const uint8_t *seen, int16_t x, int16_t y)
{
    return seen[MAP_WIDTH * y + x];
}

/* Any of a city's four squares. */
static int city_seen(const uint8_t *seen, int16_t x, int16_t y, int bit)
{
    const uint8_t *at = seen + MAP_WIDTH * y + x;
    return (at[0] | at[1] | at[MAP_WIDTH] | at[MAP_WIDTH + 1]) & bit;
}

static int playing_hidden(const uint8_t *scenario)
{
    return l4_word(scenario, HIDDEN_MAP) && l4_word(scenario, COMPUTER_SIDES + 2 * l4_word(scenario, SCN_SIDE)) &&
           !l4_word(scenario, SHOW_PLAY);
}

static int site_sign(const uint8_t *site, uint8_t tile)
{
    if (site[SITE_KIND] == TEMPLE) return 2;
    if (tile & TILE_SEARCHED) return 1;
    return l4_word(site, SITE_GUARDED) ? 3 : 0;
}

void w2c_drawStrategicSites(const uint8_t *area, int16_t chosen, const uint8_t *whole, const uint8_t *icons,
    const uint8_t *scenario, const uint8_t *map, const uint8_t *seen, uint8_t *work)
{
    const uint8_t *bounds = area ? area : whole;
    int16_t left = (int16_t)(l4_word(bounds, 0) - 3), top = (int16_t)(l4_word(bounds, 2) - 3);
    int16_t right = (int16_t)(left + l4_word(bounds, 4) + 4), bottom = (int16_t)(top + l4_word(bounds, 6) + 4);
    W2C_CALL(w2c_l4LoadPicture)(PICTURE_MAP);
    w2c_strategicBackground(area, whole, scenario);
    for (int16_t i = 0; i < l4_word(scenario, SITE_COUNT); ++i) {
        const uint8_t *site = scenario + SITES + SITE_BYTES * i;
        int16_t x = l4_word(site, 0), y = l4_word(site, 2);
        if (x < left || x >= right || y < top || y >= bottom) continue;
        if (l4_word(scenario, HIDDEN_MAP) && !(seen_at(seen, x, y) & EXPLORED)) continue;
        if (!(l4_word(site, SITE_KNOWN) & 1 << scenario[SCN_SIDE])) continue;
        const uint8_t *icon = icons + 8 * site_sign(site, map[MAP_ROW * y + 2 * x + 1]);
        int16_t at_x = (int16_t)((2 * x + 3) >> 3 << 3), at_y = (int16_t)(2 * y - 1);
        sign(icon, icon + 4, 0, STRATEGIC_WORKSPACE, at_x, at_y);
        if (i == chosen) w2c_strategicFrame(at_x, at_y, at_y + 9, at_x + 11, 12, 10);
        W2C_CALL(w2c_l7UnlockSet)(PICTURE_SIGNS);
    }
    memset(work, 0, 0x1c);
}

static int in_area(const uint8_t *area, int16_t x, int16_t y)
{
    int16_t left = (int16_t)(l4_word(area, 0) - 8), top = (int16_t)(l4_word(area, 2) - 8);
    return x >= left && x < left + l4_word(area, 4) + 12 && y >= top && y < top + l4_word(area, 6) + 12;
}

static void city_shield(const uint8_t *city, int razed, int chosen, const uint8_t *origin, const uint8_t *marks)
{
    int16_t column = (int16_t)(2 * l4_word(city, 0) - 1), shift = column & 7, x = (int16_t)(column - shift);
    int16_t y = (int16_t)(2 * l4_word(city, 2) - 1), owner = (int8_t)city[CITY_OWNER];
    if (origin) {
        x = (int16_t)(x - l4_word(origin, 0));
        y = (int16_t)(y - l4_word(origin, 2));
        if (x < 0 || y < 0 || x > 16 || y > 22) return;
    }
    if (owner == NEUTRAL) owner = NEUTRAL_MARK;
    if (!razed && owner >= 0)
        whole_sign(marks + 8 * owner, shift, origin ? SMALL_PICTURE : STRATEGIC_WORKSPACE, x, y);
    if (chosen) w2c_strategicFrame(x + shift - 1, y - 1, y + 9, x + shift + 9, 10, 10);
}

void w2c_drawStrategicCityOwners(const uint8_t *area, int16_t chosen, const uint8_t *other_side, const uint8_t *hiding,
    const uint8_t *origin, const uint8_t *marks, const uint8_t *scenario, const uint8_t *map, const uint8_t *seen,
    uint8_t *work)
{
    int hidden = l4_word(scenario, HIDDEN_MAP), bit = l4_word(hiding, 0) ? EXPLORED_HUMAN : EXPLORED;
    int small = area && l4_word(area, 4) <= 8 && l4_word(area, 6) <= 8;
    memset(work, 0, 8);
    if (playing_hidden(scenario) && !l4_word(other_side, 0)) return;
    for (int16_t i = 0; i < l4_word(scenario, CITY_COUNT); ++i) {
        const uint8_t *city = scenario + CITIES + CITY_BYTES * i;
        int16_t x = l4_word(city, 0), y = l4_word(city, 2);
        if (hidden && ((area && !in_area(area, x, y)) || !city_seen(seen, x, y, bit))) continue;
        int razed = scenario[TERRAIN_CLASS + map[MAP_ROW * y + 2 * x]] != CLASS_CITY;
        city_shield(city, razed, i == chosen, small ? origin : NULL, marks);
    }
}

static void crossed_out(int16_t x, int16_t y)
{
    W2C_CALL(w2c_l4Pen)(0);
    W2C_CALL(w2c_l7LineIn)(STRATEGIC_WORKSPACE, x + 1, y + 1, x + 6, y + 6, 0);
    W2C_CALL(w2c_l7LineIn)(STRATEGIC_WORKSPACE, x + 1, y + 7, x + 6, y + 1, 0);
}

void w2c_drawStrategicCityOwnersTurn(const uint8_t *owners, const uint8_t *marks, const uint8_t *scenario,
    const uint8_t *seen)
{
    if (playing_hidden(scenario)) return;
    for (int16_t i = 0; i < l4_word(scenario, CITY_COUNT); ++i) {
        const uint8_t *city = scenario + CITIES + CITY_BYTES * i;
        int16_t x = l4_word(city, 0), y = l4_word(city, 2), owner = (int8_t)owners[i];
        if (l4_word(scenario, HIDDEN_MAP) && !city_seen(seen, x, y, EXPLORED)) continue;
        int16_t column = (int16_t)(2 * x - 1), shift = column & 7, row = (int16_t)(2 * y - 1);
        int16_t mark = owner < 0 || owner == NEUTRAL ? NEUTRAL_MARK : owner;
        whole_sign(marks + 8 * mark, shift, STRATEGIC_WORKSPACE, column - shift, row);
        if (owner < 0) crossed_out(column, row);
    }
}

static void army_dot(int16_t side, int16_t x, int16_t y, const uint8_t *marks)
{
    int16_t column = (int16_t)(2 * x - 1), shift = column & 7, row = (int16_t)(2 * y - 1);
    sign(marks + STRATEGIC_ARMY_MARKS + 4 * side, marks + STRATEGIC_ARMY_SIZE, shift, STRATEGIC_WORKSPACE,
        column < 0 ? 0 : column - shift, row < 0 ? 0 : row);
    W2C_CALL(w2c_l7UnlockSet)(PICTURE_SIGNS);
}

static void forget_armies(uint8_t *map)
{
    for (int i = 1; i < MAP_BYTES; i += 2) map[i] &= (uint8_t)~TILE_ARMIES;
}

void w2c_drawStrategicArmies(int16_t only_side, int16_t only_type, int16_t others, int16_t outside, const uint8_t *marks,
    const uint8_t *scenario, uint8_t *map, const uint8_t *seen, const uint8_t *armies)
{
    if (playing_hidden(scenario)) return;
    forget_armies(map);
    for (int16_t i = 0; i < l4_word(scenario, ARMY_COUNT); ++i) {
        const uint8_t *army = armies + ARMY_BYTES * i;
        int16_t x = l4_word(army, 0), y = l4_word(army, 2), owner = (int8_t)army[ARMY_SIDE];
        if (x < 0 || y < 0) continue;
        uint8_t *tile = map + MAP_ROW * y + 2 * x;
        if (tile[1] & TILE_ARMIES) continue;
        tile[1] |= TILE_ARMIES;
        if (l4_word(scenario, HIDDEN_MAP) && !(seen_at(seen, x, y) & EXPLORED)) continue;
        if (outside && scenario[TERRAIN_CLASS + tile[0]] == CLASS_CITY) continue;
        int16_t side = owner == NEUTRAL ? NEUTRAL_MARK : owner;
        if (others && side == l4_word(scenario, SCN_SIDE)) continue;
        if (only_side >= 0 && owner != only_side) continue;
        if (only_type >= 0 && (int8_t)army[ARMY_TYPE] != only_type) continue;
        army_dot(side, x, y, marks);
    }
}
