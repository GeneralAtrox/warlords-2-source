#include "dlane25_e.h"

/* What the map view may show on a hidden map (Deluxe 2.2.4 segment bb3d). */

enum { MAP_WIDTH = 0x70, EXPLORED = 0x20, TILE_ROW = 0xe0, FULL_FOG = 14, CITY_TERRAIN = 10 };
enum { LOW_Y, LOW_X, HIGH_Y, HIGH_X };
enum { VIEW_CELL, MAP_SQUARE, TACTICAL_PIXEL, OVERVIEW_PIXEL };
enum { CITY_SIZE = 0x41, SIDES = 8, MESSAGES = 0x13 };

static uint8_t cell_uncovered(const uint8_t *fog, int16_t column, int16_t row)
{
    return fog[column * 9 + row] != FULL_FOG;
}

/* A map square: from the view's fog cache when it is in view, else from its explored bit. */
static uint8_t square_uncovered(int16_t x, int16_t y, const int16_t *bounds, const uint8_t *fog,
    const uint8_t *roads)
{
    if (bounds[LOW_X] <= x && bounds[HIGH_X] >= x && bounds[LOW_Y] <= y && bounds[HIGH_Y] >= y)
        return cell_uncovered(fog, (int16_t)(x - bounds[LOW_X]), (int16_t)(y - bounds[LOW_Y]));
    return (roads[y * MAP_WIDTH + x] >> 5) & 1;
}

/* 2.2.4 bb3d:1ebb: whether a place is not fully fogged (always on an open map). kind 0: a view cell of the fog
   cache ds:0x9cd5 (9 by 9, column-major; 14 is the all-covered sprite); 1: a map square; 2: a pixel of the
   tactical view (40-pixel squares from 16,30); 3: a pixel of the overview map (2-pixel squares from 400,30).
   Other kinds give 0. bounds is the view at 3ba8:0x175 (low y, low x, high y, high x). */
uint8_t w2d_isSquareUncovered(int16_t kind, int16_t x, int16_t y, const int16_t *hidden, const int16_t *bounds,
    const uint8_t *fog, const uint8_t *roads)
{
    if (*hidden == 0)
        return 1;
    switch ((uint16_t)kind) {
    case VIEW_CELL:
        return cell_uncovered(fog, x, y);
    case MAP_SQUARE:
        return square_uncovered(x, y, bounds, fog, roads);
    case TACTICAL_PIXEL:
        return cell_uncovered(fog, (int16_t)((int16_t)(x - 16) / 40), (int16_t)((int16_t)(y - 30) / 40));
    case OVERVIEW_PIXEL:
        return square_uncovered((int16_t)((int16_t)(x - 400) / 2), (int16_t)((int16_t)(y - 30) / 2), bounds, fog,
            roads);
    default:
        return 0;
    }
}

/* 2.2.4 bb3d:203b: whether side has seen (x, y) (always on an open map): maps the visibility page (31de:0716 with
   ds:0x121c) and tests the side's bit of the square. */
uint8_t w2d_sideHasSeenSquare(int16_t side, int16_t x, int16_t y, const int16_t *hidden, const int16_t *page,
    const uint8_t *visibility)
{
    if (*hidden == 0)
        return 1;
    W2D_CALL(w2d_l25_e_mapPage)(*page);
    return (visibility[y * MAP_WIDTH + x] & (uint8_t)(1u << (uint8_t)side)) != 0;
}

static int16_t word_at(const uint8_t *p)
{
    return (int16_t)(p[0] | p[1] << 8);
}

/* 2.2.4 bb3d:207f: on a hidden map, once every city on city terrain has been seen, on all four squares, by every
   side still in the game (absent sides, 3ba8:0x137 zero, count as having seen it), lifts the fog: clears
   3ba8:0x124, the view's fog cache (bb3d:1e94), and shows message 0 of text group 0x13 (file ds:0xaf) to the side
   to move, waiting 25 when a human side (level 3ba8:0xd0 zero) is playing, else 15. cities is 3ba8:0x157b: the
   count, then 65-byte records with x and y words. */
void w2d_liftFogWhenCitiesSeen(int16_t *hidden, const int16_t *levels, const int16_t *present, const int16_t *side,
    const uint8_t *cities, const uint8_t *tiles, const uint8_t *classes, const int16_t *page,
    const uint8_t *visibility, const int16_t *file)
{
    int16_t humans = 0;
    uint16_t absent = 0;
    if (*hidden == 0)
        return;
    for (int16_t i = 0; i < SIDES; ++i) {
        if (levels[i] == 0 && present[i] != 0)
            ++humans;
        if (present[i] == 0)
            absent |= (uint16_t)(1u << i);
    }
    for (int16_t i = 0; i < word_at(cities); ++i) {
        const uint8_t *city = cities + 2 + i * CITY_SIZE;
        int16_t x = word_at(city), y = word_at(city + 2);
        if (classes[tiles[(uint16_t)(y * TILE_ROW + x * 2)]] != CITY_TERRAIN)
            continue;
        W2D_CALL(w2d_l25_e_mapPage)(*page);
        const uint8_t *seen = visibility + y * MAP_WIDTH + x;
        uint8_t all = (uint8_t)(seen[0] | seen[1] | seen[MAP_WIDTH] | seen[MAP_WIDTH + 1] | (uint8_t)absent);
        if (all != 0xff)
            return;
    }
    *hidden = 0;
    W2D_CALL(w2d_l25_e_clearFog)();
    uint32_t text = W2D_CALL(w2d_l25_e_text)(*file, MESSAGES, 0);
    W2D_CALL(w2d_l25_e_message)(text, (int16_t)(humans > 0 ? 25 : 15), *side);
}
