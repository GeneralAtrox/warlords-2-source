#include "dlane19_a.h"

/* The diplomacy dialog of Deluxe 2.2.4 (overlay segment 7d9b, dialog 0x1c, view 0x1e). The proposals page shows,
   for every other side, its banner, its current and requested standing toward the viewing side, and three buttons
   (peace, the middle standing, war) with the viewer's own request held down. The report page is lane 17's
   (7d9b:0000, 0023, 03cd). Relations are 8x8 bytes at 0x153b in the game state, row = from side: bits 0-1 the
   current standing, 2-3 the requested one. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x4375, offset)

enum { DIALOG = 0x1c, VIEW = 0x1e, SIDES = 8, GAME_SEGMENT = 0x3ba8, NAME_SIZE = 20 };
enum { LEVELS = 0xd0, ACTIVE = 0x137, RELATIONS = 0x153b };
enum { TITLE_GROUP = 0x6d, LABEL_GROUP = 0x6f, LABELS = 7 };
enum { FONT = 3, INK = 0x7f, SHADE = 0x23, FACE = 0x28, EDGE = 0x20, BANNER_SIZE = 3, BOX = 0x27 };
enum { FIRST_COLUMN = 0xd3, COLUMN_WIDTH = 0x28, BANNER_Y = 0x33, CURRENT_Y = 0x5b, REQUESTED_Y = 0x83 };
enum { ICONS = 0xb5, ICON_X = 0x78, ICON_Y = 0x78, ICON_SIZE = 0x28 };
enum { BUTTON_CLOSE = 1, BUTTON_REPORT = 2, BUTTON_PROPOSALS = 3, BUTTON_ROW = 7, BUTTON_DOWN = 10, BUTTON_UP = 0 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_X = 7, EVENT_Y = 8 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_HELP = 0x12, KEY_CAPTURE = 0xf1, CURSOR_POINTER = 1 };
enum { PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

static const int16_t button_row[3] = { 4, 11, 18 };
static const int16_t button_y[3] = { 0xb9, 0xe1, 0x109 };
static const int16_t help_topic[3] = { 0xc8, 0x12c, 0x190 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static int16_t current(uint8_t relation)
{
    return (int16_t)(relation & 3);
}

static int16_t requested(uint8_t relation)
{
    return (int16_t)(relation >> 2 & 3);
}

static void label_text(int16_t x, int16_t y, uint32_t text)
{
    W2D_CALL(w2d_l19_a_drawText)(FONT, x, y, text, INK, SHADE, FACE, EDGE, 0);
}

/* A grey box where a side takes no part. */
static void grey_box(int16_t x, int16_t top)
{
    W2D_CALL(w2d_l19_a_setColor)(1);
    W2D_CALL(w2d_l19_a_shadow)(x, top, (int16_t)(x + BOX), (int16_t)(top + BOX), SHADE, FACE);
    W2D_CALL(w2d_l19_a_rect)((int16_t)(x + 1), (int16_t)(top + 1), (int16_t)(x + BOX - 1), (int16_t)(top + BOX - 1));
}

static void standing_icon(int16_t standing, int16_t x, int16_t top)
{
    W2D_CALL(w2d_l19_a_blit)(ICONS, (int16_t)(ICON_X + ICON_SIZE * standing), ICON_Y, ICON_SIZE, ICON_SIZE, x, top);
}

/* The column of a standing button is a side, skipping the viewer's own when the viewer's level is 0. */
static int16_t column_side(int16_t column, int16_t viewer, const uint8_t *game)
{
    if (!rd16(game, (uint16_t)(LEVELS + 2 * viewer)) && column >= viewer)
        ++column;
    return column;
}

/* 2.2.4 7d9b:03f1: with diplomacy on, the proposals page. */
void w2d_showDiplomacyProposals(const int16_t *enabled, uint8_t *mode)
{
    if (!*enabled)
        return;
    *mode = 0;
    W2D_CALL(w2d_l19_a_proposals)(0);
    W2D_CALL(w2d_l19_a_notifyView)();
}

