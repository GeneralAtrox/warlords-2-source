#include "dlane18_d.h"

/* The items report of Deluxe 2.2.4 (overlay segment 8f1a, dialog 0x0e). The 22 item records (29 bytes each) sit at
   0xce9 in the game-state segment 3ba8; 0..7 are the sides' standards, 8..21 the fourteen items the report lists.
   Classic 1.02 lists them the same way through its own dialog layer (w2c_drawItemsReportDialog, 66d4:0c50). */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x4407, offset)
#define DATA(offset) FAR(0x4573, offset)

enum { DIALOG = 0x0e, GAME_SEGMENT = 0x3ba8, ITEMS = 0xce9, ITEM_SIZE = 29, FIRST_ITEM = 8, LISTED = 14 };
enum { KIND = 20, STRENGTH = 21, HOLDER = 22, HOLDER_INDEX = 23, GROUND_X = 25, GROUND_Y = 27 };
enum { HOLDER_NONE = 0, HOLDER_GROUND = 1, HOLDER_SITE = 2, HOLDER_HERO = 3 };
enum { SITES = 0x811, SITE_SIZE = 31, ARMY_SIZE = 22 };
enum { TEXT = 0x99ee, STANDARD_TEXT = 0x8d8a };         /* ds: the line buffer, the text for kind 5 */
enum { TITLE_GROUP = 0xa7, LINE_GROUP = 0xa8, HELP_GROUP = 0x45, HELP_TOPIC = 8 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_KEY = 5, EVENT_BUTTON = 9, KEY_CAPTURE = 0xf1 };
enum { BUTTON_OKAY = 1, BUTTON_HELP = 2, BUTTON_UP = 0, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static uint16_t item_at(int16_t item)
{
    return (uint16_t)(ITEMS + ITEM_SIZE * item);
}

/* 2.2.4 8f1a:0cee: the square of an item lying on the ground, kept at a site, or carried by a hero. 0 when it is
   nowhere; any other holder answers 1 without a square. */
uint8_t w2d_itemLocation(int16_t item, int16_t *x, int16_t *y, const uint8_t *game, const uint8_t *armies)
{
    const uint8_t *record = game + item_at(item);
    uint16_t at;
    switch ((int8_t)record[HOLDER]) {
    case HOLDER_NONE:
        return 0;
    case HOLDER_GROUND:
        *x = rd16(record, GROUND_X);
        *y = rd16(record, GROUND_Y);
        break;
    case HOLDER_SITE:
        at = (uint16_t)(SITES + SITE_SIZE * rd16(record, HOLDER_INDEX));
        *x = rd16(game, at);
        *y = rd16(game, (uint16_t)(at + 2));
        break;
    case HOLDER_HERO:
        at = (uint16_t)(ARMY_SIZE * rd16(record, HOLDER_INDEX));
        *x = rd16(armies, at);
        *y = rd16(armies, (uint16_t)(at + 2));
        break;
    default:
        break;
    }
    return 1;
}

/* Kind first, then strength, both signed bytes. */
static int comes_before(const uint8_t *game, int16_t a, int16_t b)
{
    const uint8_t *first = game + item_at(a), *second = game + item_at(b);
    if ((int8_t)first[KIND] != (int8_t)second[KIND])
        return (int8_t)first[KIND] < (int8_t)second[KIND];
    return (int8_t)first[STRENGTH] < (int8_t)second[STRENGTH];
}

/* The line text of an item kind; any other kind keeps the line before's. */
static int16_t line_text(int8_t kind, int16_t line)
{
    switch (kind) {
    case 1: return 1;
    case 2: return 2;
    case 5: return 3;
    case 6: return 4;
    case 7: return 5;
    default: return line;
    }
}

/* 2.2.4 8f1a:0e0e: the title strings, then the fourteen items sorted by kind and strength (an insertion sort):
   each one's name, and its line formatted with its strength, or with the text at ds:0x8d8a for line 3. */
void w2d_drawItemsReportDialog(const uint8_t *game, const int16_t *strings, uint8_t *text)
{
    int16_t order[LISTED], count = 0, line = 0;
    for (int16_t item = FIRST_ITEM; item < FIRST_ITEM + LISTED; ++item)
        order[count++] = item;
    for (int16_t i = 1; i < count; ++i) {
        for (int16_t j = i; j > 0 && comes_before(game, order[j], order[j - 1]); --j) {
            const int16_t swap = order[j];
            order[j] = order[j - 1];
            order[j - 1] = swap;
        }
    }
    W2D_CALL(w2d_l18d_setStrv)(1, W2D_CALL(w2d_l18d_stringText)(*strings, TITLE_GROUP, 0));
    W2D_CALL(w2d_l18d_setStrv)(2, W2D_CALL(w2d_l18d_stringText)(*strings, LINE_GROUP, 0));
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *record = game + item_at(order[i]);
        W2D_CALL(w2d_l18d_setStrv)((int16_t)(2 * i + 3), FAR(GAME_SEGMENT, item_at(order[i])));
        line = line_text((int8_t)record[KIND], line);
        const uint32_t format = W2D_CALL(w2d_l18d_stringText)(*strings, LINE_GROUP, line);
        /* sprintf's one argument: a far pointer for line 3, else the strength as a word. */
        if (line == 3)
            W2D_CALL(w2d_l18d_format)(text, format, DATA(STANDARD_TEXT));
        else
            W2D_CALL(w2d_l18d_format)(text, format, (uint16_t)(int8_t)record[STRENGTH]);
        W2D_CALL(w2d_l18d_setStrv)((int16_t)(2 * i + 4), DATA(TEXT));
    }
}

