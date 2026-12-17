#include "dlane23_g.h"

/* The pillage/sack report of Deluxe 2.2.4 (segment a929, dialog 0xb; STRING.TEX groups 0x45-0x49; W3 0.10b
   War3/Sack.cpp openSack and draw_sack). The loss record ds:0x8db8 holds the gold of each lost type, the total,
   the units left, the count of lost types and the types; the dialog runs its own event pump and closes. */

#define HANDLER(offset) L23G_FAR(0x44c4, offset)

enum { DIALOG = 0xb, TITLE = 0x45, CITY_LINE = 0x46, GOLD_LINE = 0x47, LOST_LINE = 0x48, LEFT_LINE = 0x49 };
enum { LOSS_GOLD = 0, LOSS_TOTAL = 6, LOSS_LEFT = 8, LOSS_COUNT = 10, LOSS_TYPES = 12, SLOTS = 3 };
enum { CITY_NAME = 0x1581, CITY_SIZE = 0x41, RECORD_NAME = 2, GOLD_FORMAT = 0x283c, NO_ARMY = -1 };
enum { FRAME_X = 0x27, FRAME_Y = 0xc5, FRAME_STEP = 0x1e, NAME_STRV = 6, GOLD_STRV = 7 };
enum { EVENT_PRESS = 0xb, EVENT_HOLD = 0xd };

static uint32_t sack_text(const int16_t *strings, int16_t group, int16_t line)
{
    return W2D_CALL(w2d_l23_g_stringText)(*strings, group, line);
}

static void draw_frame(int16_t type, const int16_t *side, int16_t slot)
{
    W2D_CALL(w2d_l23_g_drawArmy)(type, *side, 0, FRAME_X, (int16_t)(FRAME_Y + FRAME_STEP * slot), 0, 0, 0, 0, 1,
        0, 0);
}

/* A numbered line: line 0 of the group for exactly one, line 1 otherwise. */
static void count_line(const int16_t *strings, uint8_t *text, int16_t strv, int16_t group, int16_t count)
{
    W2D_CALL(w2d_l23_g_format)(text, sack_text(strings, group, count != 1), count);
    W2D_CALL(w2d_l23_g_setStrP)(strv, text);
}

/* 2.2.4 a929:0000: shows what pillaging (type 0) or sacking (type 1) a city cost: the city, the gold, the units
   lost and left, and each lost type's picture, name and gold; record and text are the frame's buffers. */
void w2d_openSack(int16_t type, const int16_t *strings, const int16_t *city, const uint8_t *loss,
    const int16_t *side, uint8_t *record, uint8_t *text)
{
    W2D_CALL(w2d_l23_g_openDialog)(DIALOG, HANDLER(0x34), HANDLER(0x39), HANDLER(0x25), HANDLER(0x2a),
        HANDLER(0x2f));
    W2D_CALL(w2d_l23_g_setStrv)(1, sack_text(strings, TITLE, type));
    W2D_CALL(w2d_l23_g_format)(text, sack_text(strings, CITY_LINE, type), (int16_t)(CITY_NAME + CITY_SIZE * *city));
    W2D_CALL(w2d_l23_g_setStrP)(2, text);
    W2D_CALL(w2d_l23_g_format)(text, sack_text(strings, GOLD_LINE, 0), l23g_rd16(loss, LOSS_TOTAL));
    W2D_CALL(w2d_l23_g_setStrP)(3, text);
    count_line(strings, text, 4, LOST_LINE, l23g_rd16(loss, LOSS_COUNT));
    count_line(strings, text, 5, LEFT_LINE, l23g_rd16(loss, LOSS_LEFT));
    int16_t slot = 0;
    for (; slot < l23g_rd16(loss, LOSS_COUNT); ++slot) {
        const int16_t army = l23g_rd16(loss, LOSS_TYPES + 2 * slot);
        draw_frame(army, side, slot);
        W2D_CALL(w2d_l23_g_copyRecord)(army, record);
        W2D_CALL(w2d_l23_g_setStrP)((int16_t)(NAME_STRV + 2 * slot), record + RECORD_NAME);
        W2D_CALL(w2d_l23_g_format)(text, L23G_DATA(GOLD_FORMAT), l23g_rd16(loss, LOSS_GOLD + 2 * slot));
        W2D_CALL(w2d_l23_g_setStrP)((int16_t)(GOLD_STRV + 2 * slot), text);
    }
    for (; slot < SLOTS; ++slot)
        draw_frame(NO_ARMY, side, slot);
    W2D_CALL(w2d_l23_g_notifyView)();
    W2D_CALL(w2d_l23_g_eventPump)();
    W2D_CALL(w2d_l23_g_closeDialog)();
    W2D_CALL(w2d_l23_g_heroQuest)(1, 0, l23g_rd16(loss, LOSS_TOTAL), 0, 0);
}

/* 2.2.4 a929:0235: area 1 on, a refresh. */
void w2d_sackLegal(void)
{
    W2D_CALL(w2d_l23_g_enableArea)(1);
    W2D_CALL(w2d_l23_g_refresh)();
}

/* 2.2.4 a929:0247: 1 closes the report: any key but the capture key, or a press, release or hold. */
int16_t w2d_sackEvent(const int16_t *event)
{
    const int16_t message = event[1];
    const int16_t type = event[0];
    if (type == L23G_EVENT_KEY) {
        if (message != L23G_KEY_CAPTURE)
            return 1;
        W2D_CALL(w2d_l23_g_capture)();
        return 0;
    }
    return type >= EVENT_PRESS && type <= EVENT_HOLD;
}

/* 2.2.4 a929:0297: the pointer. */
void w2d_sackCursor(void)
{
    W2D_CALL(w2d_l23_g_setCursor)(L23G_CURSOR_POINTER);
}

/* 2.2.4 a929:02a4: the dialog's shadow once opened, a view notice when on top again. */
void w2d_sackPrePost(int16_t phase)
{
    if (phase == L23G_PHASE_OPENED)
        W2D_CALL(w2d_l23_g_dropShadow)(DIALOG);
    else if (phase == L23G_PHASE_ON_TOP)
        W2D_CALL(w2d_l23_g_notifyView)();
}

/* 2.2.4 a929:02f0: the draw handler does nothing. */
void w2d_sackDraw(void)
{
}
