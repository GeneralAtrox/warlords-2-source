#include "dlane18_b.h"

#include <string.h>

/* The hero dialog's handlers (Deluxe 2.2.4, 8b30): done, the army popup, legal buttons, events, cursor, pre/post
   and draw. W3 0.10b War3/Herolst.cpp herolstEvent, herolstLegal, herolstCursor, herolstPrePost, herolstDraw. */

enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_DATA = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_PAD_DOWN = 11, EVENT_PAD_MOVE = 13, EVENT_LIST = 16,
       EVENT_LIST_DOUBLE = 17, EVENT_HELP = 18, KEY_CAPTURE = 0xf1, RIGHT_BUTTON = 2 };
enum { BUTTON_DONE = 1, BUTTON_TAKE = 2, BUTTON_DROP = 3, BUTTON_PREVIOUS = 4, BUTTON_NEXT = 5 };
enum { BUTTON_UP = 0, BUTTON_OFF = 2, LIST_CARRIED = 1, PAD_MAP = 1, PAD_ARMIES = 2, NO_SELECTION = -1 };
enum { MAP_LEFT = 20, MAP_WIDTH = 0x70, MAP_HEIGHT = 0x9c, ARMIES_LEFT = 0xfc, ARMY_WIDTH = 32, SLOTS = 8 };
enum { CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16, POPUP_TEXTS = 0x85 };

/* 2.2.4 8b30:0801, W3 herolstEvent's done button. */
void w2d_heroDialogDone(void)
{
    W2D_CALL(w2d_l18b_beforeClose)();
    W2D_CALL(w2d_l18b_closeDialog)();
    W2D_CALL(w2d_l18b_mapPanel)(1, 1, 0);
    W2D_CALL(w2d_l18b_news)(3, 0, 0, 0, 0);
}

/* 2.2.4 8b30:0df7, W3 popupArmy for BUTT_ARMY0..7: slot 0 is the hero, 1.. the other armies on its square in list
   order. Past the last army a two-line note is shown. count is the frame word w2d_collectArmiesAt fills. */
void w2d_heroDialogArmyPopup(int16_t slot, int16_t x, int16_t y, const uint8_t *dialog, const uint8_t *lists,
                             const uint8_t *state, const uint8_t *armies, const int16_t *strings,
                             const uint8_t *occupants, uint8_t *count)
{
    int16_t slots[12];
    if (slot < 0)
        slot = 0;
    if (slot > SLOTS - 1)
        slot = SLOTS - 1;
    const uint16_t hero = l18b_record(l18b_hero(dialog, lists));
    const uint8_t *record = armies + (uint16_t)(hero - L18B_ARMY_BANK);
    W2D_CALL(w2d_l18b_collectArmies)(l18b_rd16(record, 0), l18b_rd16(record, 2), count);
    const int16_t n = l18b_rd16(count, 0);
    if (slot >= n) {
        W2D_CALL(w2d_l18b_popupBox)(x, y, 0);
        const uint32_t second = W2D_CALL(w2d_l18b_stringText)(*strings, POPUP_TEXTS, 1);
        W2D_CALL(w2d_l18b_twoLines)(W2D_CALL(w2d_l18b_stringText)(*strings, POPUP_TEXTS, 0), second);
        return;
    }
    int16_t next = 1;
    for (int16_t i = 0; i < n; ++i) {
        const uint16_t offset = (uint16_t)l18b_rd16(occupants, (uint32_t)(4 * i));
        const uint16_t segment = (uint16_t)l18b_rd16(occupants, (uint32_t)(4 * i + 2));
        slots[i] = segment == L18B_ARMY_SEGMENT && offset == hero ? 0 : next++;
    }
    uint16_t found = 0;
    for (int16_t i = 0; i < n; ++i) {
        if (slots[i] == slot) {
            found = (uint16_t)l18b_rd16(occupants, (uint32_t)(4 * i));
            break;
        }
    }
    const uint8_t *army = armies + (uint16_t)(found - L18B_ARMY_BANK);
    int16_t type = (int8_t)army[4];
    if (type == L18B_HERO_TYPE && l18b_rd16(state, (uint32_t)(int32_t)(L18B_HERO_PICTURES + 2 * (int8_t)army[10])) == 1)
        ++type;
    W2D_CALL(w2d_l18b_popupBody)(type, (int8_t)army[6], (int8_t)army[8], (int8_t)army[11], (int8_t)army[7],
                                 (int8_t)army[10], x, y);
}

/* 2.2.4 8b30:0f8f, W3 herolstLegal: previous and next with more than one hero, take or drop by the selected
   list. */
