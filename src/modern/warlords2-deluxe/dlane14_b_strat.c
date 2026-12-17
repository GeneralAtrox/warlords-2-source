#include "dlane14_b.h"

enum { TOP = 0x9e, MIDDLE = 0x9f, BOTTOM = 0xa0, MIDDLE_FIRST = 86, BOTTOM_FIRST = 186, TOP_ROWS = 100,
       MIDDLE_LAST = 200, MAP_WIDTH = 112, OUTLINE = 1, BOX = 7 };

typedef void (*Band)(int16_t picture, int16_t left, int16_t top, int16_t colour);

/* Whether a marker shows: always on a revealed map, else when the side has seen the square. */
static int shown(const uint8_t *state, const uint8_t *roads, int16_t x, int16_t y)
{
    return !b14_rd16(state, B14_HIDDEN) || (roads[(uint16_t)(MAP_WIDTH * y + x)] >> 5 & 1);
}

static int16_t add(int16_t a, int b)
{
    return (int16_t)(a + b);
}

/* Draws a marker into each band its top row falls in, at the band's own rows. */
static void draw_bands(Band band, int16_t left, int16_t top, int16_t colour)
{
    if (top < TOP_ROWS)
        band(TOP, left, top, colour);
    if (top >= MIDDLE_FIRST && top <= MIDDLE_LAST)
        band(MIDDLE, left, add(top, -MIDDLE_FIRST), colour);
    if (top >= BOTTOM_FIRST)
        band(BOTTOM, left, add(top, -BOTTOM_FIRST), colour);
}

static void line(int16_t picture, int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    W2D_CALL(w2d_l14_bLine)(picture, x1, y1, x2, y2);
}

static void point_band(int16_t picture, int16_t left, int16_t top, int16_t colour)
{
    W2D_CALL(w2d_l14_bSetColor)(colour);
    W2D_CALL(w2d_l14_bFillRect)(picture, add(left, 1), add(top, 1), add(left, 4), add(top, 4));
    W2D_CALL(w2d_l14_bSetColor)(OUTLINE);
    line(picture, left, top, add(left, 6), top);
    W2D_CALL(w2d_l14_bSetColor)(OUTLINE);
    line(picture, add(left, 1), add(top, 5), add(left, 5), add(top, 5));
    W2D_CALL(w2d_l14_bSetColor)(OUTLINE);
    line(picture, left, top, left, add(top, 5));
    W2D_CALL(w2d_l14_bSetColor)(OUTLINE);
    line(picture, add(left, 5), top, add(left, 5), add(top, 5));
}

static void box_band(int16_t picture, int16_t left, int16_t top, int16_t colour)
{
    W2D_CALL(w2d_l14_bSetColor)(colour);
    line(picture, left, top, add(left, BOX), top);
    W2D_CALL(w2d_l14_bSetColor)(colour);
    line(picture, left, add(top, BOX), add(left, BOX), add(top, BOX));
    W2D_CALL(w2d_l14_bSetColor)(colour);
    line(picture, left, top, left, add(top, BOX));
    W2D_CALL(w2d_l14_bSetColor)(colour);
    line(picture, add(left, BOX), top, add(left, BOX), add(top, BOX));
}

/* 2.2.4 81e1:0813: the point marker of a square, a 4x4 fill in the colour inside a colour-1 outline. */
void w2d_drawStratPoint(int16_t x, int16_t y, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    if (!shown(state, roads, x, y))
        return;
    draw_bands(point_band, add(add(x, x), -1), add(add(y, y), -1), colour);
}

/* 2.2.4 81e1:072a: the far entry for w2d_drawStratPoint. */
void w2d_drawStratPointAt(int16_t x, int16_t y, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    w2d_drawStratPoint(x, y, colour, state, roads);
}

static const uint8_t *city_at(const uint8_t *state, int16_t city)
{
    return state + B14_CITIES + (uint16_t)(B14_CITY_SIZE * city);
}

static const uint8_t *ruin_at(const uint8_t *state, int16_t ruin)
{
    return state + B14_RUINS + (uint16_t)(B14_RUIN_SIZE * ruin);
}