/* 2.2.4 8f1a:0dd7. */
void w2d_openItemsReportDialog(const uint8_t *game, const int16_t *strings, uint8_t *text)
{
    W2D_CALL(w2d_l18d_openDialog)(DIALOG, HANDLER(0x70), HANDLER(0x75), HANDLER(0x61), HANDLER(0x66), HANDLER(0x6b));
    w2d_drawItemsReportDialog(game, strings, text);
    W2D_CALL(w2d_l18d_notifyView)();
}

/* 2.2.4 8f1a:10c6: okay closes the report and redraws the main screen. */
void w2d_closeItemsReportDialog(void)
{
    W2D_CALL(w2d_l18d_closeDialog)();
    W2D_CALL(w2d_l18d_redrawMain)(0, 0, 0);
}

/* 2.2.4 8f1a:10de: the help pages about items. */
void w2d_showItemsReportHelp(const int16_t *help_strings)
{
    W2D_CALL(w2d_l18d_tutorial)(HELP_TOPIC, W2D_CALL(w2d_l18d_stringText)(*help_strings, HELP_GROUP, 0));
    W2D_CALL(w2d_l18d_notifyView)();
}

/* 2.2.4 8f1a:1104. */
void w2d_itemsReportLegal(void)
{
    W2D_CALL(w2d_l18d_setButton)(BUTTON_HELP, BUTTON_UP);
    W2D_CALL(w2d_l18d_setButton)(BUTTON_OKAY, BUTTON_UP);
    W2D_CALL(w2d_l18d_refresh)();
}

/* 2.2.4 8f1a:1126: the capture key, okay and help. */
int16_t w2d_itemsReportEvent(const int16_t *event, const int16_t *help_strings)
{
    switch (event[EVENT_TYPE]) {
    case EVENT_KEY:
        if (event[EVENT_MESSAGE] == KEY_CAPTURE)
            W2D_CALL(w2d_l18d_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (event[EVENT_MESSAGE] == BUTTON_OKAY)
            w2d_closeItemsReportDialog();
        else if (event[EVENT_MESSAGE] == BUTTON_HELP)
            w2d_showItemsReportHelp(help_strings);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 8f1a:1173. */
void w2d_itemsReportCursor(void)
{
    W2D_CALL(w2d_l18d_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 8f1a:1180: the shadow once opened, a view notice on phase 16 (a 16-entry jump table at 8f1a:11ac). */
void w2d_itemsReportPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l18d_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l18d_notifyView)();
}

/* 2.2.4 8f1a:11cc: the draw handler is empty. */
void w2d_itemsReportDraw(void)
{
}
