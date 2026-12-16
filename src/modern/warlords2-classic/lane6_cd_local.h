#ifndef WARLORDS2_CLASSIC_LANE6_CD_LOCAL_H
#define WARLORDS2_CLASSIC_LANE6_CD_LOCAL_H

#include "lane6_calls.h"
#include "lane6_city.h"
#include "lane6_city_draw.h"

/* What the parts of the city dialog's draw (7204:06de) share. Places in layout are given by their DS address. */
enum { L6CD_LAYOUT = 0xe9e, L6CD_SCREEN_OFFSET = 0x342a };
/* scenario (3c04:0): the side playing, the hidden-armies switch, the army count, each side's capital (20 bytes a
 * side), the terrain of each tile kind, the sites (31 bytes, name at 4, kind at 0x18) and the cities. */
enum { L6CD_SIDE = 0x110, L6CD_HIDDEN = 0x132, L6CD_ARMY_COUNT = 0x181, L6CD_CAPITAL = 0x193, L6CD_TERRAIN = 0x710,
    L6CD_SITES = 0x811, L6CD_SITE_BYTES = 31, L6CD_CITIES = 0x157d };
/* A city: its tile, name, the production line's byte, owner, the four army types and four bytes per type in
 * four rows, the gold, the army in production and its turns left. */
enum { L6CD_LINE = 0x14, L6CD_OWNER = 0x15, L6CD_STRENGTH = 0x1a, L6CD_MOVES = 0x1e, L6CD_COST = 0x22,
    L6CD_TIME = 0x26, L6CD_GOLD = 0x2a, L6CD_BUILDING = 0x2c, L6CD_TURNS = 0x2d };
/* An army (22 bytes): x (or -1 in a city, -2 under a standard), its type, owner, city, the city it goes to
 * (times two) and its kind ('e' arrives, anything else is on its way). */
enum { L6CD_ARMY_BYTES = 22, L6CD_ARMY_TYPE = 4, L6CD_ARMY_OWNER = 5, L6CD_ARMY_CITY = 9, L6CD_ARMY_GOING = 15,
    L6CD_ARMY_KIND = 16 };
/* work: the dialog's two text lines and the picture's three lines. */
enum { L6CD_TEXT = 0, L6CD_TEXT2 = 50, L6CD_LINES = 100, L6CD_LINE_BYTES = 40, L6CD_WORK = 220 };

typedef struct L6cdView {
    const uint8_t *state, *layout, *scenario, *tiles, *armies, *city;
    uint8_t *work;
    int16_t index, owner, side;
} L6cdView;

static inline int16_t l6cd_at(const L6cdView *v, int address)
{
    return l6_word(v->layout, address - L6CD_LAYOUT);
}

static inline int16_t l6cd_byte(const L6cdView *v, int offset)
{
    return (int8_t)v->city[offset];
}

/* An army picture with no strengths shown, in colour 1. */
static inline void l6cd_army(int16_t type, int16_t owner, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l6ArmySprite)(type, owner, L6_DS(L6CD_SCREEN_OFFSET), x, y, 0, 0, 0, 0, 1, 0, 0);
}

/* The dialog's heading: the city's name in font 1. */
static inline void l6cd_heading(const L6cdView *v)
{
    W2C_CALL(w2c_l6Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l6TextCentred)(0x1b0, 0x3e, L6_SCENARIO(L6CD_CITIES + L6_CITY_BYTES * v->index + L6_CITY_NAME));
}

/* Copies a text that lies in one of the blocks. */
static inline void l6cd_copy(uint8_t *to, const uint8_t *from)
{
    while ((*to++ = *from++) != 0) {
    }
}

void l6cd_capital(const L6cdView *v, int16_t x, int16_t y);
void l6cd_production(const L6cdView *v);
void l6cd_vectoring(const L6cdView *v);

#endif
