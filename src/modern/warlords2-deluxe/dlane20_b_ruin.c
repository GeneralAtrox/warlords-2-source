#include "dlane20_b.h"

/* The ruin result dialog (0x13) of Deluxe 2.2.4 segment ab28, opened after a hero searches a ruin. Its handlers sit
   behind the overlay stubs of segment 44d6. Button 1 leaves; button 2 hands the items on the hero's square to it. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x44d6, offset)

enum { DIALOG = 0x13, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { LEAVE = 1, TAKE = 2, TAKE_ICON_SHIFT = -310 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_HELP = 18 };
enum { KEY_ENTER = 0x0d, KEY_CAPTURE = 0xf1 };
enum { ARMY_COUNT = 0x181, ARMY_BANK = 0x8880, ARMY_SEGMENT = 0x2dc1, ARMY_SIZE = 22 };
enum { ITEM_STATE = 0xcff, ITEM_HOLDER = 0xd00, ITEM_SIZE = 29, CARRIED = 3, QUERY_AT_SQUARE = 3 };
enum { SELECTED = 0, GROUP = 4, NEWS_SEARCH = 3 };

static uint16_t rd16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

static uint32_t rd32(const uint8_t *block, uint16_t at)
{
    return rd16(block, at) | (uint32_t)rd16(block, (uint16_t)(at + 2)) << 16;
}

static void wr32(uint8_t *block, uint16_t at, uint32_t value)
{
    wr16(block, at, (uint16_t)value);
    wr16(block, (uint16_t)(at + 2), (uint16_t)(value >> 16));
}

/* The collected group becomes the selected group; the selected army, when there is one, replaces it. */
static void set_group(uint8_t *selection, uint32_t collected)
{
    wr32(selection, GROUP, collected);
    if (rd32(selection, SELECTED) != 0)
        wr32(selection, GROUP, rd32(selection, SELECTED));
}

/* 2.2.4 ab28:0000. */
void w2d_openRuinResultDialog(int16_t *line)
{
    W2D_CALL(w2d_l20_b_openDialog)(DIALOG, HANDLER(0x48), HANDLER(0x4d), HANDLER(0x39), HANDLER(0x3e), HANDLER(0x43));
    W2D_CALL(w2d_l20_b_notifyView)();
    *line = 0;
}

/* 2.2.4 ab28:0038: each line has its place (x, y) in the table ds:0x2858. */
void w2d_drawRuinResultLine(uint16_t offset, uint16_t segment, int16_t *line, const int16_t *places)
{
    const uint16_t at = (uint16_t)(2 * *line);

    W2D_CALL(w2d_l20_b_drawText)(3, places[at], places[at + 1], FAR(segment, offset), 0x7f, 0x23, 0x28, 0x20, 0);
    *line = (int16_t)(*line + 1);
}

/* 2.2.4 ab28:0071: found items make taking them the default button. */
void w2d_setRuinResultButtons(int16_t found, int16_t *choice)
{
    if ((uint8_t)found != 0) {
        *choice = TAKE;
        W2D_CALL(w2d_l20_b_setButton)(TAKE, 0);
        W2D_CALL(w2d_l20_b_iconOffset)(1, TAKE_ICON_SHIFT, 0);
    } else {
        *choice = LEAVE;
    }
    W2D_CALL(w2d_l20_b_setImage)(1, 2);
    W2D_CALL(w2d_l20_b_setButton)(LEAVE, 0);
    W2D_CALL(w2d_l20_b_refresh)();
}

/* The army number of the far pointer offset:segment, from the last army down; -1 when it is none of them. */
static int16_t army_number(const uint8_t *state, uint16_t offset, uint16_t segment)
{
    int16_t index = (int16_t)rd16(state, ARMY_COUNT);

    while (index-- != 0) {
        if (segment == ARMY_SEGMENT && offset == (uint16_t)(ARMY_BANK + ARMY_SIZE * index))
            return index;
    }
    return -1;
}

