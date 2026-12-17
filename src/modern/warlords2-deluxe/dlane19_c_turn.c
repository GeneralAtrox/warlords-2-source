#include "dlane19_c.h"

/* Turn sequencing pieces of Deluxe 2.2.4 segment b77b: the army refresh a remote side's turn runs, and the turn order
   bar at the top right of the screen. Screen positions are less the screen origin (origin[0], origin[1]). */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

enum { CURRENT_SIDE = 0x110, SIDE_ALIVE = 0x137, TURN_ORDER = 0x163, SIDES = 8 };
enum { BAR_LEFT = 0x1b5, BAR_TOP = 0, BAR_RIGHT = 0x27f, BAR_BOTTOM = 0x11, BAR_COLOR = 0xff, MARK_COLOR = 1 };
enum { BANNER_X = 0x200, BANNER_STEP = 16, BANNER_Y = 2, TEXT_X = 0x1fc, TEXT_FONT = 3 };
enum { TURN_FORMAT = 0x2f7c, DATA_SEGMENT = 0x4573 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

/* 2.2.4 b77b:01df: polls events around each step of the side's army refresh (groups, movement, ab5f:0000, the city
   counts, ab5f:0117). */
void w2d_refreshTurnArmies(void)
{
    W2D_CALL(w2d_l19_c_poll)();
    W2D_CALL(w2d_l19_c_refreshGroups)();
    W2D_CALL(w2d_l19_c_poll)();
    W2D_CALL(w2d_l19_c_refreshMoves)();
    W2D_CALL(w2d_l19_c_poll)();
    W2D_CALL(w2d_l19_c_armiesBefore)();
    W2D_CALL(w2d_l19_c_poll)();
    W2D_CALL(w2d_l19_c_countCities)();
    W2D_CALL(w2d_l19_c_poll)();
    W2D_CALL(w2d_l19_c_armiesAfter)();
    W2D_CALL(w2d_l19_c_poll)();
}

/* 2.2.4 b77b:0eae: fills the turn order bar with colour 0xff. */
void w2d_clearTurnOrderBar(const int16_t *origin)
{
    int16_t left = origin[0], top = origin[1];
    W2D_CALL(w2d_l19_c_setColor)(BAR_COLOR);
    W2D_CALL(w2d_l19_c_fillRect)((int16_t)(BAR_LEFT - left), (int16_t)(BAR_TOP - top), (int16_t)(BAR_RIGHT - left),
                                 (int16_t)(BAR_BOTTOM - top));
}

/* A box of the given colour behind one side's banner, then the banner. */
static void mark_side(int16_t color, int16_t x, int16_t side, const int16_t *origin)
{
    W2D_CALL(w2d_l19_c_setColor)(color);
    W2D_CALL(w2d_l19_c_fillRect)((int16_t)(x - 3 - origin[0]), (int16_t)(1 - origin[1]),
                                 (int16_t)(x + 14 - origin[0]), (int16_t)(16 - origin[1]));
    W2D_CALL(w2d_l19_c_drawBanner)(side, 1, 0, (int16_t)(x - origin[0]), (int16_t)(BANNER_Y - origin[1]));
}

/* 2.2.4 b77b:0ee3: the alive sides' banners in turn order, right-aligned from x 0x200. full redraws the whole bar
   with the turn number; otherwise, unless quiet, the side before the current one is unmarked and the current one
   marked. */
void w2d_drawTurnOrderBar(uint8_t full, uint8_t quiet, const uint8_t *shown, const int16_t *origin,
                          const uint8_t *game, uint8_t *text)
{
    int16_t x[SIDES], side[SIDES], mark[SIDES], unmark[SIDES];
    int16_t alive = 0, placed = 0, current = 0, marked = -1, unmarked = -1;
    if (!*shown)
        return;
    for (int i = 0; i < SIDES; ++i)
        if (rd16(game, (uint16_t)(SIDE_ALIVE + 2 * i)))
            ++alive;
    if (!alive)
        return;
    for (int i = 0; i < SIDES; ++i) {
        x[i] = 0;
        side[i] = -1;
        mark[i] = 0;
        unmark[i] = 0;
    }
    for (int i = 0; i < SIDES; ++i) {
        int16_t s = rd16(game, (uint16_t)(TURN_ORDER + 2 * i));
        if (!rd16(game, (uint16_t)(SIDE_ALIVE + 2 * s)))
            continue;
        side[placed] = s;
        x[placed] = (int16_t)((SIDES - alive + placed) * BANNER_STEP + BANNER_X);
        if (s == rd16(game, CURRENT_SIDE))
            current = placed;
        ++placed;
    }
    /* The original's three cases: the first or only side (the last side before it), the last side, any other. */
    if (current == 0 || alive == 1) {
        mark[0] = alive > 1;
        unmark[alive - 1] = 1;
    } else {
        mark[current] = 1;
        unmark[current - 1] = 1;
    }
    if (full) {
        w2d_clearTurnOrderBar(origin);
        int16_t turn = W2D_CALL(w2d_l19_c_turnNumber)();
        W2D_CALL(w2d_l19_c_format)(text, FAR(DATA_SEGMENT, TURN_FORMAT), turn);
        W2D_CALL(w2d_l19_c_drawText)(TEXT_FONT, (int16_t)((SIDES - alive) * BANNER_STEP + TEXT_X - origin[0]),
                                     (int16_t)(BANNER_Y - origin[1]), text, 1, 0xff, 0xff, 0, 2);
        for (int i = 0; i < alive; ++i)
            W2D_CALL(w2d_l19_c_drawBanner)(side[i], 1, 0, (int16_t)(x[i] - origin[0]),
                                           (int16_t)(BANNER_Y - origin[1]));
    }
    for (int i = 0; i < alive; ++i)
        if (unmark[i])
            unmarked = (int16_t)i;
    for (int i = 0; i < alive; ++i)
        if (mark[i])
            marked = (int16_t)i;
    if (!full && unmarked >= 0 && !quiet)
        mark_side(BAR_COLOR, x[unmarked], side[unmarked], origin);
    if (!full && marked >= 0 && !quiet)
        mark_side(MARK_COLOR, x[marked], side[marked], origin);
}
