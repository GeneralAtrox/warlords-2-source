#include "dlane23_a.h"

/* Main-screen panels and dragging an army's route (Deluxe 2.2.4, segment 91a2). */

enum { PANEL_COLOR = 1, AREA_PANEL = 0xc, VIEW = 9 };
enum { VIEW_TOP = 0x175, VIEW_LEFT = 0x177, VIEW_BOTTOM = 0x179, VIEW_RIGHT = 0x17b };
enum { CENTRE_X = 0x17d, CENTRE_Y = 0x17f };

/* 2.2.4 91a2:1ee8: fills the two main-screen panel rectangles (ds:0x1e37 first, then ds:0x1e2f; left, top,
   right, bottom) in colour 1, then b980:038d. */
void w2d_blankMainPanels(const int16_t *rects)
{
    W2D_CALL(w2d_l23_a_setColor)(PANEL_COLOR);
    W2D_CALL(w2d_l23_a_fillRect)(rects[4], rects[5], rects[6], rects[7]);
    W2D_CALL(w2d_l23_a_fillRect)(rects[0], rects[1], rects[2], rects[3]);
    W2D_CALL(w2d_l23_a_clearRedraw)();
}

/* 2.2.4 91a2:1f2a: the far entry other segments use to grey the main-screen buttons (91a2:0605). */
void w2d_disableMainButtons(void)
{
    W2D_CALL(w2d_l23_a_greyButtons)();
}

/* 2.2.4 91a2:1f33: when no dialog is open (ds:0x37e2) and the main screen is shown (ds:0x1e22), turns the army
   panel's area off and restores the screen under it (the rectangle ds:0x1e23-0x1e29). */
void w2d_restorePanelRect(const int16_t *dialogs, const uint8_t *shown)
{
    if (*dialogs != 0 || !shown[0])
        return;
    W2D_CALL(w2d_l23_a_disableArea)(AREA_PANEL);
    W2D_CALL(w2d_l23_a_restoreRect)(l23a_rd16(shown, 1), l23a_rd16(shown, 3), l23a_rd16(shown, 5),
        l23a_rd16(shown, 7));
}

static void step(uint8_t *game, unsigned at, int16_t delta)
{
    l23a_wr16(game, at, (int16_t)(l23a_rd16(game, at) + delta));
}

static void recentre(uint8_t *game)
{
    W2D_CALL(w2d_l23_a_centreView)(l23a_rd16(game, CENTRE_X), l23a_rd16(game, CENTRE_Y));
}

/* 2.2.4 91a2:2007: the selected army's route follows a drag over the 9x9 tactical view (x, y in squares). Off the
   view the centre moves one square that way. On a new square (remembered in last): the army's own square clears
   its route when clear is set; any other square moves the view when it is on an edge and routes the group there. */
void w2d_dragArmyPath(int16_t x, int16_t y, const uint8_t *selected, const uint8_t *armies, uint8_t *game,
    int16_t *last, const uint8_t *clear)
{
    if (!(l23a_rd16(selected, 0) | l23a_rd16(selected, 2)))
        return;
    if (x < 0 || x >= VIEW || y < 0 || y >= VIEW) {
        if (x < 0)
            step(game, CENTRE_X, -1);
        else if (x >= VIEW)
            step(game, CENTRE_X, 1);
        if (y < 0)
            step(game, CENTRE_Y, -1);
        else if (y >= VIEW)
            step(game, CENTRE_Y, 1);
        recentre(game);
        return;
    }
    const int16_t sx = (int16_t)(l23a_rd16(game, VIEW_LEFT) + x);
    const int16_t sy = (int16_t)(l23a_rd16(game, VIEW_TOP) + y);
    if (last[0] == sx && last[1] == sy)
        return;
    last[0] = sx;
    last[1] = sy;
    const uint8_t *army = l23a_army(selected, armies);
    if (l23a_rd16(army, 0) == sx && l23a_rd16(army, 2) == sy) {
        if (*clear)
            W2D_CALL(w2d_l23_a_clearOrder)();
        return;
    }
    if (l23a_rd16(game, VIEW_LEFT) == sx)
        step(game, CENTRE_X, -1);
    else if (l23a_rd16(game, VIEW_RIGHT) == sx)
        step(game, CENTRE_X, 1);
    if (l23a_rd16(game, VIEW_TOP) == sy)
        step(game, CENTRE_Y, -1);
    else if (l23a_rd16(game, VIEW_BOTTOM) == sy)
        step(game, CENTRE_Y, 1);
    recentre(game);
    W2D_CALL(w2d_l23_a_groupPath)(1, 0, sx, sy);
}