/* 2.2.4 ab28:00c2: the items the query found on the selected army's square become carried by it. */
void w2d_ruinResultTakeItems(uint8_t *state, const uint8_t *armies, uint8_t *selection, const int16_t *found_count,
                             const int16_t *found, int16_t *count)
{
    const uint16_t offset = rd16(selection, SELECTED);
    const int16_t holder = army_number(state, offset, rd16(selection, SELECTED + 2));
    const uint8_t *army = armies + (uint16_t)(offset - ARMY_BANK);
    int16_t i;

    W2D_CALL(w2d_l20_b_itemQuery)(QUERY_AT_SQUARE, (int16_t)rd16(army, 0), (int16_t)rd16(army, 2), 0);
    for (i = 0; i < *found_count; i++) {
        const uint16_t item = (uint16_t)(ITEM_SIZE * found[i]);

        wr16(state, (uint16_t)(ITEM_HOLDER + item), (uint16_t)holder);
        state[(uint16_t)(ITEM_STATE + item)] = CARRIED;
        W2D_CALL(w2d_l20_b_sendItem)(found[i]);
    }
    W2D_CALL(w2d_l20_b_closeDialog)();
    set_group(selection, W2D_CALL(w2d_l20_b_collectArmies)((int16_t)rd16(army, 0), (int16_t)rd16(army, 2),
                                                          (uint8_t *)count));
    W2D_CALL(w2d_l20_b_sortGroup)(*count, 0);
    W2D_CALL(w2d_l20_b_selectGroup)(rd32(selection, GROUP));
    W2D_CALL(w2d_l20_b_mapPanel)(1, 0, 1);
    W2D_CALL(w2d_l20_b_news)(NEWS_SEARCH, 0, 0, 0, 0);
}

/* 2.2.4 ab28:01d6: the group on the searched square (ds:0x98be x, ds:0x98bc y) is selected again. */
void w2d_ruinResultLeave(const int16_t *where, uint8_t *selection, int16_t *count)
{
    W2D_CALL(w2d_l20_b_closeDialog)();
    set_group(selection, W2D_CALL(w2d_l20_b_collectArmies)(where[1], where[0], (uint8_t *)count));
    if (*count > 0) {
        W2D_CALL(w2d_l20_b_sortGroup)(*count, 0);
        W2D_CALL(w2d_l20_b_selectGroup)(rd32(selection, GROUP));
    }
    W2D_CALL(w2d_l20_b_mapPanel)(1, 0, 1);
}

/* 2.2.4 ab28:0240. */
void w2d_ruinResultLegal(void)
{
    W2D_CALL(w2d_l20_b_refresh)();
}

static void run_button(int16_t button)
{
    if (button == LEAVE)
        W2D_CALL(w2d_l20_b_leave)();
    else if (button == TAKE)
        W2D_CALL(w2d_l20_b_takeItems)();
}

/* 2.2.4 ab28:024a: Enter presses the default button ds:0x98c0. */
int16_t w2d_ruinResultEvent(const int16_t *event, const int16_t *choice)
{
    const int16_t message = event[EVENT_MESSAGE];

    switch (event[EVENT_TYPE]) {
    case EVENT_BUTTON:
        run_button(message);
        break;
    case EVENT_KEY:
        if (message == KEY_ENTER) {
            W2D_CALL(w2d_l20_b_changeButton)(*choice, 1);
            W2D_CALL(w2d_l20_b_wait)(1);
            W2D_CALL(w2d_l20_b_changeButton)(*choice, 0);
            run_button(*choice);
        } else if (message == KEY_CAPTURE) {
            W2D_CALL(w2d_l20_b_screenCapture)();
        }
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l20_b_viewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 ab28:02f5. */
void w2d_ruinResultCursor(void)
{
    W2D_CALL(w2d_l20_b_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 ab28:0302: a 16-entry jump table at ab28:032e for phases 1..16. */
void w2d_ruinResultPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l20_b_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l20_b_notifyView)();
}

/* 2.2.4 ab28:034e: the draw handler is empty. */
void w2d_ruinResultDraw(void)
{
}
