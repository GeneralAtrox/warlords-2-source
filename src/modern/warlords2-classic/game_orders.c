#include "game_orders.h"
#include "game_world.h"
#include "human_orders.h"
#include <stdio.h>

enum { TACTICAL_X = 16, TACTICAL_Y = 30, TILE = 40, VIEW = 9, HOME_KEY = 0x147, END_KEY = 0x14f, DEL_KEY = 0x153,
       END_TURN_KEY = 0x112 };

static W2cGame *const g = &w2c_game;
static const int8_t step_x[8] = {0, 1, 1, 1, 0, -1, -1, -1}, step_y[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

static int16_t clamp16(int v, int lo, int hi)
{
    return (int16_t)(v < lo ? lo : v > hi ? hi : v);
}

static void say(const W2cGameScreen *s, const char *what)
{
    const W2cSelectedArmy *a = g->selection.leader;
    double ms = w2_screenMillis(s->ui->screen);
    if (a)
        printf("%.1f ms: %s: army %d at %d,%d, route %d,%d, group of %d, view at %d,%d\n", ms, what,
               (int)(a - g->armies), a->position.x, a->position.y, a->destination.x, a->destination.y,
               g->world.group_count, g->new_world.viewport.x, g->new_world.viewport.y);
    else
        printf("%.1f ms: %s: no army selected, view at %d,%d\n", ms, what, g->new_world.viewport.x,
               g->new_world.viewport.y);
    fflush(stdout);
}

/* 8611:006c, 834b:0000 and 8065:0174. */
static int done(W2cGameScreen *s, const char *what)
{
    w2c_gameDrawTactical(s);
    w2c_gameDrawStrategic(s);
    w2c_gameButtonsAndMenus(s);
    say(s, what);
    return 1;
}

/* 8611:0629: the view's centre, kept 4 tiles in from the edges. */
static void centre(W2cPoint p)
{
    g->new_world.viewport.x = clamp16(p.x, 4, W2C_MAP_WIDTH - 5);
    g->new_world.viewport.y = clamp16(p.y, 4, W2C_MAP_HEIGHT - 5);
}

/* 8611:0723: one tile in direction 0..7 (N, NE, E, SE, S, SW, W, NW). */
static void scroll(int direction)
{
    W2cPoint p = g->new_world.viewport;
    p.x = (int16_t)(p.x + step_x[direction]);
    p.y = (int16_t)(p.y + step_y[direction]);
    centre(p);
}

/* 8065:0f3f: to the stack's destination when the stack is in view and the
 * view is not already there, else to the stack. */
static void centre_on_route(void)
{
    const W2cSelectedArmy *a = g->selection.leader;
    if (!a)
        return;
    W2cPoint low = g->selection.viewport, c = g->new_world.viewport, d = a->destination;
    int seen = a->position.x >= low.x && a->position.x < low.x + VIEW && a->position.y >= low.y &&
               a->position.y < low.y + VIEW;
    if (d.x >= 0 && d.y >= 0 && seen && (d.x != c.x || d.y != c.y))
        centre(d);
    else
        centre(a->position);
}

int w2c_gameOrderButton(W2cGameScreen *s, int id)
{
    W2cTurn *t = &g->turn;
    const W2cSelectedArmy *a = g->selection.leader;
    if (w2c_humanOrdersState(t) != W2C_ORDERS_OPEN)
        return 0;
    switch (id) {
    case 0xad:  /* 17be:04f3: 1c8c:01fd to the destination */
        if (a)
            w2c_orderMove(t, a->destination, 0);
        return done(s, "Move");
    case 0xae: w2c_orderNext(t); return done(s, "Next army");                     /* 8065:0ec9 */
    case 0xaf: w2c_orderSkip(t); return done(s, "Army done, next");               /* 8065:0ed7 */
    case 0xb0: w2c_orderDefend(t); return done(s, "Defend");                      /* 8065:0ef4 */
    case 0xb1:                                                                    /* 8065:0f02 */
        if (a)
            centre(a->position);
        return done(s, "Centre on army");
    case 0xb2: w2c_orderDeselect(t); return done(s, "Deselect");                  /* 8065:0f26 */
    case 0xba: centre_on_route(); return done(s, "Centre on route");              /* 8065:0f3f */
    case 0xbb: w2c_orderClearRoute(t); return done(s, "Clear route");             /* 8065:0fe9 */
    case 0xf0:                                                                    /* 89e0:0a55 */
        if (a)
            w2c_orderGroup(t, W2C_GROUP_JOIN, 0);
        return done(s, "Join all");
    case 0xf1: w2c_orderGroup(t, W2C_GROUP_SPLIT, 0); return done(s, "Separate all"); /* 89e0:0a99 */
    default: break;
    }
    if (id >= 0xe0 && id <= 0xe7) {                                               /* 89e0:0963 */
        w2c_orderGroup(t, W2C_GROUP_TOGGLE, id - 0xe0);
        return done(s, "Army in or out of the group");
    }
    if (id >= 0xe8 && id <= 0xef) {                                               /* 89e0:0910 */
        w2c_orderGroup(t, W2C_GROUP_SELECT, id - 0xe8);
        return done(s, "Group picked");
    }
    if (id >= 0x140 && id <= 0x147) {                                             /* 8611:0723 */
        scroll(id - 0x140);
        return done(s, "Scroll");
    }
    return 0;
}

/* 6536:0000 (Search, z). */
static int search(W2cGameScreen *s)
{
    static const char *const found[] = {"nothing", "an empty ruin", "an item", "gold", "allies", "death"};
    int16_t value;
    W2cRuinResult ruin;
    char text[80];
    switch (w2c_orderSiteSearch(&g->turn, &value, &ruin)) {
    case W2C_SEARCH_BLESSED: snprintf(text, sizeof(text), "Search: %d blessed", value); break;
    case W2C_SEARCH_RUIN: snprintf(text, sizeof(text), "Search: %s (%d)", found[ruin < 6 ? ruin : 0], value); break;
    case W2C_SEARCH_TEMPLE: snprintf(text, sizeof(text), "Search: the temple's dialog is not rebuilt yet"); break;
    case W2C_SEARCH_SAGE: snprintf(text, sizeof(text), "Search: the sage's dialog is not rebuilt yet"); break;
    default: snprintf(text, sizeof(text), "Search: nothing here"); break;
    }
    return done(s, text);
}

static int end_turn(W2cGameScreen *s)
{
    W2cTurn *t = &g->turn;
    if (!w2c_orderEndTurn(t))
        return done(s, "End Turn refused");
    char text[96];
    W2cOrdersState state = w2c_humanOrdersState(t);
    snprintf(text, sizeof(text), "End Turn: turn %d, side %d %s", w2c_gameTurn(t), g->rules.current_side,
             state == W2C_ORDERS_BATTLE ? "stopped: a computer battle awaits its result" : "to play");
    return done(s, text);
}

int w2c_gameOrderKey(W2cGameScreen *s, int k)
{
    /* 1c8c:0197's table at 1c8c:01eb: the keypad digits 1..9 ('5' centres). */
    static const int8_t pad[9] = {5, 4, 3, 6, -1, 2, 7, 0, 1};
    W2cTurn *t = &g->turn;
    const W2cSelectedArmy *a = g->selection.leader;
    if (w2c_humanOrdersState(t) != W2C_ORDERS_OPEN)
        return 0;
    switch (k) {
    case 8: return w2c_gameOrderButton(s, 0xbb);
    case 9: return w2c_gameOrderButton(s, 0xba);
    case ' ': return w2c_gameOrderButton(s, 0xf0);
    case HOME_KEY: return w2c_gameOrderButton(s, 0xb1);
    case DEL_KEY: return w2c_gameOrderButton(s, 0xb2);
    case END_KEY: return w2c_gameOrderButton(s, 0xad);
    case W2_KEY_UP: return w2c_gameOrderButton(s, 0x140);
    case W2_KEY_RIGHT: return w2c_gameOrderButton(s, 0x142);
    case W2_KEY_DOWN: return w2c_gameOrderButton(s, 0x144);
    case W2_KEY_LEFT: return w2c_gameOrderButton(s, 0x146);
    case 'm': w2c_orderMoveAll(t); return done(s, "Move All");                    /* 1c8c:04c4 */
    case 'f':                                                                     /* 7563:09f7 */
        if (t->selected_hero)
            w2c_orderHero(t, (int)(t->selected_hero - g->armies), W2C_HERO_PLANT, 0);
        return done(s, "Plant Flag");
    case 'z': return search(s);
    case END_TURN_KEY: return end_turn(s);                                        /* 8065:2074 */
    default: break;
    }
    if (k < '1' || k > '9')
        return 0;
    if (k == '5') {                                                               /* 8611:0565 */
        if (a)
            centre(a->position);
        return done(s, "Centre on army");
    }
    w2c_orderStep(t, pad[k - '1']);                                               /* 1c8c:041f */
    return done(s, "Step");
}

int w2c_gameMapClick(W2cGameScreen *s, int x, int y)
{
    static const char *const mode[] = {"nothing", "", "Sail", "City (its dialog is not rebuilt yet)",
                                       "Drag (not rebuilt yet)", "Select", "Move",
                                       "Site (its dialog is not rebuilt yet)", "Attack",
                                       "Advisor (not rebuilt yet)", "Attack", "Route"};
    if (x >= TACTICAL_X && x < TACTICAL_X + VIEW * TILE && y >= TACTICAL_Y && y < TACTICAL_Y + VIEW * TILE) {
        W2cPoint tile;
        tile.x = (int16_t)(g->selection.viewport.x + (x - TACTICAL_X) / TILE);
        tile.y = (int16_t)(g->selection.viewport.y + (y - TACTICAL_Y) / TILE);
        if (w2c_humanOrdersState(&g->turn) != W2C_ORDERS_OPEN)
            return 1;
        char text[80];
        snprintf(text, sizeof(text), "Click %d,%d: %s", tile.x, tile.y, mode[w2c_orderMapClick(&g->turn, tile)]);
        return done(s, text);
    }
    if (x >= W2C_STRATEGIC_X && x < W2C_STRATEGIC_X + W2C_STRATEGIC_W && y >= W2C_STRATEGIC_Y &&
        y < W2C_STRATEGIC_Y + W2C_STRATEGIC_H) {                                  /* 8961:0227 */
        g->new_world.viewport.x = (int16_t)((x - W2C_STRATEGIC_X) / 2);
        g->new_world.viewport.y = (int16_t)((y - W2C_STRATEGIC_Y) / 2);
        return done(s, "Strategic map");
    }
    return 0;
}

void w2c_gameSideReport(int side)
{
    int cities = 0, armies = 0;
    for (int i = 0; i < g->rules.city_count; ++i)
        cities += g->cities[i].owner == side;
    for (int i = 0; i < g->world.army_count; ++i)
        armies += g->armies[i].owner == side && g->armies[i].position.x >= 0;
    printf("side turn: round %d, side %d %-20.20s %s, gold %d, cities %d, armies %d\n", w2c_gameTurn(&g->turn),
           side, (const char *)g->scenario + side * 0x14, g->turn.levels[side] ? "computer" : "human",
           g->turn.gold[side], cities, armies);
    fflush(stdout);
}
