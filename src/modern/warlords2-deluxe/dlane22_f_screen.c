#include "dlane22_f.h"

/* The main map screen's buttons, menu items and screen picture (Deluxe 2.2.4, segment 91a2). Buttons are set up
   (0), grey (2); the cache ds:0x8c2f/0x8c31 holds the side and the group count the diplomacy buttons were last set
   for, ds:0x8bce which of them is held down (0 none, 1 war, 2 the middle standing, 3 peace). */

enum { UP = 0, GREY = 2, CACHE_SIDE = 0, CACHE_COUNT = 1 };
enum { BUTTON_PEACE = 9, BUTTON_MIDDLE = 10, BUTTON_WAR = 11, BUTTON_SIDES = 12, SIDES = 8 };
enum { AREA_MAP = 1, AREA_OVERVIEW = 2, AREA_SLOTS = 3, AREA_LIST = 0xb, AREA_PANEL = 0xc, AREA_EMPTY = 0xd };
enum { DIPLOMACY = 0x11c, RELATIONS = 0x153b, NOTICE_CHANGE = 0x10, NOTICE_RAISE = 0x20 };
enum { LOCAL_TURN = 0, LOCAL_SEE = 1, LOCAL_ACTIVE = 2 };
enum { HERO_TYPE = 0x1c, ARMY_SIZE = 22, ARMY_TYPE = 4, ARMY_OWNER = 5, ARMY_COUNT = 0x181 };
enum { QUESTS = 0x11e, PLAY_BY_MAIL = 0x15b, CAPTURES = 100 };

static const int16_t first_buttons[9] = { 1, 2, 3, 4, 6, 8, 7, 0x14, 5 };
static const int16_t last_buttons[7] = { 9, 10, 11, 0x15, 0x16, 0x17, 0x18 };

static void set_button(int16_t button, int16_t state)
{
    W2D_CALL(w2d_l22_f_setButton)(button, state);
}

static void side_buttons_up(void)
{
    for (int16_t i = 0; i < SIDES; ++i)
        set_button((int16_t)(BUTTON_SIDES + i), UP);
}

/* 2.2.4 91a2:0126: after a dialog closes, when no dialog is open and the main screen is shown, notifies the view
   and redraws the map, the status bar and the army panel as asked (the low bytes of the three arguments). */
void w2d_refreshMainScreen(int16_t map, int16_t status, int16_t panel, const int16_t *dialogs,
    const uint8_t *shown)
{
    if (*dialogs > 0 || !*shown)
        return;
    W2D_CALL(w2d_l22_f_notifyView)();
    if ((uint8_t)map)
        W2D_CALL(w2d_l22_f_drawMap)();
    if ((uint8_t)status)
        W2D_CALL(w2d_l22_f_drawStatus)(1, 1, 0, 0);
    if ((uint8_t)panel)
        W2D_CALL(w2d_l22_f_drawPanel)();
}

/* 2.2.4 91a2:0605: greys every main-screen button except the side buttons, forgets the diplomacy cache and
   refreshes. */
void w2d_greyMainButtons(int16_t *cache)
{
    for (int i = 0; i < 9; ++i)
        set_button(first_buttons[i], GREY);
    for (int16_t i = 0; i < SIDES; ++i)
        set_button((int16_t)(BUTTON_SIDES + i), GREY);
    for (int i = 0; i < 7; ++i)
        set_button(last_buttons[i], GREY);
    cache[CACHE_SIDE] = -1;
    cache[CACHE_COUNT] = -1;
    W2D_CALL(w2d_l22_f_refresh)();
}

/* The three diplomacy buttons: the side's own standing (relation to itself: bit 4 a change asked, bit 5 a raise)
   held down, the other two grey. */
