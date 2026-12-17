#include "dlane23_b.h"

/* The main screen's army buttons and map dragging (Deluxe 2.2.4, segment 91a2). Every button notifies the view
   (1b94:0211) after its command; the map is centred through bb3d:0926 (x, y). */

enum { GROUP_SIZE = 8, GROUP_CELL = 4, HELP_GROUP = 8 };
enum { HELP_MOUSE = 0x1e80, HELP_KEYS = 0x1e8b };

static void centre(int16_t x, int16_t y)
{
    W2D_CALL(w2d_l23_b_centre)(x, y);
}

static void notify_view(void)
{
    W2D_CALL(w2d_l23_b_notifyView)();
}

/* 2.2.4 91a2:2171: drags the map with the pointer. The first call (ds:0x1e47 clear) starts the drag and keeps the
   grab point relative to the view's top-left corner (ds:0x8bd6/0x8bd8); each later call that finds the square
   moved centres the view on its centre less the move and keeps the square. */
void w2d_dragMapView(int16_t x, int16_t y, uint8_t *dragging, int16_t *anchor, const uint8_t *game)
{
    if (!*dragging) {
        *dragging = 1;
        anchor[0] = (int16_t)(x - l23b_rd16(game, L23B_VIEW_LEFT));
        anchor[1] = (int16_t)(y - l23b_rd16(game, L23B_VIEW_TOP));
        return;
    }
    const int16_t dx = (int16_t)(x - anchor[0]), dy = (int16_t)(y - anchor[1]);
    if (dx == 0 && dy == 0)
        return;
    centre((int16_t)(l23b_rd16(game, L23B_CENTRE_X) - dx), (int16_t)(l23b_rd16(game, L23B_CENTRE_Y) - dy));
    anchor[0] = x;
    anchor[1] = y;
}

/* 2.2.4 91a2:21fd: the Next button selects the next group. */
void w2d_pressNextButton(void)
{
    W2D_CALL(w2d_l23_b_nextGroup)();
    notify_view();
}

/* 2.2.4 91a2:220c: without a selected army the next group, else the group is quit. */
void w2d_pressQuitGroupButton(const uint8_t *selected)
{
    if (l23b_far(selected) == 0)
        W2D_CALL(w2d_l23_b_nextGroup)();
    else
        W2D_CALL(w2d_l23_b_quitGroup)();
    notify_view();
}

/* 2.2.4 91a2:222a: deactivates the selected stack. */
void w2d_pressDeactivateButton(void)
{
    W2D_CALL(w2d_l23_b_deactivate)();
    notify_view();
}

/* 2.2.4 91a2:2264: deselects. */
void w2d_pressDeselectButton(void)
{
    W2D_CALL(w2d_l23_b_deselect)();
    notify_view();
}

/* 2.2.4 91a2:23fc: shows the mouse and the keyboard help pages. */
void w2d_showControlsHelp(void)
{
    W2D_CALL(w2d_l23_b_page)(HELP_GROUP, L23B_DATA(HELP_MOUSE));
    W2D_CALL(w2d_l23_b_page)(HELP_GROUP, L23B_DATA(HELP_KEYS));
    notify_view();
}

/* 2.2.4 91a2:2239: centres the map on the selected army; nothing without one. */
void w2d_centreSelectedArmy(const uint8_t *selected, const uint8_t *armies)
{
    const int32_t slot = l23b_slot(selected);
    if (slot < 0)
        return;
    const uint8_t *army = armies + slot;
    centre(l23b_rd16(army, L23B_ARMY_X), l23b_rd16(army, L23B_ARMY_Y));
    notify_view();
}

/* 2.2.4 91a2:2273 (W3 Mainscr.cpp doTogglePath): an army with an order in view is centred on its order, or back
   on itself when the order is the centre already; out of view or without an order, on itself. */
void w2d_doTogglePath(const uint8_t *selected, const uint8_t *armies, const uint8_t *game)
{
    const int32_t slot = l23b_slot(selected);
    if (slot >= 0) {
        const uint8_t *army = armies + slot;
        const int16_t x = l23b_rd16(army, L23B_ARMY_X), y = l23b_rd16(army, L23B_ARMY_Y);
        const int16_t to_x = l23b_rd16(army, L23B_ORDER_X), to_y = l23b_rd16(army, L23B_ORDER_Y);
        const int in_view = x >= l23b_rd16(game, L23B_VIEW_LEFT) && x <= l23b_rd16(game, L23B_VIEW_RIGHT) &&
                            y >= l23b_rd16(game, L23B_VIEW_TOP) && y <= l23b_rd16(game, L23B_VIEW_BOTTOM);
        if (to_x >= 0 && to_y >= 0 && in_view &&
            (to_x != l23b_rd16(game, L23B_CENTRE_X) || to_y != l23b_rd16(game, L23B_CENTRE_Y)))
            centre(to_x, to_y);
        else
            centre(x, y);
    }
    notify_view();
}

/* 2.2.4 91a2:2380: when the selected army has an order, every army of the group (ds:0x8028) loses its order,
   the move count ds:0x3335 is cleared and the map redrawn. The view is notified unless a network game waits. */
void w2d_cancelGroupPath(const uint8_t *selected, const uint8_t *group, uint8_t *armies, int16_t *moves,
    const uint8_t *network, const uint8_t *local)
{
    const int32_t slot = l23b_slot(selected);
    if (slot >= 0 && l23b_rd16(armies + slot, L23B_ORDER_X) >= 0 && l23b_rd16(armies + slot, L23B_ORDER_Y) >= 0) {
        for (int i = 0; i < GROUP_SIZE; ++i) {
            const int32_t member = l23b_slot(group + GROUP_CELL * i);
            if (member < 0)
                continue;
            l23b_wr16(armies + member, L23B_ORDER_X, -1);
            l23b_wr16(armies + member, L23B_ORDER_Y, -1);
        }
        *moves = 0;
        W2D_CALL(w2d_l23_b_drawMap)();
    }
    if (!*network || *local)
        notify_view();
}
