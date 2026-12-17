#include "dlane22_f.h"

/* The main map screen's cursor, pre/post, key and menu-command handlers (Deluxe 2.2.4, segment 91a2). modes is
   ds:0x1e47: +0 a square is being picked, +1 an army is being dragged, +2 a shift-move, +5 the screen was left. */

enum { MODE_PICK = 0, MODE_DRAG = 1, MODE_SHIFT = 2, MODE_LEFT = 5, SHIFT_KEYS = 8 };
enum { SQUARE = 0x28, MAP_X = 0x10, MAP_Y = 0x1e, MAP_SQUARES = 9 };
enum { OVERVIEW_LEFT = 0x190, OVERVIEW_RIGHT = 0x270, OVERVIEW_BOTTOM = 0x156 };
enum { CURSOR_POINTER = 1, CURSOR_PICK = 5, CURSOR_DRAG = 7, CURSOR_SHIFT = 0xc };
enum { PALETTE_HANDLE = 0, PALETTE_FADING = 3 };
enum { CITY_X = 0x17d, CITY_Y = 0x17f };

static void forget_cache(int16_t *cache)
{
    cache[0] = -1;
    cache[1] = -1;
}

static int16_t pick_cursor(int16_t x, int16_t y, const uint8_t *modes, const uint8_t *keyboard,
    const uint8_t *game)
{
    if (modes[MODE_PICK])
        return CURSOR_PICK;
    if (modes[MODE_DRAG])
        return keyboard[0] & SHIFT_KEYS ? CURSOR_SHIFT : CURSOR_DRAG;
    if (modes[MODE_SHIFT])
        return CURSOR_SHIFT;
    const int16_t column = x < MAP_X ? -1 : (int16_t)((x - MAP_X) / SQUARE);
    const int16_t row = y < MAP_Y ? -1 : (int16_t)((y - MAP_Y) / SQUARE);
    if (column >= 0 && column < MAP_SQUARES && row >= 0 && row < MAP_SQUARES)
        return W2D_CALL(w2d_l22_f_pointerShape)((int16_t)(column + l22f_rd16(game, L22F_VIEW_X)),
            (int16_t)(row + l22f_rd16(game, L22F_VIEW_Y)), 1);
    if (x >= OVERVIEW_LEFT && x < OVERVIEW_RIGHT && y >= MAP_Y && y < OVERVIEW_BOTTOM)
        return W2D_CALL(w2d_l22_f_pointerShape)((int16_t)(x - OVERVIEW_LEFT), (int16_t)(y - MAP_Y), 0);
    return CURSOR_POINTER;
}

/* 2.2.4 91a2:0c46: the main screen's cursor: none while the palette fades (ds:0x00a9), the mode's cursor, the map
   square's or overview point's pointer shape, else the pointer. */
void w2d_mainCursor(int16_t x, int16_t y, const uint8_t *ui, const uint8_t *modes, const uint8_t *keyboard,
    const uint8_t *game)
{
    if (ui[0])
        return;
    W2D_CALL(w2d_l22_f_setCursor)(pick_cursor(x, y, modes, keyboard, game));
}

/* 2.2.4 91a2:0d4c: the main screen's pre/post phases (16-entry jump table at 91a2:0de7): 1 the palette, 2 the
   map palette and colour cycles (fading over), 4 stops the cycles and fades out, 16 back on top: redraws unless a
   network game (ds:0x7840) is busy (ds:0x1268) or the screen was left, sets the menu and clears the modes. */
