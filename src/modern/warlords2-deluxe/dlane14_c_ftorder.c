#include "dlane14_c.h"

#include <string.h>

/* The fight order dialog of Deluxe 2.2.4 (overlay segment 8618), W3 0.10b War3/Ftorder.cpp. Each side keeps the
   rank of each of its 29 unit types; the dialog shows the first 27 ranks as pads and swaps ranks. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x43bb, offset)
#define DATA(offset) FAR(0x4573, offset)

enum { DIALOG = 0x19, TYPES = 29, PADS = 27, COLUMNS = 4 };
enum { RANKS = 0x60b, DEFAULT_RANKS = 0x6f3, NAMES = 0, NAME_SIZE = 20, GAME_SEGMENT = 0x3ba8 };
enum { NUMBER_FORMAT = 0x1b90 };   /* "%d." in the data segment */
enum { TEXT_FILE_BLOCK = 0x80, TITLE_TEXT = 0, SIDE_TEXT = 1 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_DATA = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_PAD_DOWN = 11, EVENT_HELP = 18, KEY_CAPTURE = 0xf1, RIGHT_BUTTON = 2 };
enum { BUTTON_OKAY = 1, BUTTON_CANCEL = 2, BUTTON_DEFAULT = 3, BUTTON_EARLIER = 4, BUTTON_LATER = 5 };
enum { BUTTON_UP = 0, BUTTON_OFF = 2, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { FACE = 0x7f, EDGE = 0x23, SHADOW = 0x28, STYLE = 0x20, ALIGN_RIGHT = 2, SMALL_FONT = 3 };
enum { POPUP_A = 0x18, POPUP_B = 0x16, POPUP_C = 0x1a, POPUP_D = 0x1c }; /* words of the 62-byte unit record */

static uint8_t *side_ranks(uint8_t *game, const int16_t *side)
{
    return game + RANKS + TYPES * *side;
}

/* The first unit type holding a rank, TYPES when none does. */
static int16_t type_of_rank(const uint8_t *ranks, int16_t rank)
{
    int16_t type = 0;
    while (type < TYPES && (int8_t)ranks[type] != rank)
        ++type;
    return type;
}

static void swap_ranks(uint8_t *ranks, int16_t a, int16_t b)
{
    const int16_t first = type_of_rank(ranks, a), second = type_of_rank(ranks, b);
    const uint8_t rank = ranks[first];
    ranks[first] = ranks[second];
    ranks[second] = rank;
}

/* 2.2.4 8618:11b9, W3 draw_ftorder. Without all, the title, banners and pad numbers are drawn too; text is the
   80-byte buffer they are written in, text_far its far address for xSetStrv. */
void w2d_drawFtorder(uint8_t all, const int16_t *side, const int16_t *selected, const uint8_t *game,
                     const int16_t *strings, uint8_t *text, uint32_t text_far)
{
    const uint8_t *ranks = game + RANKS + TYPES * *side;
    if (!all) {
        W2D_CALL(w2d_l14_cSetStrv)(1, W2D_CALL(w2d_l14_cStringText)(*strings, TEXT_FILE_BLOCK, TITLE_TEXT));
        W2D_CALL(w2d_l14_cDrawBanner)(*side, 3, 0, 15, 15);
        W2D_CALL(w2d_l14_cDrawBanner)(*side, 3, 0, 0x1b7, 15);
        const uint32_t format = W2D_CALL(w2d_l14_cStringText)(*strings, TEXT_FILE_BLOCK, SIDE_TEXT);
        W2D_CALL(w2d_l14_cFormat)(text, format, (int16_t)(NAMES + NAME_SIZE * *side));
        W2D_CALL(w2d_l14_cSetStrv)(2, text_far);
    }
    for (int16_t rank = 0; rank < PADS; ++rank) {
        const int16_t column = rank % COLUMNS, row = rank / COLUMNS;
        const int16_t style = *selected == rank ? (int16_t)(uint8_t)(*side + 2) : 1;
        W2D_CALL(w2d_l14_cDrawArmy)(type_of_rank(ranks, rank), *side, 0, (int16_t)(120 * column + 58),
                                    (int16_t)(30 * row + 70), 0, 0, 0, 0, style, 0, 0);
        if (!all) {
            W2D_CALL(w2d_l14_cFormat)(text, DATA(NUMBER_FORMAT), (int16_t)(rank + 1));
            W2D_CALL(w2d_l14_cDrawText)(SMALL_FONT, (int16_t)(120 * column + 57), (int16_t)(30 * row + 76), text,
                                        FACE, EDGE, SHADOW, STYLE, ALIGN_RIGHT);
        }
    }
}

static void redraw(const int16_t *side, const int16_t *selected, const uint8_t *game)
{
    w2d_drawFtorder(1, side, selected, game, NULL, NULL, 0);
    W2D_CALL(w2d_l14_cNotifyView)();
}

/* 2.2.4 8618:1156, W3 openFtorder: keeps a copy of the side's ranks for cancel. */
void w2d_openFtorder(const int16_t *side, int16_t *selected, uint8_t *saved, uint8_t *game, const int16_t *strings,
                     uint8_t *text, uint32_t text_far)
{
    W2D_CALL(w2d_l14_cOpenDialog)(DIALOG, HANDLER(0x70), HANDLER(0x75), HANDLER(0x61), HANDLER(0x66), HANDLER(0x6b));
    *selected = -1;
    memcpy(saved, side_ranks(game, side), TYPES);
    w2d_drawFtorder(0, side, selected, game, strings, text, text_far);
    W2D_CALL(w2d_l14_cNotifyView)();
}

/* 2.2.4 8618:1327: cancel puts the saved ranks back. */
void w2d_ftorderCancel(const int16_t *side, const uint8_t *saved, uint8_t *game)
{
    memcpy(side_ranks(game, side), saved, TYPES);
    W2D_CALL(w2d_l14_cCloseDialog)();
}

/* 2.2.4 8618:1354, W3 ccFightOrder on okay: sends the side's ranks. */
void w2d_ftorderOkay(const int16_t *side, const uint8_t *game)
{
    W2D_CALL(w2d_l14_cSendFightOrder)(*side, game + RANKS + TYPES * *side);
    W2D_CALL(w2d_l14_cCloseDialog)();
}

/* 2.2.4 8618:1377: the default ranks. */
void w2d_ftorderDefault(const int16_t *side, int16_t *selected, uint8_t *game)
{
    memcpy(side_ranks(game, side), game + DEFAULT_RANKS, TYPES);
    *selected = -1;
    redraw(side, selected, game);
}

/* 2.2.4 8618:13b7: the selected rank moves one earlier. */
void w2d_ftorderEarlier(const int16_t *side, int16_t *selected, uint8_t *game)
{
    swap_ranks(side_ranks(game, side), *selected, (int16_t)(*selected - 1));
    --*selected;
    redraw(side, selected, game);
}

/* 2.2.4 8618:147c: the selected rank moves one later. */
void w2d_ftorderLater(const int16_t *side, int16_t *selected, uint8_t *game)
{
    swap_ranks(side_ranks(game, side), *selected, (int16_t)(*selected + 1));
    ++*selected;
    redraw(side, selected, game);
}

/* 2.2.4 8618:1541, W3 ftorderEvent's pad press: the selected pad again deselects, a first pad selects, a second
   swaps the two ranks. */
void w2d_ftorderSelect(int16_t id, const int16_t *side, int16_t *selected, uint8_t *game)
{
    if (*selected == id) {
        *selected = -1;
    } else if (*selected < 0) {
        *selected = id;
    } else {
        swap_ranks(side_ranks(game, side), *selected, id);
        *selected = -1;
    }
    redraw(side, selected, game);
}

/* 2.2.4 8618:1626: the unit type holding a rank, in an army popup at x, y. */
void w2d_drawFtorderArmy(int16_t rank, int16_t x, int16_t y, const int16_t *side, const uint8_t *game,
                         uint8_t *record)
{
    const int16_t type = type_of_rank(game + RANKS + TYPES * *side, rank);
    W2D_CALL(w2d_l14_cUnitRecord)(type, record);
    W2D_CALL(w2d_l14_cPopupBody)(type, l14c_rd16(record, POPUP_A), l14c_rd16(record, POPUP_B),
                                 l14c_rd16(record, POPUP_C), l14c_rd16(record, POPUP_D), x, y);
}

/* 2.2.4 8618:167e, W3 ftorderLegal. */
void w2d_ftorderLegal(const int16_t *selected)
{
    W2D_CALL(w2d_l14_cSetButton)(BUTTON_OKAY, BUTTON_UP);
    W2D_CALL(w2d_l14_cSetButton)(BUTTON_DEFAULT, BUTTON_UP);
    W2D_CALL(w2d_l14_cSetButton)(BUTTON_CANCEL, BUTTON_UP);
    W2D_CALL(w2d_l14_cSetButton)(BUTTON_EARLIER, *selected > 0 ? BUTTON_UP : BUTTON_OFF);
    W2D_CALL(w2d_l14_cSetButton)(BUTTON_LATER, *selected < 0 || *selected == PADS - 1 ? BUTTON_OFF : BUTTON_UP);
    for (int16_t pad = 1; pad <= PADS; ++pad)
        W2D_CALL(w2d_l14_cEnableArea)(pad);
    W2D_CALL(w2d_l14_cRefresh)();
}

/* 2.2.4 8618:1733, W3 ftorderEvent. A right press on a pad is turned into a help event. */
int16_t w2d_ftorderEvent(int16_t *event, const int16_t *side, int16_t *selected, const uint8_t *saved, uint8_t *game)
{
    int32_t data;
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] == KEY_CAPTURE)
            W2D_CALL(w2d_l14_cScreenCapture)();
        break;
    case EVENT_BUTTON:
        switch (event[EVENT_MESSAGE]) {
        case BUTTON_OKAY: w2d_ftorderOkay(side, game); break;
        case BUTTON_CANCEL: w2d_ftorderCancel(side, saved, game); break;
        case BUTTON_DEFAULT: w2d_ftorderDefault(side, selected, game); break;
        case BUTTON_EARLIER: w2d_ftorderEarlier(side, selected, game); break;
        case BUTTON_LATER: w2d_ftorderLater(side, selected, game); break;
        default: break;
        }
        break;
    case EVENT_PAD_DOWN:
        memcpy(&data, event + EVENT_DATA, sizeof data);
        if (data == RIGHT_BUTTON) {
            event[EVENT_TYPE] = EVENT_HELP;
            return w2d_ftorderEvent(event, side, selected, saved, game);
        }
        w2d_ftorderSelect((int16_t)(W2D_CALL(w2d_l14_cAreaAt)(event[EVENT_X], event[EVENT_Y]) - 1), side, selected,
                          game);
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l14_cViewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 8618:181d, W3 ftorderCursor. */
void w2d_ftorderCursor(void)
{
    W2D_CALL(w2d_l14_cSetCursor)(CURSOR_POINTER);
}

/* 2.2.4 8618:182a, W3 ftorderPrePost. */
void w2d_ftorderPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l14_cDropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l14_cNotifyView)();
}