static void diplomacy_buttons(const uint8_t *game, int16_t side, int16_t *diplomacy)
{
    if (!l22f_rd16(game, DIPLOMACY)) {
        set_button(BUTTON_PEACE, GREY);
        set_button(BUTTON_MIDDLE, GREY);
        set_button(BUTTON_WAR, GREY);
        *diplomacy = 0;
        return;
    }
    const uint8_t own = game[RELATIONS + 9 * side];
    int16_t down = BUTTON_PEACE;
    if (own & NOTICE_CHANGE)
        down = own & NOTICE_RAISE ? BUTTON_WAR : BUTTON_MIDDLE;
    for (int16_t button = BUTTON_PEACE; button <= BUTTON_WAR; ++button) {
        if (button != down)
            set_button(button, GREY);
    }
    set_button(down, UP);
    W2D_CALL(w2d_l22_f_markButton)(down);
    *diplomacy = down == BUTTON_WAR ? 1 : down == BUTTON_MIDDLE ? 2 : 3;
}

static void cached_diplomacy_button(int16_t diplomacy)
{
    switch (diplomacy) {
    case 0: set_button(BUTTON_PEACE, GREY); break;
    case 1: set_button(BUTTON_WAR, UP); break;
    case 2: set_button(BUTTON_MIDDLE, UP); break;
    case 3: set_button(BUTTON_PEACE, UP); break;
    default: break;
    }
}

static void inactive_buttons(const uint8_t *local)
{
    for (int i = 0; i < 9; ++i)
        set_button(first_buttons[i], GREY);
    side_buttons_up();
    for (int i = 0; i < 7; ++i)
        set_button(last_buttons[i], GREY);
    for (int16_t i = 0; i < SIDES; ++i)
        W2D_CALL(w2d_l22_f_disableArea)((int16_t)(AREA_SLOTS + i));
    W2D_CALL(w2d_l22_f_disableArea)(AREA_LIST);
    W2D_CALL(w2d_l22_f_disableArea)(AREA_PANEL);
    if (!local[LOCAL_SEE]) {
        W2D_CALL(w2d_l22_f_enableArea)(AREA_MAP);
        W2D_CALL(w2d_l22_f_enableArea)(AREA_OVERVIEW);
        W2D_CALL(w2d_l22_f_disableArea)(AREA_EMPTY);
    }
    W2D_CALL(w2d_l22_f_lowerPanel)();
}

/* 2.2.4 91a2:016e: sets the main screen's buttons and areas for the side to move. Outside a local turn every
   command is grey; in one, the commands that need a selected army follow it, and the diplomacy buttons are set
   again only when the side or the group count changed. */
void w2d_updateMainButtons(const uint8_t *local, const uint8_t *selected, const uint8_t *armies,
    const int16_t *moves, const uint8_t *game, int16_t *diplomacy, int16_t *cache)
{
    if (!local[LOCAL_TURN] || !local[LOCAL_ACTIVE]) {
        inactive_buttons(local);
        W2D_CALL(w2d_l22_f_refresh)();
        return;
    }
    const uint8_t *army = l22f_army(selected, armies);
    const int16_t needs_army = army ? UP : GREY;
    set_button(1, army && moves[0] > moves[1] ? UP : GREY);
    set_button(2, W2D_CALL(w2d_l22_f_hasNextArmy)() ? UP : GREY);
    set_button(3, needs_army);
    set_button(4, needs_army);
    set_button(6, needs_army);
    set_button(8, UP);
    set_button(7, army && l22f_rd16(army, L22F_ORDER_X) >= 0 && l22f_rd16(army, L22F_ORDER_Y) >= 0 ? UP : GREY);
    set_button(0x14, needs_army);
    set_button(5, needs_army);
    if (!l22f_level(game)) {
        if (army)
            W2D_CALL(w2d_l22_f_enableArea)(AREA_PANEL);
        else
            W2D_CALL(w2d_l22_f_disableArea)(AREA_PANEL);
    }
    side_buttons_up();
    if (!l22f_level(game))
        W2D_CALL(w2d_l22_f_enableArea)(AREA_LIST);
    const int16_t side = l22f_rd16(game, L22F_SIDE);
    if (W2D_CALL(w2d_l22_f_buttonCount)() == cache[CACHE_COUNT] && side == cache[CACHE_SIDE])
        cached_diplomacy_button(*diplomacy);
    else
        diplomacy_buttons(game, side, diplomacy);
    W2D_CALL(w2d_l22_f_lowerPanel)();
    for (int16_t i = 0; i < SIDES; ++i) {
        if (army) {
            W2D_CALL(w2d_l22_f_enableArea)((int16_t)(AREA_SLOTS + i));
            W2D_CALL(w2d_l22_f_disableArea)(AREA_EMPTY);
        } else {
            W2D_CALL(w2d_l22_f_disableArea)((int16_t)(AREA_SLOTS + i));
            W2D_CALL(w2d_l22_f_enableArea)(AREA_EMPTY);
        }
    }
    W2D_CALL(w2d_l22_f_enableArea)(AREA_MAP);
    W2D_CALL(w2d_l22_f_enableArea)(AREA_OVERVIEW);
    cache[CACHE_COUNT] = W2D_CALL(w2d_l22_f_buttonCount)();
    cache[CACHE_SIDE] = l22f_rd16(game, L22F_SIDE);
    W2D_CALL(w2d_l22_f_refresh)();
}

