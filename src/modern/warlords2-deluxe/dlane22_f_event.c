#include "dlane22_f.h"

/* The main map screen's event handler (Deluxe 2.2.4, 91a2:06f4). ui is ds:0x00a9: +0 the palette is fading, +3
   the route display toggle, +4 a network side may act; modes ds:0x1e47: +0 a square is being picked, +1 an army
   is being dragged, +2 a shift-move, +3 the drag moved; area the last area ds:0x8bd0. */

enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_CLICKS = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { UI_FADING = 0, UI_ROUTES = 3, UI_NETWORK_ACT = 4 };
enum { MODE_PICK = 0, MODE_DRAG = 1, MODE_SHIFT = 2, MODE_MOVED = 3, SHIFT_KEYS = 8 };
enum { SQUARE = 0x28, MAP_X = 0x10, MAP_Y = 0x1e, SLOT_WIDTH = 0x5a, NETWORK_GAME = 0x124 };
enum { AREA_MAP = 1, AREA_OVERVIEW = 2, AREA_SLOTS = 3, AREA_LAST_SLOT = 0xa, AREA_LIST = 0xb, AREA_PANEL = 0xc };
enum { AREA_GROUP = 0xd, KEY_ROUTES = 0xbd, USER_FIRST = 0x15, USER_LAST = 0x18 };

static int16_t square_of(int16_t pixel, int16_t origin)
{
    return (int16_t)((int16_t)(pixel - origin) / SQUARE);
}

static const uint8_t *event_bytes(const int16_t *event)
{
    return (const uint8_t *)event;
}

static void move_to_order(const uint8_t *selected, const uint8_t *armies)
{
    const uint8_t *army = l22f_army(selected, armies);
    W2D_CALL(w2d_l22_f_moveTo)(army ? l22f_rd16(army, L22F_ORDER_X) : 0, army ? l22f_rd16(army, L22F_ORDER_Y) : 0);
}

static void key_event(int16_t message, uint8_t *ui, const uint8_t *network)
{
    W2D_CALL(w2d_l22_f_previewEnd)();
    if (message != KEY_ROUTES) {
        W2D_CALL(w2d_l22_f_key)(message);
        return;
    }
    if (*network)
        ui[UI_ROUTES] = ui[UI_ROUTES] ? 0 : 1;
}

/* A main-screen button (24-entry jump table at 91a2:0bda). */
static void button_event(int16_t button, const uint8_t *selected, const uint8_t *armies)
{
    W2D_CALL(w2d_l22_f_previewEnd)();
    if (button >= 12 && button <= 19) {
        W2D_CALL(w2d_l22_f_scroll)((int16_t)(button - 12));
        return;
    }
    if (button >= 21 && button <= 24) {
        W2D_CALL(w2d_l22_f_userButton)((int16_t)(button - 21));
        return;
    }
    switch (button) {
    case 1: move_to_order(selected, armies); break;
    case 2: W2D_CALL(w2d_l22_f_moveArmy)(); break;
    case 3: W2D_CALL(w2d_l22_f_button3)(); break;
    case 4: W2D_CALL(w2d_l22_f_button4)(); break;
    case 5: W2D_CALL(w2d_l22_f_button5)(); break;
    case 6: W2D_CALL(w2d_l22_f_nextArmy)(); break;
    case 7: W2D_CALL(w2d_l22_f_clearOrder)(); break;
    case 8: W2D_CALL(w2d_l22_f_button8)(); break;
    case 9: case 10: case 11: W2D_CALL(w2d_l22_f_diplomacy)(); break;
    case 20: W2D_CALL(w2d_l22_f_centreArmy)(); break;
    default: break;
    }
}

/* A press (or a held button's repeat) away from a mode: the area under the point (type 0xd keeps the last). */
static void area_press(int16_t *event, int16_t *area)
{
    W2D_CALL(w2d_l22_f_previewEnd)();
    if (event[EVENT_TYPE] != 0xd)
        *area = W2D_CALL(w2d_l22_f_areaAt)(event[EVENT_X], event[EVENT_Y]);
    const int16_t at = *area;
    if (at == AREA_MAP) {
        if (W2D_CALL(w2d_l22_f_areaAt)(event[EVENT_X], event[EVENT_Y]) == at)
            W2D_CALL(w2d_l22_f_tacticalClick)(event_bytes(event));
    } else if (at == AREA_OVERVIEW) {
        W2D_CALL(w2d_l22_f_overviewClick)(event_bytes(event));
    } else if (at == AREA_LIST) {
        W2D_CALL(w2d_l22_f_listClick)(event[EVENT_X], event[EVENT_Y], 1);
    } else if (at == AREA_PANEL) {
        W2D_CALL(w2d_l22_f_panelClick)();
    } else if (event[EVENT_TYPE] == 0xb) {
        W2D_CALL(w2d_l22_f_slotPress)((int16_t)(at - 3));
    }
}

