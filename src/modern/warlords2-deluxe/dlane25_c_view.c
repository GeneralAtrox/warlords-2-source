#include "dlane25_c.h"

/* The SVGA map view's redraws (Deluxe 2.2.4 bb3d:002d, 028e, 0383). Hidden ground: the byte table ds:0x3235,
   indexed by bb3d:1710's mask of the unseen squares around a square, holds 0x0e when the square must not be
   shown. The last centre drawn while hidden ground was near (flag byte, x word, y word) is kept in ds:0x333b
   by 002d and in ds:0x3340 by 0383, so a one-square step inside hidden ground still redraws once. */

enum { HIDDEN = 0x0e, ROWS = 9, ROW_PICTURE = 0x92, SQUARE = 0x28, VIEW_X = 0x10, VIEW_Y = 0x1e };
enum { ROW_WIDTH = 0x168, VIEW_RIGHT = 0x177, VIEW_BOTTOM = 0x185, SEEN_FLAG = 0, SEEN_X = 1, SEEN_Y = 3 };

/* |value| in 16 bits (CWD; XOR; SUB): -32768 stays negative. */
static int16_t abs16(int16_t value)
{
    const uint16_t sign = value < 0 ? 0xffffu : 0u;
    return (int16_t)((uint16_t)((uint16_t)value ^ sign) - sign);
}

static int hidden(const uint8_t *terrain, int16_t x, int16_t y, int16_t edges)
{
    return terrain[(uint16_t)W2D_CALL(w2d_l25_c_unseen)(x, y, edges)] == HIDDEN;
}

/* Whether the remembered centre is set and within one square of x,y. */
static int near_seen(const uint8_t *seen, int16_t x, int16_t y)
{
    return seen[SEEN_FLAG] && abs16((int16_t)(x - l25c_rd16(seen, SEEN_X))) <= 1 &&
           abs16((int16_t)(y - l25c_rd16(seen, SEEN_Y))) <= 1;
}

/* The checks 002d and 0383 share: 0 (forgetting the remembered centre) when the selected army or the view
   centre lies by hidden ground away from the last centre drawn; otherwise remembers the centre. */
static int may_draw(const uint8_t *game, const uint8_t *hide, const uint8_t *selected, const uint8_t *armies,
    const uint8_t *terrain, uint8_t *seen)
{
    const int16_t x = l25c_rd16(game, L25C_CENTRE_X), y = l25c_rd16(game, L25C_CENTRE_Y);
    if (!*hide) {
        seen[SEEN_FLAG] = 1;
    } else {
        const uint8_t *army = l25c_army(selected, armies);
        if (army) {
            const int16_t ax = l25c_rd16(army, L25C_ARMY_X), ay = l25c_rd16(army, L25C_ARMY_Y);
            if (hidden(terrain, ax, ay, 1) && !near_seen(seen, ax, ay)) {
                seen[SEEN_FLAG] = 0;
                return 0;
            }
        }
        if (hidden(terrain, x, y, 1)) {
            if (!near_seen(seen, x, y)) {
                seen[SEEN_FLAG] = 0;
                return 0;
            }
            seen[SEEN_FLAG] = 0;
        } else {
            seen[SEEN_FLAG] = 1;
        }
    }
    l25c_wr16(seen, SEEN_X, x);
    l25c_wr16(seen, SEEN_Y, y);
    W2D_CALL(w2d_l25_c_centre)(x, y);
    W2D_CALL(w2d_l25_c_redrawDisplay)();
    return 1;
}

/* Starts the cursor on the army square x,y and draws the army there when it is in view. */
static void mark_square(const uint8_t *game, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l25_c_cursorAnim)(x, y, 1, 0xff);
    if (W2D_CALL(w2d_l25_c_inView)(x, y))
        W2D_CALL(w2d_l25_c_drawArmy)((int16_t)(y + ROW_PICTURE - l25c_rd16(game, L25C_TOP)),
            (int16_t)(x - l25c_rd16(game, L25C_LEFT)), 0);
}

static void show_rows(void)
{
    for (int16_t row = 0; row < ROWS; ++row)
        W2D_CALL(w2d_l25_c_blit)((int16_t)(row + ROW_PICTURE), 0, 0, ROW_WIDTH, SQUARE, VIEW_X,
            (int16_t)(row * SQUARE + VIEW_Y));
}

