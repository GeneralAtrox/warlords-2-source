#include "dlane23_g.h"

/* The resign dialog of Deluxe 2.2.4 (segment a6d2, dialog 0x17; STRING.TEX group 0xa6 "Resign!"; W3 0.10b
   War3/resign.cpp). Resigning razes every city of the side, deletes its armies (heroes drop their items first),
   may reveal the whole map, clears the selection and redraws the main screen. */

#define HANDLER(offset) L23G_FAR(0x44ad, offset)

enum { DIALOG = 0x17, TEXT_GROUP = 0xa6, TITLE_LINES = 4 };
enum { LINE_BURNED = 4, LINE_COME = 5, LINE_GRACIOUSLY = 6, LINE_NOT_THINK = 9, LINE_BURN_ANYWAY = 10 };
enum { BUTTON_CANCEL = 1, BUTTON_RESIGN = 2, BUTTON_BURN = 3, BUTTON_UP = 0 };
enum { GAME_SIDE = 0x110, GAME_REVEAL = 0x124, GAME_ARMIES = 0x181, GAME_CITIES = 0x157b };
enum { CITY_TABLE = 0x157d, CITY_SIZE = 0x41, CITY_X = 0, CITY_Y = 2, CITY_OWNER = 0x15 };
enum { ARMY_SIZE = 0x16, ARMY_X = 0, ARMY_Y = 2, ARMY_TYPE = 4, ARMY_OWNER = 5, HERO = 0x1c };
enum { MAP_WIDTH = 0x70, MAP_HEIGHT = 0x9c, MAP_SEEN = 0x20 };
/* ds:0x8028: the group's eight far pointers, ds:0x8048 a far pointer and the selected army ds:0x804c. */
enum { SELECTION_BYTES = 0x28 };

static uint32_t resign_text(const int16_t *strings, int16_t line)
{
    return W2D_CALL(w2d_l23_g_stringText)(*strings, TEXT_GROUP, line);
}

/* 2.2.4 a6d2:0000: opens the resign dialog (title and three lines) when the side's word at ds:0x8274 is set. */
void w2d_doResign(const int16_t *side, const int16_t *counts, const int16_t *strings)
{
    if (!counts[*side])
        return;
    W2D_CALL(w2d_l23_g_openDialog)(DIALOG, HANDLER(0x3e), HANDLER(0x43), HANDLER(0x2f), HANDLER(0x34),
        HANDLER(0x39));
    for (int16_t line = 0; line < TITLE_LINES; ++line)
        W2D_CALL(w2d_l23_g_setStrv)((int16_t)(line + 1), resign_text(strings, line));
    W2D_CALL(w2d_l23_g_notifyView)();
}

/* A two-line message; the original fetches the second line first. */
static void two_lines(const int16_t *strings, int16_t first, int16_t second)
{
    const uint32_t lower = resign_text(strings, second);
    W2D_CALL(w2d_l23_g_message)(resign_text(strings, first), lower);
}

static void raze_cities(const uint8_t *game)
{
    for (int16_t city = 0; city < l23g_rd16(game, GAME_CITIES); ++city) {
        const uint8_t *record = game + CITY_TABLE + CITY_SIZE * city;
        if ((int8_t)record[CITY_OWNER] == l23g_rd16(game, GAME_SIDE))
            W2D_CALL(w2d_l23_g_razeMap)(l23g_rd16(record, CITY_X), l23g_rd16(record, CITY_Y));
    }
}

static void delete_armies(const uint8_t *game, const uint8_t *armies)
{
    uint16_t army = (uint16_t)l23g_rd16(game, GAME_ARMIES);
    while (army-- != 0) {
        const uint8_t *record = armies + ARMY_SIZE * army;
        if ((int8_t)record[ARMY_OWNER] != l23g_rd16(game, GAME_SIDE))
            continue;
        if (record[ARMY_TYPE] == HERO)
            W2D_CALL(w2d_l23_g_dropHeroItems)(record, l23g_rd16(record, ARMY_X), l23g_rd16(record, ARMY_Y));
        W2D_CALL(w2d_l23_g_deleteArmy)(record);
    }
}

