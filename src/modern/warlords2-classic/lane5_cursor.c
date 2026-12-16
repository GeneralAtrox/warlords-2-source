#include "lane5_calls.h"
#include "human_orders.h"

enum { NORTH = 0, WEST = 2, SOUTH = 4, EAST = 6, CENTRE_X = 8, CENTRE_Y = 10 };

static void pan(uint8_t *view, int dx, int dy)
{
    int16_t x = (int16_t)(l4_word(view, CENTRE_X) + dx);
    int16_t y = (int16_t)(l4_word(view, CENTRE_Y) + dy);
    l4_put(view, CENTRE_X, x);
    l4_put(view, CENTRE_Y, y);
    W2C_CALL(w2c_l5Center)(x, y);
}

static int on_map(int x, int y)
{
    return x >= 16 && x < 376 && y >= 30 && y < 390;
}

/* 8065:0e04 */
void w2c_panFromMouseMotion(const uint8_t *held, const uint8_t *centre, uint8_t *drag)
{
    int16_t dx, dy;
    if (!l4_word(held, 0)) {
        l4_putLong(drag, 8, l4_long(centre, 0));
        W2C_CALL(w2c_l5Delta)(&dx, &dy);
        l4_putLong(drag, 0, 0);
        l4_putLong(drag, 4, 0);
        return;
    }
    W2C_CALL(w2c_l5Delta)(&dx, &dy);
    uint32_t x = l4_long(drag, 0) - (uint32_t)(int32_t)dx;
    uint32_t y = l4_long(drag, 4) - (uint32_t)(int32_t)(dy / 2);
    l4_putLong(drag, 0, x);
    l4_putLong(drag, 4, y);
    int16_t col = (int16_t)(l4_word(drag, 8) + (int32_t)x / 40);
    int16_t line = (int16_t)(l4_word(drag, 10) + (int32_t)y / 40);
    if (col != l4_word(centre, 0) || line != l4_word(centre, 2)) W2C_CALL(w2c_l5Center)(col, line);
}

/* 8065:0b3b */
void w2c_trackArmyRouteDrag(int16_t x, int16_t y, const uint8_t *leader, const uint8_t *army,
    uint8_t *view, uint8_t *last, uint8_t *mouse)
{
    if (!l4_long(leader, 0)) return;
    int left = l4_word(view, WEST), top = l4_word(view, NORTH);
    int ax = l4_word(army, 0), ay = l4_word(army, 2);
    if (x < 0 && y < 0) {
        W2C_CALL(w2c_l5Cursor)(mouse);
        int mx = l4_word(mouse, 0), my = l4_word(mouse, 2);
        l4_putLong(mouse, 0, 0);
        if (on_map(mx, my) && ax == left + (mx - 16) / 40 && ay == top + (my - 30) / 40) return;
        W2C_CALL(w2c_l5Move)(l4_word(army, 18), l4_word(army, 20));
        W2C_CALL(w2c_l5Buttons)();
        l4_putLong(last, 0, UINT32_MAX);
        return;
    }
    if (!on_map(x, y)) {
        int dx = (x >= 376) - (x < 16);
        int dy = (y >= 390) - (y < 30);
        /* The original scrolls down at the upper right, even outside the map. */
        pan(view, dx, dx > 0 && dy < 0 ? 1 : dy);
        return;
    }
    int col = left + (x - 16) / 40, line = top + (y - 30) / 40;
    if (col == l4_word(last, 0) && line == l4_word(last, 2)) return;
    l4_put(last, 0, col);
    l4_put(last, 2, line);
    if (col == ax && line == ay) return;
    int dx = (col == l4_word(view, EAST)) - (col == left);
    int dy = (line == l4_word(view, SOUTH)) - (line == top);
    if (dx || dy) pan(view, dx, dx > 0 ? -dy : dy);
    W2C_CALL(w2c_l5Destination)(1, 0);
}

/* 8065:0fe9 */
void w2c_clearGroupRouteCommand(const uint8_t *leader, const uint8_t *slots, uint8_t *armies,
    uint8_t *moves)
{
    W2cTurn turn = {0};
    W2cArmyWorld world = {0};
    W2cSelection selection = {0};
    W2cSelectedArmy member[8] = {0};
    turn.world = &world;
    world.selection = &selection;
    for (int i = 0; i < 8; ++i) {
        member[i].destination.x = l4_word(armies, 22 * i + 18);
        member[i].destination.y = l4_word(armies, 22 * i + 20);
        if (l4_long(slots, 4 * i))
            selection.armies[i] = member + ((uint16_t)l4_word(slots, 4 * i) - 0x8880) / 22;
    }
    if (l4_long(leader, 0))
        selection.leader = member + ((uint16_t)l4_word(leader, 0) - 0x8880) / 22;
    if (w2c_orderClearRoute(&turn)) {
        for (int i = 0; i < 8; ++i) {
            l4_put(armies, 22 * i + 18, member[i].destination.x);
            l4_put(armies, 22 * i + 20, member[i].destination.y);
        }
        l4_put(moves, 0, selection.preview.count);
        W2C_CALL(w2c_l4DrawTactical)();
    }
    W2C_CALL(w2c_l5Buttons)();
}
