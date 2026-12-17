#include "dlane23_a.h"

/* The main screen's menu bar and its user-defined buttons (Deluxe 2.2.4, segment 91a2). Menus 1-8 and the menu
   items are enabled (1) or greyed (0) through 2309:02ae and 2309:02f0; the user-defined buttons 21-24 follow the
   menu items they are bound to (91a2:1e8c). cache (ds:0x8c2f/0x8c31) holds the side and group count the items
   were last set for, shown (ds:0x8bd2/0x8bd4) whether an army was selected and whether the viewer had a hero. */

enum { UP = 0, GREY = 2, USER_BUTTON = 0x15, USER_BUTTONS = 4, MENUS = 8 };
enum { LOCAL_VIEWER = 0, LOCAL_TURN = 2, LOCAL_COMPUTER = 3, LOCAL_NETWORK = 5 };
enum { CACHE_SIDE = 0, CACHE_COUNT = 1, SHOWN_ARMY = 0, SHOWN_HERO = 1 };
enum { ARMY_SIZE = 22, ARMY_X = 0, ARMY_Y = 2, ARMY_TYPE = 4, ARMY_OWNER = 5, HERO_TYPE = 0x1c };
enum { MAP_ROW = 0xe0, SQUARE_FLAGS = 1, SQUARE_BLOCKED = 0x40 };
enum { DIPLOMACY = 0x11c, QUESTS = 0x11e, PLAY_BY_MAIL = 0x15b, ARMY_COUNT = 0x181, TERRAIN_KIND = 0x710 };
enum { CITY_COUNT = 0x80f, CITIES = 0x811, CITY_SIZE = 0x1f, CITY_X = 0, CITY_Y = 2, CITY_PORT = 0x18 };
enum { KIND_PLAIN = 9, KIND_CITY = 0xb, COMPUTER = 1, NO_SAVES = 0x2ee1 };

/* 2.2.4 91a2:1e8c: sets each user-defined button bound to the menu item (ds:0x9c00) up when the item is enabled
   (low byte), else grey. */
void w2d_setUserButtonsForItem(int16_t item, int16_t enabled, const int16_t *user)
{
    for (int16_t i = 0; i < USER_BUTTONS; ++i) {
        if (user[i] == item)
            W2D_CALL(w2d_l23_a_setButton)((int16_t)(i + USER_BUTTON), (uint8_t)enabled ? UP : GREY);
    }
}

/* 2.2.4 91a2:1ec6: marks the four user-defined buttons and refreshes. */
void w2d_markUserButtons(void)
{
    for (int16_t i = 0; i < USER_BUTTONS; ++i)
        W2D_CALL(w2d_l23_a_markButton)((int16_t)(i + USER_BUTTON));
    W2D_CALL(w2d_l23_a_refresh)();
}

static void set_menus(int16_t enabled)
{
    for (int16_t menu = 1; menu <= MENUS; ++menu)
        W2D_CALL(w2d_l23_a_setMenu)(menu, enabled);
}

static void item(int16_t id, int16_t enabled)
{
    W2D_CALL(w2d_l23_a_setMenuItem)(id, enabled);
}

static void user(int16_t id, int16_t enabled)
{
    W2D_CALL(w2d_l23_a_menuItem)(id, enabled);
}

/* Whether the viewing side has a hero among the armies, searched from the last army down. */
static int16_t viewer_has_hero(int16_t viewer, const uint8_t *armies, const uint8_t *game)
{
    for (int16_t i = l23a_rd16(game, ARMY_COUNT); i-- != 0;) {
        const uint8_t *army = armies + ARMY_SIZE * i;
        if (army[ARMY_TYPE] == HERO_TYPE && (int8_t)army[ARMY_OWNER] == viewer)
            return 1;
    }
    return 0;
}

/* The city standing on the square, if any: its record, else NULL. */
static const uint8_t *city_at(const uint8_t *game, int16_t x, int16_t y)
{
    for (int16_t i = 0; i < l23a_rd16(game, CITY_COUNT); ++i) {
        const uint8_t *city = game + CITIES + CITY_SIZE * i;
        if (l23a_rd16(city, CITY_X) == x && l23a_rd16(city, CITY_Y) == y)
            return city;
    }
    return 0;
}