void w2d_mainPrePost(int16_t phase, uint8_t *palette, uint8_t *modes, const uint8_t *network,
    const uint8_t *busy)
{
    switch (phase) {
    case 1:
        W2D_CALL(w2d_l22_f_setPal)(2);
        break;
    case 2:
        W2D_CALL(w2d_l22_f_loadPalette)(1, l22f_rd16(palette, PALETTE_HANDLE), L22F_DATA(0x8d9e));
        W2D_CALL(w2d_l22_f_startCycles)();
        palette[PALETTE_FADING] = 0;
        break;
    case 4:
        W2D_CALL(w2d_l22_f_stopCycles)();
        W2D_CALL(w2d_l22_f_fadePalette)(2);
        break;
    case 16:
        if (*network && !*busy && !modes[MODE_LEFT]) {
            W2D_CALL(w2d_l22_f_redrawMain)(1, 1, 0);
            W2D_CALL(w2d_l22_f_notifyView)();
            W2D_CALL(w2d_l22_f_refresh)();
        }
        W2D_CALL(w2d_l22_f_updateMenu)();
        modes[MODE_LEFT] = 0;
        modes[MODE_PICK] = 0;
        modes[MODE_DRAG] = 0;
        modes[MODE_SHIFT] = 0;
        break;
    default:
        break;
    }
}

static void move_to_order(const uint8_t *selected, const uint8_t *armies)
{
    const uint8_t *army = l22f_army(selected, armies);
    W2D_CALL(w2d_l22_f_moveTo)(army ? l22f_rd16(army, L22F_ORDER_X) : 0, army ? l22f_rd16(army, L22F_ORDER_Y) : 0);
}

/* The arrow keys scroll the map (bb3d:0a2c with a compass point); 0 when the key is not an arrow. */
static int scroll_key(uint8_t key)
{
    switch (key) {
    case 0xc8: W2D_CALL(w2d_l22_f_scroll)(0); return 1;
    case 0xcb: W2D_CALL(w2d_l22_f_scroll)(6); return 1;
    case 0xcd: W2D_CALL(w2d_l22_f_scroll)(2); return 1;
    case 0xd0: W2D_CALL(w2d_l22_f_scroll)(4); return 1;
    default: return 0;
    }
}

/* 2.2.4 91a2:1359: a key on the main screen (the low byte counts); always answers 1. While a square is picked
   nothing happens; outside the local turn (ds:0x783d) only the arrows and the capture key work; in it the keypad
   digits move, and backspace, tab, enter, space, home, end, delete and the capture key give their commands. */
uint8_t w2d_mainKey(int16_t key, const uint8_t *modes, const uint8_t *local, const uint8_t *selected,
    const uint8_t *armies)
{
    const uint8_t code = (uint8_t)key;
    if (modes[MODE_PICK])
        return 1;
    if (!*local) {
        if (!scroll_key(code) && code == 0xf1)
            W2D_CALL(w2d_l22_f_capture)();
        return 1;
    }
    if (code >= '1' && code <= '9') {
        W2D_CALL(w2d_l22_f_keypadMove)(code);
        return 1;
    }
    if (scroll_key(code))
        return 1;
    switch (code) {
    case 0x08: W2D_CALL(w2d_l22_f_clearOrder)(); break;
    case 0x09: W2D_CALL(w2d_l22_f_nextArmy)(); break;
    case 0x0d: W2D_CALL(w2d_l22_f_moveArmy)(); break;
    case 0x20: W2D_CALL(w2d_l22_f_panelCycle)(); break;
    case 0xc7: W2D_CALL(w2d_l22_f_centreArmy)(); break;
    case 0xcf: move_to_order(selected, armies); break;
    case 0xd3: W2D_CALL(w2d_l22_f_deselect)(); break;
    case 0xf1: W2D_CALL(w2d_l22_f_capture)(); break;
    default: break;
    }
    return 1;
}

static void open_city(int16_t page, const uint8_t *game)
{
    W2D_CALL(w2d_l22_f_cityDialog)(page, l22f_rd16(game, CITY_X), l22f_rd16(game, CITY_Y));
}

