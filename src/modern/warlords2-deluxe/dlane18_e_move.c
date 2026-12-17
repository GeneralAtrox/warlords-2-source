#include "dlane18_e.h"

#include <string.h>

/* Human army movement commands of Deluxe 2.2.4 (overlay segment 9789): the route shown for a chosen square, the
   keypad, one step in a direction and moving every army with an order. Callees are the original routines. */

typedef char l18e_army_record_check[sizeof(W2DArmy) == 22 ? 1 : -1];

enum { GROUP_SIZE = 8 };
enum { VISIBLE_FOR_SIDE = 1, CENTRE_KEY = '5', ENCOUNTER_ARMY = 3, ENCOUNTER_CITY = 5 };
enum { MOVED_THIS_TURN = 0x200 };

static uint8_t *cell(uint8_t *cells, int i)
{
    return cells + 4 * i;
}

static W2DArmy *selected_army(const uint8_t *cells, uint8_t *armies)
{
    return l18e_army(armies, l18e_far(cells + L18E_SELECTED));
}

/* 2.2.4 9789:0000: a chosen square becomes the group's order and its route is shown. click records whether the
   square differs from the selected army's when the choice starts; a square that cannot be seen does nothing; the
   selected army's own square cancels the order. Otherwise every group member takes the order, and when no route is
   found it is taken back. The route is drawn from the selected army, its affordable steps counted with the group's
   movement (the selected army's in single mode) and the map centred on it. */
void w2d_setGroupMovePath(int16_t click, int16_t notify, int16_t x, int16_t y, uint8_t *cells, uint8_t *armies,
                          uint8_t *clicked, uint8_t *moved, const uint8_t *mode, const int16_t *points,
                          int16_t *affordable, const uint8_t *move, const uint8_t *path, const uint8_t *costs)
{
    W2DArmy *selected = selected_army(cells, armies);
    if (!selected)
        return;
    if ((uint8_t)click) {
        if (!*clicked || !*moved)
            *moved = selected->position.x != x || selected->position.y != y;
        *clicked = 1;
    }
    if (!W2D_CALL(w2d_l18e_visible)(VISIBLE_FOR_SIDE, x, y))
        return;
    if (selected->position.x == x && selected->position.y == y) {
        if (*moved)
            W2D_CALL(w2d_l18e_clearOrder)();
        return;
    }
    for (int i = 0; i < GROUP_SIZE; ++i) {
        W2DArmy *army = l18e_army(armies, l18e_far(cell(cells, i)));
        if (army) {
            army->order.x = x;
            army->order.y = y;
        }
    }
    W2D_CALL(w2d_l18e_setMoveData)(move, path);
    if (!W2D_CALL(w2d_l18e_testMovement)(move)) {
        for (int i = 0; i < GROUP_SIZE; ++i) {
            W2DArmy *army = l18e_army(armies, l18e_far(cell(cells, i)));
            if (army) {
                army->order.x = army->order.y = -1;
                W2D_CALL(w2d_l18e_updateArmy)(l18e_far(cell(cells, i)));
            }
        }
        W2D_CALL(w2d_l18e_invalidOrder)();
        return;
    }
    for (int i = 0; i < GROUP_SIZE; ++i)
        if (l18e_far(cell(cells, i)))
            W2D_CALL(w2d_l18e_updateArmy)(l18e_far(cell(cells, i)));
    W2D_CALL(w2d_l18e_routePreview)(selected->position.x, selected->position.y, path);
    *affordable = W2D_CALL(w2d_l18e_costing)(move, *mode ? *points : selected->movement, costs);
    W2D_CALL(w2d_l18e_centreMap)(selected->position.x, selected->position.y);
    if ((uint8_t)notify)
        W2D_CALL(w2d_l18e_notifyView)();
}

/* 2.2.4 9789:01e3: the numeric keypad. 5 is handed to bb3d:0838; the other digits step the selected army towards
   their compass point (8 north, 9 north-east, 6 east and so on clockwise). The caller (91a2:13b8) passes only the
   digits; for any other key the original would pass its caller's SI. */
void w2d_keypadMove(int16_t key)
{
    static const int8_t direction[9] = {5, 4, 3, 6, -1, 2, 7, 0, 1};
    const uint8_t digit = (uint8_t)key;
    if (digit == CENTRE_KEY) {
        W2D_CALL(w2d_l18e_keypadCentre)();
        return;
    }
    if (digit >= '1' && digit <= '9')
        W2D_CALL(w2d_l18e_step)(direction[digit - '1']);
}

/* 2.2.4 9789:04e2: the selected army moves one square in a direction (lordsCurmv0's 0-8) through 9789:0c3d; an
   enemy army (3) or city (5) there is handed to 8360:0000. Then, in group mode, every group member's order is cleared
   (the hero cell is not visited), and the selected army's. work holds the square for lordsCurmv0, left zero. */
void w2d_stepSelectedArmy(int16_t direction, const uint8_t *cells, uint8_t *armies, const uint8_t *mode,
                          uint8_t *work)
{
    W2DArmy *selected = selected_army(cells, armies);
    l18e_wr16(work, 0, selected->position.x);
    l18e_wr16(work, 2, selected->position.y);
    W2D_CALL(w2d_l18e_nextSquare)(work, work + 2, direction);
    const int16_t x = l18e_rd16(work, 0), y = l18e_rd16(work, 2);
    memset(work, 0, 4);
    const int16_t result = W2D_CALL(w2d_l18e_moveTo)(x, y);
    if (result == ENCOUNTER_ARMY || result == ENCOUNTER_CITY)
        W2D_CALL(w2d_l18e_encounter)(x, y);
    if (*mode) {
        for (int i = GROUP_SIZE - 1; i >= 0; --i) {
            W2DArmy *army = l18e_army(armies, l18e_far(cells + 4 * i));
            if (army)
                army->order.x = army->order.y = -1;
        }
    }
    selected->order.x = selected->order.y = -1;
}

/* 2.2.4 9789:0596: the selected army follows its order, then each army findNextStandingArmy hands out is marked as
   moved; one with an order is selected with its group (ab5f:0703) and sent on along the selected army's order. */
void w2d_moveAllArmies(const uint8_t *cells, uint8_t *armies)
{
    const W2DArmy *selected = selected_army(cells, armies);
    if (selected && selected->order.x >= 0)
        W2D_CALL(w2d_l18e_sendOrder)(selected->order.x, selected->order.y);
    uint32_t far;
    while ((far = W2D_CALL(w2d_l18e_nextStanding)()) != 0) {
        W2DArmy *army = l18e_army(armies, far);
        army->flags |= MOVED_THIS_TURN;
        if (army->order.x < 0)
            continue;
        W2D_CALL(w2d_l18e_selectGroup)(far);
        W2D_CALL(w2d_l18e_finishOrderView)();
        selected = selected_army(cells, armies);
        W2D_CALL(w2d_l18e_sendOrder)(selected->order.x, selected->order.y);
    }
    W2D_CALL(w2d_l18e_notifyView)();
}