/* 2.2.4 7d9b:0417: mode 0 draws the whole proposals page, any other mode only sets its buttons. */
void w2d_drawDipact(int16_t mode, const int16_t *opened, const int16_t *file, const int16_t *viewer,
    const uint8_t *game)
{
    static const int16_t label_y[LABELS] = { 0x69, 0x9b, 0xbf, 0xd3, 0xe7, 0xfb, 0x10f };
    int16_t column = 0;
    if (!*opened)
        W2D_CALL(w2d_l19_a_openDialog)(DIALOG, HANDLER(0x6b), HANDLER(0x70), HANDLER(0x5c), HANDLER(0x61),
            HANDLER(0x66));
    if (!mode) {
        W2D_CALL(w2d_l19_a_setStrv)(1, W2D_CALL(w2d_l19_a_stringText)(*file, TITLE_GROUP, 0));
        W2D_CALL(w2d_l19_a_banner)(*viewer, BANNER_SIZE, 0, 0x23, BANNER_Y);
        label_text(0x53, 0x3e, FAR(GAME_SEGMENT, *viewer * NAME_SIZE));
        for (int16_t i = 0; i < LABELS; ++i)
            label_text(0x2b, label_y[i], W2D_CALL(w2d_l19_a_stringText)(*file, LABEL_GROUP, i));
    }
    for (int16_t side = 0; side < SIDES; ++side) {
        if (*viewer == side)
            continue;
        const int16_t x = (int16_t)(FIRST_COLUMN + COLUMN_WIDTH * column);
        const int active = rd16(game, (uint16_t)(ACTIVE + 2 * side)) != 0;
        if (!mode) {
            const uint8_t theirs = game[RELATIONS + SIDES * side + *viewer];
            if (active)
                W2D_CALL(w2d_l19_a_banner)(side, BANNER_SIZE, 0, x, BANNER_Y);
            if (!active)
                grey_box(x, CURRENT_Y);
            else
                standing_icon(current(theirs), x, CURRENT_Y);
            if (!active || current(theirs) == requested(theirs)) {
                grey_box(x, REQUESTED_Y);
                W2D_CALL(w2d_l19_a_paintRect)((int16_t)(x + 2), REQUESTED_Y + 2, (int16_t)(x + BOX - 1),
                    REQUESTED_Y + BOX - 1);
            } else {
                standing_icon(requested(theirs), x, REQUESTED_Y);
            }
        }
        const int16_t ours = requested(game[RELATIONS + SIDES * *viewer + side]);
        for (int16_t level = 0; level < 3; ++level) {
            if (!active)
                grey_box(x, button_y[level]);
            else
                W2D_CALL(w2d_l19_a_setButton)((int16_t)(button_row[level] + column),
                    ours == level ? BUTTON_DOWN : BUTTON_UP);
        }
        ++column;
    }
    W2D_CALL(w2d_l19_a_setButton)(BUTTON_REPORT, BUTTON_UP);
    W2D_CALL(w2d_l19_a_refresh)();
}

/* 2.2.4 7d9b:0973: the report button clears the proposals page and shows the report. */
void w2d_switchToDiplomacyReport(void)
{
    W2D_CALL(w2d_l19_a_paintRect)(0, 0x2b, 0x208, 0x138);
    W2D_CALL(w2d_l19_a_eraseButton)(BUTTON_REPORT);
    for (int16_t i = 0; i < BUTTON_ROW; ++i) {
        for (int level = 0; level < 3; ++level)
            W2D_CALL(w2d_l19_a_eraseButton)((int16_t)(button_row[level] + i));
    }
    W2D_CALL(w2d_l19_a_showReport)();
}

/* 2.2.4 7d9b:09c6: a standing button sends the viewer's request for one side. */
void w2d_proposeDiplomacyStanding(int16_t level, int16_t column, const int16_t *viewer, const uint8_t *game)
{
    W2D_CALL(w2d_l19_a_standing)(*viewer, column_side(column, *viewer, game), level);
}