void w2d_heroDialogLegal(const uint8_t *dialog, const uint8_t *lists)
{
    const int16_t browse = l18b_rd16(dialog, L18B_COUNT) > 1 ? BUTTON_UP : BUTTON_OFF;
    W2D_CALL(w2d_l18b_setButton)(BUTTON_NEXT, browse);
    W2D_CALL(w2d_l18b_setButton)(BUTTON_PREVIOUS, browse);
    if (l18b_rd16(lists, L18B_SELECTED) != NO_SELECTION) {
        const int16_t shown = l18b_rd16(lists, L18B_WHICH) == LIST_CARRIED ? BUTTON_DROP : BUTTON_TAKE;
        W2D_CALL(w2d_l18b_eraseButton)(shown == BUTTON_DROP ? BUTTON_TAKE : BUTTON_DROP);
        W2D_CALL(w2d_l18b_setButton)(shown, BUTTON_UP);
        W2D_CALL(w2d_l18b_markButton)(shown);
    } else {
        W2D_CALL(w2d_l18b_eraseButton)(BUTTON_DROP);
        W2D_CALL(w2d_l18b_setButton)(BUTTON_TAKE, BUTTON_OFF);
        W2D_CALL(w2d_l18b_markButton)(BUTTON_TAKE);
    }
    W2D_CALL(w2d_l18b_enableArea)(PAD_MAP);
    W2D_CALL(w2d_l18b_enableArea)(PAD_ARMIES);
    W2D_CALL(w2d_l18b_setButton)(BUTTON_DONE, BUTTON_UP);
    W2D_CALL(w2d_l18b_refresh)();
}

static int16_t map_cell(int16_t at, int16_t limit)
{
    int16_t cell = (int16_t)((int16_t)(at - MAP_LEFT) / 2);
    if (cell < 0)
        cell = 0;
    return cell < limit ? cell : limit;
}

/* 2.2.4 8b30:1047, W3 herolstEvent. A right press is turned into a help event; a press or drag on the map picks
   the nearest hero; help on an army slot shows that army. */
int16_t w2d_heroDialogEvent(int16_t *event, const uint8_t *active, uint8_t *lists)
{
    const int16_t message = event[EVENT_MESSAGE];
    int32_t data;
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l18b_screenCapture)();
        break;
    case EVENT_BUTTON:
        switch (message) {
        case BUTTON_DONE: W2D_CALL(w2d_l18b_done)(); break;
        case BUTTON_TAKE: W2D_CALL(w2d_l18b_take)(); break;
        case BUTTON_DROP: W2D_CALL(w2d_l18b_drop)(); break;
        case BUTTON_PREVIOUS: W2D_CALL(w2d_l18b_previous)(); break;
        case BUTTON_NEXT: W2D_CALL(w2d_l18b_next)(); break;
        default: break;
        }
        break;
    case EVENT_LIST:
        if (*active) {
            l18b_wr16(lists, L18B_WHICH, message);
            l18b_wr16(lists, L18B_SELECTED, event[EVENT_DATA]);
            W2D_CALL(w2d_l18b_notifyView)();
        }
        break;
    case EVENT_LIST_DOUBLE:
        if (*active) {
            l18b_wr16(lists, L18B_WHICH, message);
            l18b_wr16(lists, L18B_SELECTED, event[EVENT_DATA]);
            if (message == LIST_CARRIED)
                W2D_CALL(w2d_l18b_drop)();
            else
                W2D_CALL(w2d_l18b_take)();
        }
        break;
    case EVENT_PAD_DOWN:
        memcpy(&data, event + EVENT_DATA, sizeof data);
        if (data == RIGHT_BUTTON) {
            event[EVENT_TYPE] = EVENT_HELP;
            return w2d_heroDialogEvent(event, active, lists);
        }
        /* fall through */
    case EVENT_PAD_MOVE:
        W2D_CALL(w2d_l18b_pickNearest)(map_cell(event[EVENT_X], MAP_WIDTH), map_cell(event[EVENT_Y], MAP_HEIGHT));
        break;
    case EVENT_HELP:
        if (W2D_CALL(w2d_l18b_areaAt)(event[EVENT_X], event[EVENT_Y]) == PAD_ARMIES)
            W2D_CALL(w2d_l18b_armyPopup)((int16_t)((int16_t)(event[EVENT_X] - ARMIES_LEFT) / ARMY_WIDTH),
                                         event[EVENT_X], event[EVENT_Y]);
        else
            W2D_CALL(w2d_l18b_viewHelp)(L18B_DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 8b30:1238, W3 herolstCursor. */
void w2d_heroDialogCursor(void)
{
    W2D_CALL(w2d_l18b_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 8b30:1245, W3 herolstPrePost: the shadow after opening (phase 2), a view notice on phase 16, through the
   16-word jump table at 8b30:1271. */
void w2d_heroDialogPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l18b_dropShadow)(L18B_DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l18b_notifyView)();
}

/* 2.2.4 8b30:1291, W3 herolstDraw: the dialog has nothing of its own to draw (push bp; mov bp, sp; pop bp; retf). */
void w2d_heroDialogDraw(void)
{
}