/* The items that change only with the side to move or the group count. */
static void side_items(const uint8_t *local, const uint8_t *game, const int16_t *gold, const uint8_t *flags,
    const int16_t *reports)
{
    const uint8_t network = local[LOCAL_NETWORK];
    const int16_t side = l23a_rd16(game, L23A_SIDE);
    int16_t open = 1;
    set_menus(1);
    item(2, 1);
    item(6, network && !l23a_level(game));
    item(5, 1);
    item(8, !network && !l23a_rd16(game, NO_SAVES));
    item(9, !network && !l23a_rd16(game, NO_SAVES));
    if (network && (W2D_CALL(w2d_l23_a_commNumber)() >= 1 || l23a_level(game) == COMPUTER))
        open = 0;
    item(7, open);
    item(0xa, W2D_CALL(w2d_l23_a_saveCount)(0) > 0 ? open : 0);
    item(0xb, !network && W2D_CALL(w2d_l23_a_saveCount)(1) > 0);
    item(0xc, l23a_level(game) != COMPUTER);
    item(0xf, local[LOCAL_TURN]);
    user(0, local[LOCAL_TURN]);
    item(0x12, !network && gold[side] != 0);
    for (int16_t id = 2; id <= 6; ++id)
        user(id, 1);
    item(0x18, l23a_rd16(game, DIPLOMACY) != 0);
    item(0x19, l23a_rd16(game, QUESTS) != 0);
    item(0x2b, 1);
    user(7, game[QUESTS]);
    const int16_t rich = flags[0] && gold[l23a_rd16(local, LOCAL_VIEWER)] > 0;
    item(0x1f, rich);
    user(0xb, rich);
    item(0x20, 1);
    user(0xc, 1);
    item(0x21, rich);
    user(0xd, rich);
    item(0x22, rich);
    user(0xe, rich);
    user(0xf, 1);
    const int16_t groups = W2D_CALL(w2d_l23_a_groupCount)() > 1;
    item(0x25, groups);
    user(0x11, groups);
    item(0x26, groups);
    user(0x12, groups);
    item(0x27, groups);
    item(0x28, groups);
    user(0x13, 1);
    item(0x2c, *reports >= 1 && groups);
    const int16_t end_turn = local[LOCAL_TURN] && !l23a_rd16(game, PLAY_BY_MAIL);
    item(0x2a, end_turn);
    user(0x14, end_turn);
}

/* 2.2.4 91a2:1764: sets the main menu bar for the side to move. A computer side (level 1) with ds:0x783e set greys
   menus 1-8. Otherwise the side items are set again when the side or the group count changed, then the items for
   the selected army (on a local turn): its terrain kind (9 plain, 0xb a city), the viewer's hero, and whether it
   stands in a city it may enter (a hero, or a port city, on an unblocked square). */
void w2d_updateMainMenuBar(const uint8_t *local, const uint8_t *selected, const uint8_t *armies,
    const uint8_t *map, const uint8_t *game, const int16_t *gold, const uint8_t *flags, const int16_t *cache,
    int16_t *shown, const uint8_t *saves, const int16_t *reports)
{
    const uint8_t *army = local[LOCAL_TURN] ? l23a_army(selected, armies) : 0;
    const int16_t chosen = army != 0;
    const int16_t x = army ? l23a_rd16(army, ARMY_X) : 0;
    const int16_t y = army ? l23a_rd16(army, ARMY_Y) : 0;
    const uint8_t *square = map + (uint16_t)(y * MAP_ROW + x * 2);
    const int16_t kind = (int8_t)game[TERRAIN_KIND + square[0]];
    const int16_t type = army ? (int8_t)army[ARMY_TYPE] : -1;
    const int16_t hero = viewer_has_hero(l23a_rd16(local, LOCAL_VIEWER), armies, game);
    const uint8_t *city = kind == KIND_CITY ? city_at(game, x, y) : 0;
    const int16_t port = city && city[CITY_PORT] == 1;
    if (l23a_level(game) == COMPUTER && local[LOCAL_COMPUTER]) {
        set_menus(0);
        return;
    }
    if (W2D_CALL(w2d_l23_a_groupCount)() != cache[CACHE_COUNT] || l23a_rd16(game, L23A_SIDE) != cache[CACHE_SIDE]) {
        shown[SHOWN_ARMY] = -1;
        shown[SHOWN_HERO] = -1;
        side_items(local, game, gold, flags, reports);
    }
    item(0xd, saves[0]);
    if (shown[SHOWN_ARMY] != chosen)
        item(0x10, chosen);
    user(1, chosen);
    item(0x11, chosen && kind == KIND_PLAIN);
    if (shown[SHOWN_HERO] != hero) {
        item(0x1a, hero);
        user(8, hero);
        item(0x1b, hero);
        user(9, hero);
    }
    const int16_t enter = city && chosen && (type == HERO_TYPE || port) && kind == KIND_CITY &&
        !(square[SQUARE_FLAGS] & SQUARE_BLOCKED);
    item(0x1c, enter);
    user(0xa, enter);
    if (shown[SHOWN_ARMY] != chosen) {
        item(0x24, chosen);
        user(0x10, chosen);
    }
    shown[SHOWN_ARMY] = chosen;
    shown[SHOWN_HERO] = hero;
}