static void reveal_map(uint8_t *map)
{
    for (int column = 0; column < MAP_WIDTH; ++column)
        for (int row = 0; row < MAP_HEIGHT; ++row)
            map[row * MAP_WIDTH + column] |= MAP_SEEN;
}

/* 2.2.4 a6d2:00bc: the side resigns (burn 0 from button 2, after the "graciously?" messages; 1 from button 3,
   with the closing message). */
void w2d_resignSide(int16_t burn, const int16_t *strings, const uint8_t *game, const uint8_t *armies,
    uint8_t *map, uint8_t *selection)
{
    W2D_CALL(w2d_l23_g_closeDialog)();
    if (burn == 0) {
        for (int16_t line = LINE_GRACIOUSLY; line < LINE_NOT_THINK; ++line)
            W2D_CALL(w2d_l23_g_message)(resign_text(strings, line), 0);
        two_lines(strings, LINE_NOT_THINK, LINE_BURN_ANYWAY);
        W2D_CALL(w2d_l23_g_drawMap)();
    }
    raze_cities(game);
    delete_armies(game, armies);
    if (l23g_rd16(game, GAME_REVEAL)) {
        reveal_map(map);
        W2D_CALL(w2d_l23_g_statusSide)(l23g_rd16(game, GAME_SIDE));
    }
    for (int i = 0; i < SELECTION_BYTES; ++i)
        selection[i] = 0;
    W2D_CALL(w2d_l23_g_rebuildOccupancy)();
    W2D_CALL(w2d_l23_g_clearPath)();
    W2D_CALL(w2d_l23_g_redrawMain)(1, 1, 1);
    if (burn == 1)
        two_lines(strings, LINE_BURNED, LINE_COME);
}

/* 2.2.4 a6d2:0314: button 1 closes the dialog and redraws the main screen. */
void w2d_resignCancel(void)
{
    W2D_CALL(w2d_l23_g_closeDialog)();
    W2D_CALL(w2d_l23_g_redrawMain)(1, 1, 1);
}

/* 2.2.4 a6d2:032c: all three buttons up. */
void w2d_resignLegal(void)
{
    W2D_CALL(w2d_l23_g_setButton)(BUTTON_CANCEL, BUTTON_UP);
    W2D_CALL(w2d_l23_g_setButton)(BUTTON_RESIGN, BUTTON_UP);
    W2D_CALL(w2d_l23_g_setButton)(BUTTON_BURN, BUTTON_UP);
    W2D_CALL(w2d_l23_g_refresh)();
}

/* 2.2.4 a6d2:035a: the capture key, the three buttons and help; always answers 0. */
int16_t w2d_resignEvent(const int16_t *event)
{
    const int16_t message = event[1];
    switch (event[0]) {
    case L23G_EVENT_KEY:
        if (message == L23G_KEY_CAPTURE)
            W2D_CALL(w2d_l23_g_capture)();
        break;
    case L23G_EVENT_BUTTON:
        if (message == BUTTON_CANCEL)
            W2D_CALL(w2d_l23_g_resignCancel)();
        else if (message == BUTTON_RESIGN)
            W2D_CALL(w2d_l23_g_resignSide)(0);
        else if (message == BUTTON_BURN)
            W2D_CALL(w2d_l23_g_resignSide)(1);
        break;
    case L23G_EVENT_HELP:
        W2D_CALL(w2d_l23_g_viewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 a6d2:03ca: the pointer. */
void w2d_resignCursor(void)
{
    W2D_CALL(w2d_l23_g_setCursor)(L23G_CURSOR_POINTER);
}

/* 2.2.4 a6d2:03d7: the dialog's shadow once opened, a view notice when on top again. */
void w2d_resignPrePost(int16_t phase)
{
    if (phase == L23G_PHASE_OPENED)
        W2D_CALL(w2d_l23_g_dropShadow)(DIALOG);
    else if (phase == L23G_PHASE_ON_TOP)
        W2D_CALL(w2d_l23_g_notifyView)();
}

/* 2.2.4 a6d2:0423: the draw handler does nothing. */
void w2d_resignDraw(void)
{
}