/* Commands 1-18 of the main menu. */
static void file_command(int16_t command, const uint8_t *game, int16_t *cache, const uint8_t *network)
{
    switch (command) {
    case 1: W2D_CALL(w2d_l22_f_versionInfo)(); break;
    case 2: W2D_CALL(w2d_l22_f_sceninf)(); break;
    case 3: W2D_CALL(w2d_l22_f_command3)(); break;
    case 4: W2D_CALL(w2d_l22_f_command4)(1); break;
    case 5: W2D_CALL(w2d_l22_f_command5)(); break;
    case 6: W2D_CALL(w2d_l22_f_command6)(0); break;
    case 7:
        if (!l22f_level(game))
            W2D_CALL(w2d_l22_f_command7)();
        break;
    case 8:
        forget_cache(cache);
        if (*network)
            W2D_CALL(w2d_l22_f_gameHeader)();
        else
            W2D_CALL(w2d_l22_f_command8)(0);
        break;
    case 9:
        forget_cache(cache);
        W2D_CALL(w2d_l22_f_command9)();
        break;
    case 10:
        if (!l22f_level(game)) {
            forget_cache(cache);
            W2D_CALL(w2d_l22_f_command10)(0);
        }
        break;
    case 11:
        forget_cache(cache);
        W2D_CALL(w2d_l22_f_command10)(1);
        break;
    case 12:
        if (!l22f_level(game))
            W2D_CALL(w2d_l22_f_command12)();
        break;
    case 13: W2D_CALL(w2d_l22_f_previewMove)(); break;
    case 14: W2D_CALL(w2d_l22_f_ftorder)(); break;
    case 15: W2D_CALL(w2d_l22_f_moveAll)(); break;
    case 16: W2D_CALL(w2d_l22_f_disband)(); break;
    case 17: W2D_CALL(w2d_l22_f_command17)(); break;
    case 18:
        forget_cache(cache);
        W2D_CALL(w2d_l22_f_command18)();
        break;
    default: break;
    }
}

/* Commands 19-44 of the main menu. */
static void report_command(int16_t command, const uint8_t *game, int16_t *cache, uint8_t *local,
    const uint8_t *network)
{
    static const int16_t city_page[5] = { 1, 0, 2, 3, 4 };
    static const int16_t report_page[4] = { 0, 1, 2, 3 };
    if (command >= 19 && command <= 23) {
        W2D_CALL(w2d_l22_f_command19)((int16_t)(command - 19));
        return;
    }
    if (command >= 31 && command <= 35) {
        open_city(city_page[command - 31], game);
        return;
    }
    if (command >= 37 && command <= 40) {
        W2D_CALL(w2d_l22_f_report)(report_page[command - 37]);
        return;
    }
    switch (command) {
    case 24: W2D_CALL(w2d_l22_f_dipReport)(); break;
    case 25: W2D_CALL(w2d_l22_f_command25)(); break;
    case 26: W2D_CALL(w2d_l22_f_heroDialog)(); break;
    case 27: W2D_CALL(w2d_l22_f_herolst)(); break;
    case 28: W2D_CALL(w2d_l22_f_command28)(); break;
    case 29: W2D_CALL(w2d_l22_f_armyTypes)(); break;
    case 30: W2D_CALL(w2d_l22_f_items)(); break;
    case 36: W2D_CALL(w2d_l22_f_command36)(); break;
    case 41: W2D_CALL(w2d_l22_f_command41)(); break;
    case 42:
        *local = 0;
        forget_cache(cache);
        W2D_CALL(w2d_l22_f_notifyView)();
        if (*network)
            W2D_CALL(w2d_l22_f_gameHeader)();
        W2D_CALL(w2d_l22_f_turnStart)();
        break;
    case 43: W2D_CALL(w2d_l22_f_frpt)(); break;
    case 44: W2D_CALL(w2d_l22_f_rptevt)(); break;
    default: break;
    }
}

/* 2.2.4 91a2:1089: a main-menu command (44-entry jump table at 91a2:1301); every command but 13 first ends the
   route preview. Always answers 0. */
int16_t w2d_mainMenuCommand(int16_t command, const uint8_t *game, int16_t *cache, uint8_t *local,
    const uint8_t *network)
{
    if (command != 13)
        W2D_CALL(w2d_l22_f_previewEnd)();
    if (command >= 1 && command <= 18)
        file_command(command, game, cache, network);
    else
        report_command(command, game, cache, local, network);
    return 0;
}
