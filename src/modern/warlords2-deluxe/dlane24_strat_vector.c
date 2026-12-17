#include "dlane24_strat.h"

/* The maps of where cities send their new armies (Deluxe 2.2.4, segment b21f). cells is ds:0x2c70, the small pictures
   of a city there; vectors lists the cities that send to one, at most four. */

enum { CITY_BUILDS = 0, CITY_TO = 1, CITY_FROM = 2, CITY_IDLE = 3, CITY_PICKED = 4, CITY_TO_IDLE = 5, CITY_PICKED_IDLE = 6 };
enum { INK_TO = 0x3c, INK_FROM = 0x39, VECTORS = 4, CITIES = 100 };

static void draw_city(const uint8_t *cells, const uint8_t *game, int16_t city, int16_t cell)
{
    l24_stratIcon(0, cells + cell * 8, (int16_t)(l24_city(game, city, 0) * 2 - 2), (int16_t)(l24_city(game, city, L24_CITY_Y) * 2 - 1));
}

static int builds(const uint8_t *game, int16_t city)
{
    return l24_cityByte(game, city, L24_CITY_BUILDS) > 0;
}

/* Screen places of a city's centre in a dialog's map. */
static int16_t line_x(const uint8_t *game, int16_t city)
{
    return (int16_t)(l24_city(game, city, 0) * 2 + 0x16);
}

static int16_t line_y(const uint8_t *game, int16_t city)
{
    return (int16_t)(l24_city(game, city, L24_CITY_Y) * 2 + 0x16);
}

static int16_t target_of(const uint8_t *game, int16_t city)
{
    return W2D_CALL(w2d_l24_cityIndex)(l24_city(game, city, L24_CITY_TO_X), l24_city(game, city, L24_CITY_TO_Y));
}

/* 2.2.4 b21f:0c5a: the viewer's cities and, of the chosen one, where it sends its armies and which cities send to it.
   When a target is being picked (adding is the number of armies to send there, -1 for one), the cities are left out
   that could not take them. */
void w2d_drawCityVectorMap(int16_t chosen, int16_t adding, const int16_t *viewer, const uint8_t *cells,
    const uint8_t *game, uint8_t *vectors)
{
    int16_t count;
    W2D_CALL(w2d_l24_resetStrat)();
    for (int16_t i = 0; i < l24_rd16(game, L24_CITY_COUNT); ++i) {
        if (l24_cityByte(game, i, L24_CITY_OWNER) != *viewer)
            continue;
        if (adding >= -1) {
            W2D_CALL(w2d_l24_vectorsTo)(i, vectors, &count);
            if (count + (adding == -1 ? 1 : adding) > VECTORS && i != chosen)
                continue;
        }
        if (chosen >= 0 && i == chosen)
            draw_city(cells, game, i, builds(game, i) ? CITY_PICKED : CITY_PICKED_IDLE);
        else
            draw_city(cells, game, i, builds(game, i) ? CITY_BUILDS : CITY_IDLE);
    }
    const int sends = chosen >= 0 && l24_city(game, chosen, L24_CITY_VECTOR) && l24_city(game, chosen, L24_CITY_TO_X) != L24_NOWHERE;
    if (sends) {
        const int16_t target = target_of(game, chosen);
        draw_city(cells, game, target, builds(game, target) ? CITY_TO : CITY_TO_IDLE);
    }
    if (chosen >= 0) {
        W2D_CALL(w2d_l24_vectorsTo)(chosen, vectors, &count);
        for (int16_t k = 0; k < count; ++k)
            draw_city(cells, game, l24_rd16(vectors, 2 * k), CITY_FROM);
    }
    W2D_CALL(w2d_l24_showStrat)(0, 0);
    if (chosen < 0)
        return;
    if (sends) {
        const int16_t target = target_of(game, chosen);
        W2D_CALL(w2d_l24_setColor)(INK_TO);
        W2D_CALL(w2d_l24_lineScreen)(line_x(game, chosen), line_y(game, chosen), line_x(game, target), line_y(game, target));
    }
    W2D_CALL(w2d_l24_vectorsTo)(chosen, vectors, &count);
    for (int16_t k = 0; k < count; ++k) {
        const int16_t source = l24_rd16(vectors, 2 * k);
        W2D_CALL(w2d_l24_setColor)(INK_FROM);
        W2D_CALL(w2d_l24_lineScreen)(line_x(game, chosen), line_y(game, chosen), line_x(game, source), line_y(game, source));
    }
}