/* 2.2.4 81e1:06f7: the point marker on a city's square. */
void w2d_drawStratCityPoint(int16_t city, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    const uint8_t *at = city_at(state, city);
    w2d_drawStratPoint(b14_rd16(at, 0), b14_rd16(at, 2), colour, state, roads);
}

/* 2.2.4 81e1:0740: the point marker on a ruin's square. */
void w2d_drawStratRuinPoint(int16_t ruin, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    const uint8_t *at = ruin_at(state, ruin);
    w2d_drawStratPoint(b14_rd16(at, 0), b14_rd16(at, 2), colour, state, roads);
}

/* 2.2.4 81e1:07d9: the point marker on the square a far point holds (x, then y). */
void w2d_drawStratPointOf(const uint8_t *point, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    w2d_drawStratPoint(b14_rd16(point, 0), b14_rd16(point, 2), colour, state, roads);
}

/* 2.2.4 81e1:0ac8 (War3 strdisp.cpp:1078 drawCityBox is the later form): an 8x8 frame in the colour around the 2x2
   squares from (x, y). */
void w2d_drawStratBox(int16_t x, int16_t y, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    if (!shown(state, roads, x, y))
        return;
    draw_bands(box_band, add(add(x, x), -2), add(add(y, y), -2), colour);
}

/* 2.2.4 81e1:0773: the frame around a city. */
void w2d_drawStratCityBox(int16_t city, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    const uint8_t *at = city_at(state, city);
    w2d_drawStratBox(b14_rd16(at, 0), b14_rd16(at, 2), colour, state, roads);
}

/* 2.2.4 81e1:07a6: the frame around a ruin's square. */
void w2d_drawStratRuinBox(int16_t ruin, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    const uint8_t *at = ruin_at(state, ruin);
    w2d_drawStratBox(b14_rd16(at, 0), b14_rd16(at, 2), colour, state, roads);
}

/* 2.2.4 81e1:07f6: the frame at the square a far point holds. */
void w2d_drawStratBoxOf(const uint8_t *point, int16_t colour, const uint8_t *state, const uint8_t *roads)
{
    w2d_drawStratBox(b14_rd16(point, 0), b14_rd16(point, 2), colour, state, roads);
}

/* One segment of a strategic-map line into a band whose first row is first. */
static void line_band(int16_t picture, int16_t first, int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    line(picture, x1, add(y1, -first), x2, add(y2, -first));
}

/* 2.2.4 81e1:0cf4 (War3 strdisp.cpp:1408 drawLine is the later form): a line between two squares, upper end first.
   It is drawn into every band either end falls in, so twice into a band both ends share, and once more into the middle
   band when it runs from the top band into the bottom one. */
void w2d_drawStratLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t colour, const uint8_t *state,
                       const uint8_t *roads)
{
    if (!shown(state, roads, x1, y1) || !shown(state, roads, x2, y2))
        return;
    int16_t left = add(add(x1, x1), -2), top = add(add(y1, y1), -2);
    int16_t right = add(add(x2, x2), -2), bottom = add(add(y2, y2), -2);
    if (bottom < top) {
        int16_t swap = top;
        top = bottom;
        bottom = swap;
        swap = left;
        left = right;
        right = swap;
    }
    W2D_CALL(w2d_l14_bSetColor)(colour);
    for (int end = 0; end < 2; ++end) {
        int16_t row = end ? bottom : top;
        if (row < TOP_ROWS)
            line_band(TOP, 0, left, top, right, bottom);
        if (row >= MIDDLE_FIRST && row <= MIDDLE_LAST)
            line_band(MIDDLE, MIDDLE_FIRST, left, top, right, bottom);
        if (row >= BOTTOM_FIRST)
            line_band(BOTTOM, BOTTOM_FIRST, left, top, right, bottom);
    }
    if (top < TOP_ROWS && bottom >= BOTTOM_FIRST)
        line_band(MIDDLE, MIDDLE_FIRST, left, top, right, bottom);
}