static void press_event(int16_t *event, uint8_t *ui, const uint8_t *modes, const uint8_t *game,
    const uint8_t *network, int16_t *area)
{
    if (*network && l22f_rd16(game, NETWORK_GAME) && !ui[UI_NETWORK_ACT])
        return;
    if (modes[MODE_PICK]) {
        const int16_t x = square_of(event[EVENT_X], MAP_X), y = square_of(event[EVENT_Y], MAP_Y);
        W2D_CALL(w2d_l22_f_previewEnd)();
        W2D_CALL(w2d_l22_f_pickSquare)(x, y);
    } else if (modes[MODE_DRAG]) {
        W2D_CALL(w2d_l22_f_dragSquare)(square_of(event[EVENT_X], MAP_X), square_of(event[EVENT_Y], MAP_Y));
    } else if (modes[MODE_SHIFT]) {
        W2D_CALL(w2d_l22_f_previewEnd)();
        W2D_CALL(w2d_l22_f_overviewClick)(event_bytes(event));
    } else {
        area_press(event, area);
    }
}

static void release_event(uint8_t *modes, const uint8_t *keyboard, const uint8_t *selected, const uint8_t *armies)
{
    modes[MODE_PICK] = 0;
    if (modes[MODE_DRAG]) {
        modes[MODE_DRAG] = 0;
        if (modes[MODE_MOVED] && !(keyboard[0] & SHIFT_KEYS))
            move_to_order(selected, armies);
        W2D_CALL(w2d_l22_f_notifyView)();
    } else if (modes[MODE_SHIFT]) {
        modes[MODE_SHIFT] = 0;
        W2D_CALL(w2d_l22_f_notifyView)();
    }
}

static void help_event(int16_t *event)
{
    const int16_t x = event[EVENT_X], y = event[EVENT_Y];
    const int16_t button = W2D_CALL(w2d_l22_f_buttonAt)(x, y);
    const int16_t at = W2D_CALL(w2d_l22_f_areaAt)(x, y);
    if (at == AREA_MAP) {
        W2D_CALL(w2d_l22_f_tacticalClick)(event_bytes(event));
    } else if (at == AREA_OVERVIEW) {
        W2D_CALL(w2d_l22_f_overviewClick)(event_bytes(event));
    } else if (at >= AREA_SLOTS && at <= AREA_LAST_SLOT) {
        W2D_CALL(w2d_l22_f_slotHelp)(x, y, (int16_t)(at - 3));
    } else if (at == AREA_LIST) {
        W2D_CALL(w2d_l22_f_listClick)(x, y, 0);
    } else if (at == AREA_GROUP) {
        W2D_CALL(w2d_l22_f_slotHelp)(x, y, (int16_t)((int16_t)(x - MAP_X) / SLOT_WIDTH));
    } else if (button >= USER_FIRST && button <= USER_LAST) {
        W2D_CALL(w2d_l22_f_userText)((int16_t)(button - USER_FIRST));
        W2D_CALL(w2d_l22_f_floatingPopup)(x, y, 0);
        W2D_CALL(w2d_l22_f_twoLinePopup)(L22F_DATA(0x1e59), L22F_DATA(0x999e));
    } else {
        W2D_CALL(w2d_l22_f_viewHelp)(-1, event_bytes(event));
    }
}

/* 2.2.4 91a2:06f4: the main screen's event handler (18-entry jump table at 91a2:0c22 over types 4-21); nothing
   while the palette fades. A double press becomes a help event. Answers 0, or the menu command's answer. */
int16_t w2d_mainEvent(int16_t *event, uint8_t *ui, uint8_t *modes, const uint8_t *keyboard,
    const uint8_t *selected, const uint8_t *armies, const uint8_t *game, const uint8_t *network,
    int16_t *area)
{
    const int16_t message = event[EVENT_MESSAGE];
    if (ui[UI_FADING])
        return 0;
    switch (event[EVENT_TYPE]) {
    case 4: case 0x13:
        W2D_CALL(w2d_l22_f_closeDialog)();
        break;
    case 5:
        key_event(message, ui, network);
        break;
    case 9:
        button_event(message, selected, armies);
        break;
    case 10:
        return W2D_CALL(w2d_l22_f_command)(message);
    case 0xb:
        if (((uint32_t)(uint16_t)event[EVENT_CLICKS] | (uint32_t)(uint16_t)event[EVENT_CLICKS + 1] << 16) == 2) {
            event[EVENT_TYPE] = 0x12;
            return w2d_mainEvent(event, ui, modes, keyboard, selected, armies, game, network, area);
        }
        press_event(event, ui, modes, game, network, area);
        break;
    case 0xc:
        release_event(modes, keyboard, selected, armies);
        break;
    case 0xd:
        press_event(event, ui, modes, game, network, area);
        break;
    case 0x12:
        help_event(event);
        break;
    case 0x15:
        if (modes[MODE_DRAG])
            W2D_CALL(w2d_l22_f_dragSquare)(square_of(event[EVENT_X], MAP_X), square_of(event[EVENT_Y], MAP_Y));
        break;
    default:
        break;
    }
    return 0;
}
