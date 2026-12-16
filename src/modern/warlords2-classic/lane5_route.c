#include "lane5_calls.h"
/* Compare-only view of the private route handler. The executable already
 * compiles game_orders.c. Supply only the screen services its other orders
 * reference, so the comparison DLL does not need the Windows UI. */
#ifdef W2C_COMPARE
#include "../common/w2_screen.h"
#define WARLORDS2_CLASSIC_UI_KIT_H
typedef struct W2cUi { W2Screen *screen; } W2cUi;
#include "game_orders.c"

W2cGame w2c_game;
double w2_screenMillis(W2Screen *screen) { (void)screen; return 0; }
void w2c_gameDrawTactical(W2cGameScreen *s) { (void)s; }
void w2c_gameDrawStrategic(W2cGameScreen *s) { (void)s; }
void w2c_gameButtonsAndMenus(W2cGameScreen *s) { (void)s; }

/* 8065:0f3f */
void w2c_commandCentreOnRoute(const uint8_t *leader, const uint8_t *army, uint8_t *view)
{
    if (l4_long(leader, 0)) {
        W2cSelectedArmy selected = {0};
        selected.position.x = l4_word(army, 0);
        selected.position.y = l4_word(army, 2);
        selected.destination.x = l4_word(army, 18);
        selected.destination.y = l4_word(army, 20);
        g->selection.leader = &selected;
        g->selection.viewport.x = l4_word(view, 2);
        g->selection.viewport.y = l4_word(view, 0);
        g->new_world.viewport.x = l4_word(view, 8);
        g->new_world.viewport.y = l4_word(view, 10);
        centre_on_route();
        g->selection.leader = NULL;
        W2cPoint p = g->new_world.viewport;
        l4_put(view, 0, p.y - 4);
        l4_put(view, 2, p.x - 4);
        l4_put(view, 4, p.y + 4);
        l4_put(view, 6, p.x + 4);
        l4_put(view, 8, p.x);
        l4_put(view, 10, p.y);
        W2C_CALL(w2c_l4DrawTactical)();
    }
    W2C_CALL(w2c_l5Buttons)();
}
#endif