/* 2.2.4 7d9b:09fa: a side's request toward another, then the buttons again if the proposals page is up. */
void w2d_msgDiplomacyOffer(int16_t side, int16_t other, int16_t level, uint8_t *game, const uint8_t *mode)
{
    uint8_t *relation = game + (uint16_t)(RELATIONS + SIDES * side + other);
    *relation = (uint8_t)((*relation & 0xf3) | (level & 3) << 2);
    if (W2D_CALL(w2d_l19_a_viewId)() == VIEW && !*mode) {
        W2D_CALL(w2d_l19_a_proposals)(1);
        W2D_CALL(w2d_l19_a_notifyView)();
    }
}

/* 2.2.4 7d9b:12c7. */
void w2d_diplomacyLegal(void)
{
    W2D_CALL(w2d_l19_a_setButton)(BUTTON_CLOSE, BUTTON_UP);
    W2D_CALL(w2d_l19_a_refresh)();
}

static void button_pressed(int16_t button)
{
    if (button == BUTTON_CLOSE)
        W2D_CALL(w2d_l19_a_closeDialog)();
    else if (button == BUTTON_REPORT)
        W2D_CALL(w2d_l19_a_reportButton)();
    else if (button == BUTTON_PROPOSALS)
        W2D_CALL(w2d_l19_a_clearReport)();
    else {
        for (int16_t level = 0; level < 3; ++level) {
            if (button >= button_row[level] && button < button_row[level] + BUTTON_ROW)
                W2D_CALL(w2d_l19_a_propose)(level, (int16_t)(button - button_row[level]));
        }
    }
}

/* Help on a standing button names its side, any other place the view's help. */
static void help_at(const int16_t *event, int16_t viewer, const uint8_t *game)
{
    const int16_t button = W2D_CALL(w2d_l19_a_buttonAt)(event[EVENT_X], event[EVENT_Y]);
    for (int16_t level = 0; level < 3; ++level) {
        const int16_t first = button_row[level], last = (int16_t)(first + BUTTON_ROW - 1);
        if (button < first || button > last)
            continue;
        const int16_t side = column_side((int16_t)(button - first), viewer, game);
        W2D_CALL(w2d_l19_a_openHelp)(DIALOG, (int16_t)(help_topic[level] + side), event[EVENT_X], event[EVENT_Y]);
        return;
    }
    W2D_CALL(w2d_l19_a_viewHelp)(DIALOG, (const uint8_t *)event);
}

/* 2.2.4 7d9b:12dd: the capture key, the buttons and help. Always 0. */
int16_t w2d_diplomacyEvent(const int16_t *event, const int16_t *viewer, const uint8_t *game)
{
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] == KEY_CAPTURE)
            W2D_CALL(w2d_l19_a_screenCapture)();
        break;
    case EVENT_BUTTON:
        button_pressed(event[EVENT_MESSAGE]);
        break;
    case EVENT_HELP:
        help_at(event, *viewer, game);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 7d9b:143e. */
void w2d_diplomacyCursor(void)
{
    W2D_CALL(w2d_l19_a_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 7d9b:144b: the shadow once opened, a redraw and a view notice on phase 16 (jump table at 7d9b:147c). */
void w2d_diplomacyPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED) {
        W2D_CALL(w2d_l19_a_dropShadow)(DIALOG);
    } else if (phase == PHASE_ON_TOP) {
        W2D_CALL(w2d_l19_a_redraw)();
        W2D_CALL(w2d_l19_a_notifyView)();
    }
}

/* 2.2.4 7d9b:149c: the draw handler is empty. */
void w2d_diplomacyDraw(void)
{
}

/* 2.2.4 7d9b:14a1: on the diplomacy view, the page the mode names. */
void w2d_redrawDiplomacyDialog(const uint8_t *mode)
{
    if (W2D_CALL(w2d_l19_a_viewId)() != VIEW)
        return;
    if (*mode)
        W2D_CALL(w2d_l19_a_reportGrid)();
    else
        W2D_CALL(w2d_l19_a_proposals)(0);
}