/* Whether the view may be drawn at all: not on a computer side's turn (level 1) unless the view is local, and
   only with no dialog open (ds:0x37e2 <= 0) and the main screen shown (ds:0x1e22). */
static int view_open(const uint8_t *game, const int16_t *dialogs, const uint8_t *shown)
{
    const int16_t side = l25c_rd16(game, L25C_SIDE);
    if (l25c_rd16(game, (uint16_t)(L25C_LEVELS + (uint16_t)(2 * side))) == 1 && !l25c_rd16(game, L25C_LOCAL_VIEW))
        return 0;
    return *dialogs <= 0 && *shown;
}

/* 2.2.4 bb3d:002d: redraws the map view around the view centre and marks the selected army; in a remote game
   (ds:0x7840 and game 0x124) without ds:0x00ad the view is blanked instead. 1 when drawn. */
uint8_t w2d_refreshMapView(const uint8_t *game, const int16_t *dialogs, const uint8_t *shown,
    const uint8_t *network, const uint8_t *quiet, const uint8_t *hide, const uint8_t *selected,
    const uint8_t *armies, const uint8_t *terrain, uint8_t *seen, const uint8_t *grid)
{
    if (!view_open(game, dialogs, shown))
        return 0;
    if (*network && l25c_rd16(game, L25C_REMOTE) && !*quiet) {
        W2D_CALL(w2d_l25_c_setColor)(0);
        W2D_CALL(w2d_l25_c_fillRect)(VIEW_X, VIEW_Y, VIEW_RIGHT, VIEW_BOTTOM);
        return 1;
    }
    if (!may_draw(game, hide, selected, armies, terrain, seen))
        return 0;
    const uint8_t *army = l25c_army(selected, armies);
    if (army) {
        const int16_t x = l25c_rd16(army, L25C_ARMY_X), y = l25c_rd16(army, L25C_ARMY_Y);
        const uint16_t at = (uint16_t)((uint16_t)(x - l25c_rd16(game, L25C_LEFT)) * 9u +
                                       (uint16_t)(y - l25c_rd16(game, L25C_TOP)));
        if (grid[at] != HIDDEN)
            mark_square(game, x, y);
    }
    show_rows();
    return 1;
}

/* 2.2.4 bb3d:028e: redraws the one square x,y of the view when it is in view, the view may be drawn and the
   centre is not by hidden ground. */
void w2d_redrawMapViewSquare(int16_t x, int16_t y, const uint8_t *game, const int16_t *dialogs,
    const uint8_t *shown, const uint8_t *hide, const uint8_t *terrain)
{
    if (l25c_rd16(game, L25C_LEFT) > x || l25c_rd16(game, L25C_RIGHT) < x || l25c_rd16(game, L25C_TOP) > y ||
        l25c_rd16(game, L25C_BOTTOM) < y)
        return;
    if (*dialogs > 0 || !*shown || !l25c_rd16(game, L25C_LOCAL_VIEW))
        return;
    if (*hide && hidden(terrain, l25c_rd16(game, L25C_CENTRE_X), l25c_rd16(game, L25C_CENTRE_Y), 0))
        return;
    W2D_CALL(w2d_l25_c_redrawDisplay)();
    const int16_t row = (int16_t)(y - l25c_rd16(game, L25C_TOP));
    const int16_t left = (int16_t)((x - l25c_rd16(game, L25C_LEFT)) * SQUARE);
    W2D_CALL(w2d_l25_c_blit)((int16_t)(row + ROW_PICTURE), left, 0, SQUARE, SQUARE, (int16_t)(left + VIEW_X),
        (int16_t)(row * SQUARE + VIEW_Y));
}

/* 2.2.4 bb3d:0383: as 002d without the remote blanking, marking the square x,y instead of the selected army
   (its own remembered centre ds:0x3340). 1 when drawn. */
uint8_t w2d_refreshMapViewAt(int16_t x, int16_t y, const uint8_t *game, const int16_t *dialogs,
    const uint8_t *shown, const uint8_t *hide, const uint8_t *selected, const uint8_t *armies,
    const uint8_t *terrain, uint8_t *seen)
{
    if (!view_open(game, dialogs, shown) || !may_draw(game, hide, selected, armies, terrain, seen))
        return 0;
    mark_square(game, x, y);
    show_rows();
    return 1;
}
