#include "dlane23_c.h"

/* The map-follow helpers of the main screen (Deluxe 2.2.4, segment 91a2): whether an event square is shown to the
   player, moving the map to it, and whether an area has been seen on the hidden map. */

enum { SIDE = 0x110, LEVELS = 0xd0, WATCH = 0x147, HIDDEN = 0x124, WATCH_COMPUTERS = 0x159 };
enum { VIEW_TOP = 0x175, VIEW_LEFT = 0x177, VIEW_BOTTOM = 0x179, VIEW_RIGHT = 0x17b };
enum { CENTRE_X = 0x17d, CENTRE_Y = 0x17f };
enum { FLAG_COMPUTERS = 0, FLAG_NETWORK = 1 };
enum { SHOWN = 0, LAST_Y = 1, LAST_X = 3 };
enum { FULLY_FOGGED = 14, MAP_WIDTH = 112 };
enum { CENTRE_LOW = 4, CENTRE_HIGH_X = 108, CENTRE_HIGH_Y = 152, VIEW_HALF = 4, MAP_RIGHT = 111, MAP_BOTTOM = 155 };

static int16_t rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The 16-bit absolute value (CWD; XOR; SUB): -32768 stays negative. */
static int16_t abs16(int16_t value)
{
    uint16_t sign = value < 0 ? 0xffffu : 0;
    return (int16_t)(((uint16_t)value ^ sign) - sign);
}

static int16_t side_word(const uint8_t *game, unsigned table)
{
    return rd16(game, (uint16_t)(table + 2u * (uint16_t)rd16(game, SIDE)));
}

static uint8_t shown(uint8_t *last)
{
    last[SHOWN] = 1;
    return 1;
}

/* A computer side's event: shown unless the hidden map is on and the square is wholly fogged; then only next to
   the last centre while the shown flag is set, which clears it. */
static uint8_t unless_fogged(int16_t x, int16_t y, const uint8_t *game, const uint8_t *fog, uint8_t *last)
{
    if (!rd16(game, HIDDEN))
        return shown(last);
    uint16_t mask = (uint16_t)W2D_CALL(w2d_l23_c_hiddenMask)(x, y, 1);
    if (fog[mask] != FULLY_FOGGED)
        return shown(last);
    if (last[SHOWN] && abs16((int16_t)(x - rd16(last, LAST_X))) <= 1 &&
        abs16((int16_t)(y - rd16(last, LAST_Y))) <= 1) {
        last[SHOWN] = 0;
        return 1;
    }
    return 0;
}

static int within_reach(const uint8_t *game, int16_t x, int16_t y)
{
    return (int16_t)(rd16(game, VIEW_LEFT) - 1) <= x && (int16_t)(rd16(game, VIEW_RIGHT) + 1) >= x &&
           (int16_t)(rd16(game, VIEW_TOP) - 1) <= y && (int16_t)(rd16(game, VIEW_BOTTOM) + 1) >= y;
}

static int in_view(const uint8_t *game, int16_t x, int16_t y)
{
    return rd16(game, VIEW_LEFT) <= x && rd16(game, VIEW_RIGHT) >= x &&
           rd16(game, VIEW_TOP) <= y && rd16(game, VIEW_BOTTOM) >= y;
}

uint8_t w2d_shouldShowMapSquare(int16_t x, int16_t y, const uint8_t *game, const uint8_t *flags,
    const uint8_t *option, const uint8_t *fog, uint8_t *last)
{
    if (x < 0)
        x = rd16(game, CENTRE_X);
    if (y < 0)
        y = rd16(game, CENTRE_Y);
    if (!flags[FLAG_NETWORK]) {
        if (!side_word(game, LEVELS))
            return shown(last);
        if (!rd16(game, WATCH_COMPUTERS))
            return 0;
        return unless_fogged(x, y, game, fog, last);
    }
    if (flags[FLAG_COMPUTERS]) {
        if (!side_word(game, LEVELS))
            return shown(last);
        if (!side_word(game, WATCH))
            return 0;
        return unless_fogged(x, y, game, fog, last);
    }
    if (!option[0])
        return within_reach(game, x, y) ? shown(last) : 0;
    return unless_fogged(x, y, game, fog, last);
}

/* Centres the view words on x, y, kept four squares from the edges. The original also clamps the new top and left
   at 0, which cannot happen with the centre at 4 or more. */
static void centre_view(uint8_t *game, int16_t x, int16_t y)
{
    int16_t cx = x > CENTRE_LOW ? x : CENTRE_LOW;
    int16_t cy = y > CENTRE_LOW ? y : CENTRE_LOW;
    cx = cx < CENTRE_HIGH_X ? cx : CENTRE_HIGH_X;
    cy = cy < CENTRE_HIGH_Y ? cy : CENTRE_HIGH_Y;
    wr16(game, CENTRE_X, cx);
    wr16(game, CENTRE_Y, cy);
    wr16(game, VIEW_TOP, (int16_t)(cy - VIEW_HALF));
    wr16(game, VIEW_LEFT, (int16_t)(cx - VIEW_HALF));
    wr16(game, VIEW_RIGHT, (int16_t)(cx + VIEW_HALF > MAP_RIGHT ? MAP_RIGHT : cx + VIEW_HALF));
    wr16(game, VIEW_BOTTOM, (int16_t)(cy + VIEW_HALF > MAP_BOTTOM ? MAP_BOTTOM : cy + VIEW_HALF));
}

void w2d_showMapSquare(int16_t x, int16_t y, int16_t force, const int16_t *dialogs, uint8_t *game,
    const uint8_t *flags, const uint8_t *option, uint8_t *last)
{
    /* Without the shown flag the force is dropped and an unseen square is redrawn, not moved to. */
    int follow = last[SHOWN] != 0;
    uint8_t forced = follow ? (uint8_t)force : 0;
    if (*dialogs) {
        if (!in_view(game, x, y) || forced)
            centre_view(game, x, y);
        return;
    }
    if (x < 0)
        x = rd16(game, CENTRE_X);
    if (y < 0)
        y = rd16(game, CENTRE_Y);
    if (!flags[FLAG_NETWORK]) {
        if (forced || !in_view(game, x, y))
            W2D_CALL(w2d_l23_c_scrollMap)(x, y);
        else
            W2D_CALL(w2d_l23_c_drawMap)();
    } else if (flags[FLAG_COMPUTERS] || option[0]) {
        if (forced || (!in_view(game, x, y) && follow))
            W2D_CALL(w2d_l23_c_scrollMap)(x, y);
        else
            W2D_CALL(w2d_l23_c_drawMap)();
    } else if (within_reach(game, x, y)) {
        W2D_CALL(w2d_l23_c_drawMap)();
    }
    wr16(last, LAST_X, rd16(game, CENTRE_X));
    wr16(last, LAST_Y, rd16(game, CENTRE_Y));
}

uint8_t w2d_isAreaSeen(int16_t x, int16_t y, int16_t width, int16_t height, const uint8_t *game,
    const uint8_t *options, const uint8_t *mark, const uint8_t *roads)
{
    if (!rd16(game, HIDDEN))
        return 1;
    if (!options[0])
        return 0;
    for (int16_t row = y; (int16_t)(y + height) > row; ++row) {
        for (int16_t col = x; (int16_t)(x + width) > col; ++col) {
            unsigned bit = mark[0] || options[1] ? 7 : 5;
            if (roads[(uint16_t)(row * MAP_WIDTH + col)] >> bit & 1)
                return 1;
        }
    }
    return 0;
}