/* Whether the viewing side has a hero among the armies, searched from the last army down. */
static uint8_t viewer_has_hero(int16_t viewer, const uint8_t *armies, const uint8_t *game)
{
    for (int16_t i = l22f_rd16(game, ARMY_COUNT); i-- != 0;) {
        const uint8_t *army = armies + ARMY_SIZE * i;
        if (army[ARMY_TYPE] == HERO_TYPE && (int8_t)army[ARMY_OWNER] == viewer)
            return 1;
    }
    return 0;
}

static void menu_item(int16_t item, uint8_t enabled)
{
    W2D_CALL(w2d_l22_f_menuItem)(item, enabled);
}

/* 2.2.4 91a2:15a1: enables or greys the main menu's items for the viewing side (ds:0x783b): local-turn commands,
   the hero items, the gold items (ds:0x8274 by side, when ds:0x00ad allows them), the group items. */
void w2d_updateMainMenu(const int16_t *viewer, const uint8_t *local, const uint8_t *flags, const int16_t *gold,
    const uint8_t *selected, const uint8_t *armies, const uint8_t *game)
{
    const uint8_t turn = *local;
    const uint8_t army = turn && l22f_army(selected, armies);
    menu_item(0, turn);
    menu_item(1, army);
    for (int16_t item = 2; item <= 6; ++item)
        menu_item(item, 1);
    menu_item(7, game[QUESTS]);
    const uint8_t hero = viewer_has_hero(*viewer, armies, game);
    menu_item(8, hero);
    menu_item(9, hero);
    const uint8_t rich = *flags && gold[*viewer] > 0;
    menu_item(0xb, rich);
    menu_item(0xc, 1);
    menu_item(0xd, rich);
    menu_item(0xe, rich);
    menu_item(0xf, 1);
    menu_item(0x10, army);
    const uint8_t groups = W2D_CALL(w2d_l22_f_buttonCount)() > 1;
    menu_item(0x11, groups);
    menu_item(0x12, groups);
    menu_item(0x13, 1);
    menu_item(0x14, turn && !l22f_rd16(game, PLAY_BY_MAIL));
    W2D_CALL(w2d_l22_f_refresh)();
}

/* 2.2.4 91a2:0e07: the capture key in every dialog: saves the screen as the first free SCREENnn.PCX of 100. */
void w2d_saveScreenPicture(uint8_t *text)
{
    for (int16_t n = 0; n < CAPTURES; ++n) {
        W2D_CALL(w2d_l22_f_format)(text, L22F_DATA(0x1e71), n);
        if (!W2D_CALL(w2d_l22_f_fileExists)(text)) {
            W2D_CALL(w2d_l22_f_savePcx)(text, 0, 0, 0x27f, 0x1df);
            return;
        }
    }
}
