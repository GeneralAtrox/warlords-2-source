#include "dlane25_c.h"

/* Moving the SVGA map view (Deluxe 2.2.4 bb3d:000f, 0838, 08a4, 0a2c, 0ad0). bb3d:0926 (centre the view on a
   square, clamped, and redraw) is reached through its hook; its arithmetic is live in map_window.c redraw. */

enum { PAGE = 9 };

/* 2.2.4 bb3d:000f: an empty far routine (PUSH BP; MOV BP,SP; POP BP; RETF). */
void w2d_mapViewNoop(void)
{
}

/* The selected army's square, else the view centre. */
static void focus(const uint8_t *game, const uint8_t *selected, const uint8_t *armies, int16_t *x, int16_t *y)
{
    const uint8_t *army = l25c_army(selected, armies);
    *x = army ? l25c_rd16(army, L25C_ARMY_X) : l25c_rd16(game, L25C_CENTRE_X);
    *y = army ? l25c_rd16(army, L25C_ARMY_Y) : l25c_rd16(game, L25C_CENTRE_Y);
}

/* 2.2.4 bb3d:0838: centres the view on the selected army (on the view centre when there is none or the army
   is off the map, x or y -1). */
void w2d_centreMapOnSelection(const uint8_t *game, const uint8_t *selected, const uint8_t *armies)
{
    int16_t x, y;
    focus(game, selected, armies, &x, &y);
    if (x == -1 || y == -1) {
        x = l25c_rd16(game, L25C_CENTRE_X);
        y = l25c_rd16(game, L25C_CENTRE_Y);
    }
    W2D_CALL(w2d_l25_c_centreView)(x, y);
}

/* 2.2.4 bb3d:08a4: redraws the view when the selected army (else the view centre) is inside the view bounds,
   else centres the view on it. */
void w2d_showSelectionInView(const uint8_t *game, const uint8_t *selected, const uint8_t *armies)
{
    int16_t x, y;
    focus(game, selected, armies, &x, &y);
    if (l25c_rd16(game, L25C_LEFT) <= x && l25c_rd16(game, L25C_RIGHT) >= x && l25c_rd16(game, L25C_TOP) <= y &&
        l25c_rd16(game, L25C_BOTTOM) >= y)
        W2D_CALL(w2d_l25_c_refresh)();
    else
        W2D_CALL(w2d_l25_c_centreView)(x, y);
}

static void step(uint8_t *game, unsigned at, int16_t by)
{
    l25c_wr16(game, at, (int16_t)(l25c_rd16(game, at) + by));
}

/* 2.2.4 bb3d:0a2c: moves the view centre one square toward a compass point (0 north, then clockwise to 7
   north-west; jump table bb3d:0ac0), centres the view there and notifies the view. */
void w2d_scrollMapView(int16_t direction, uint8_t *game)
{
    static const int8_t dx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    static const int8_t dy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    if ((uint16_t)direction <= 7) {
        step(game, L25C_CENTRE_Y, dy[direction]);
        step(game, L25C_CENTRE_X, dx[direction]);
    }
    W2D_CALL(w2d_l25_c_centreView)(l25c_rd16(game, L25C_CENTRE_X), l25c_rd16(game, L25C_CENTRE_Y));
    W2D_CALL(w2d_l25_c_notifyView)();
}

/* 2.2.4 bb3d:0ad0: moves the view centre a page (9 squares) north (0), east (2), south (4) or west (6); the odd
   points do nothing (jump table bb3d:0b35). Then centres the view there. */
void w2d_pageMapView(int16_t direction, uint8_t *game)
{
    switch ((uint16_t)direction) {
    case 0: step(game, L25C_CENTRE_Y, -PAGE); break;
    case 2: step(game, L25C_CENTRE_X, PAGE); break;
    case 4: step(game, L25C_CENTRE_Y, PAGE); break;
    case 6: step(game, L25C_CENTRE_X, -PAGE); break;
    default: break;
    }
    W2D_CALL(w2d_l25_c_centreView)(l25c_rd16(game, L25C_CENTRE_X), l25c_rd16(game, L25C_CENTRE_Y));
}