/* 2.2.4 b21f:1b3b: where all the viewer's cities send their armies; chosen gets a white box. A city that was drawn as
   another's source or target is not drawn again. */
void w2d_drawAllCitiesVectorMap(int16_t chosen, const int16_t *viewer, const uint8_t *cells, const uint8_t *game,
    uint8_t *vectors)
{
    uint8_t drawn[CITIES] = { 0 };
    int16_t count;
    W2D_CALL(w2d_l24_resetStrat)();
    for (int16_t i = 0; i < l24_rd16(game, L24_CITY_COUNT); ++i) {
        if (l24_cityByte(game, i, L24_CITY_OWNER) != *viewer || drawn[i])
            continue;
        W2D_CALL(w2d_l24_vectorsTo)(i, vectors, &count);
        int16_t cell = builds(game, i) ? CITY_BUILDS : CITY_IDLE;
        if (l24_city(game, i, L24_CITY_VECTOR))
            cell = CITY_FROM;
        if (count > 0)
            cell = builds(game, i) ? CITY_TO : CITY_TO_IDLE;
        draw_city(cells, game, i, cell);
        if (l24_city(game, i, L24_CITY_VECTOR) && l24_city(game, i, L24_CITY_TO_X) != L24_NOWHERE) {
            const int16_t target = target_of(game, i);
            drawn[target] = 1;
            draw_city(cells, game, target, builds(game, target) ? CITY_TO : CITY_TO_IDLE);
        }
        for (int16_t k = 0; k < count; ++k) {
            drawn[l24_rd16(vectors, 2 * k)] = 1;
            draw_city(cells, game, l24_rd16(vectors, 2 * k), CITY_FROM);
        }
    }
    W2D_CALL(w2d_l24_showStrat)(0, 0);
    for (int16_t i = 0; i < l24_rd16(game, L24_CITY_COUNT); ++i) {
        if (l24_cityByte(game, i, L24_CITY_OWNER) != *viewer)
            continue;
        W2D_CALL(w2d_l24_vectorsTo)(i, vectors, &count);
        if (l24_city(game, i, L24_CITY_VECTOR)) {
            const int16_t target = target_of(game, i);
            W2D_CALL(w2d_l24_setColor)(INK_TO);
            W2D_CALL(w2d_l24_lineScreen)(line_x(game, target), line_y(game, target), line_x(game, i), line_y(game, i));
        }
        for (int16_t k = 0; k < count; ++k) {
            const int16_t source = l24_rd16(vectors, 2 * k);
            W2D_CALL(w2d_l24_setColor)(INK_FROM);
            W2D_CALL(w2d_l24_lineScreen)(line_x(game, source), (int16_t)(line_y(game, source) - 1), line_x(game, i), line_y(game, i));
        }
    }
    if (chosen < 0)
        return;
    const int16_t left = (int16_t)(l24_city(game, chosen, 0) * 2 + 0x11), top = (int16_t)(l24_city(game, chosen, L24_CITY_Y) * 2 + 0x12);
    W2D_CALL(w2d_l24_setColor)(L24_WHITE);
    W2D_CALL(w2d_l24_hline)(left, top, 0xb);
    W2D_CALL(w2d_l24_hline)(left, (int16_t)(top + 0xb), 0xb);
    W2D_CALL(w2d_l24_vline)(left, top, 0xb);
    W2D_CALL(w2d_l24_vline)((int16_t)(left + 0xb), top, 0xb);
}
