#include "dlane22_a.h"

/* The network chat log of Deluxe 2.2.4 (overlay segment 970d, dialog 0x2c; W3 0.10b War3/Chat.cpp). The log sits
   at +0x3200 in the report table's EMS block: a count (at most nine lines), the senders' banner numbers, the turns,
   100-byte texts and one send flag per side. Every access first maps the block (31de:0716). */

#define DS(offset) (0x45730000u | (uint16_t)(offset))

enum { LINES = 9, SIDES = 8, TEXT_SIZE = 100 };
enum { COUNT = 0, SENDER = 2, TURN = 0x14, TEXT = 0x26, SEND = 0x3aa, LOG_OFFSET = 0x3200 };
enum { EMPTY_TEXT = 0x207a, TURN_FORMAT = 0x207b };
enum { BANNER_SIZE = 4, ROW_X = 0x1c0, ROW_Y = 0x13, ROW_HEIGHT = 0x24, BOX_LEFT = 0x1bb, BOX_RIGHT = 0x1de };
enum { BOX_TOP = 0x10, BOX_BOTTOM = 0x2f, SEND_ON = 0x37, SEND_OFF = 1 };
enum { LINE_X = 0x1c, LINE_Y = 0x1b, LINE_HEIGHT = 0x1c, LINE_STRV = 1, TURN_STRV = 10 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

static uint16_t text_at(int16_t line)
{
    return (uint16_t)(TEXT + TEXT_SIZE * line);
}

/* 2.2.4 970d:04b0: drops the oldest line; lines 1..8 move down one. */
void w2d_scrollChatLog(const int16_t *handle, uint8_t *chat)
{
    W2D_CALL(w2d_l22_a_lock)(*handle);
    for (int16_t line = 0; line < SIDES; ++line) {
        wr16(chat, (uint16_t)(SENDER + 2 * line), rd16(chat, (uint16_t)(SENDER + 2 * (line + 1))));
        wr16(chat, (uint16_t)(TURN + 2 * line), rd16(chat, (uint16_t)(TURN + 2 * (line + 1))));
        W2D_CALL(w2d_l22_a_copyText)(chat + text_at(line), chat + text_at((int16_t)(line + 1)));
    }
}

/* 2.2.4 970d:0534: makes the log once, in the report table's block. cell is the far pointer ds:0x2070; chat is the
   block it comes to point at. Answers 0 when there is no report table. */
int16_t w2d_initChat(uint8_t *cell, int16_t *handle, int16_t *ready, uint8_t *chat)
{
    if (*ready)
        return 1;
    const uint32_t table = W2D_CALL(w2d_l22_a_frptTable)();
    *handle = W2D_CALL(w2d_l22_a_frptHandle)();
    const uint16_t offset = (uint16_t)(table + LOG_OFFSET);
    const uint16_t segment = (uint16_t)(table >> 16);
    wr16(cell, 0, (int16_t)offset);
    wr16(cell, 2, (int16_t)segment);
    if (!offset && !segment)
        return 0;
    W2D_CALL(w2d_l22_a_lock)(*handle);
    wr16(chat, COUNT, 0);
    for (int16_t line = LINES; line-- != 0;) {
        wr16(chat, (uint16_t)(TURN + 2 * line), 0);
        wr16(chat, (uint16_t)(SENDER + 2 * line), 0);
        W2D_CALL(w2d_l22_a_clearText)(chat + text_at(line), DS(EMPTY_TEXT));
    }
    for (int16_t side = 0; side < SIDES; ++side)
        chat[SEND + side] = 0;
    for (int16_t side = 0; W2D_CALL(w2d_l22_a_playerNumber)() > side; ++side)
        chat[SEND + side] = 1;
    *ready = 1;
    return 1;
}

/* One row of the dialog's side list: the banner and the send box, lit when the side's flag is set. */
static void draw_side(int16_t banner, int16_t row, const int16_t *handle, const uint8_t *chat)
{
    W2D_CALL(w2d_l22_a_banner)(banner, BANNER_SIZE, 0, ROW_X, (int16_t)(ROW_Y + ROW_HEIGHT * row));
    W2D_CALL(w2d_l22_a_lock)(*handle);
    W2D_CALL(w2d_l22_a_setColor)(chat[SEND + row] ? SEND_ON : SEND_OFF);
    W2D_CALL(w2d_l22_a_rect)(BOX_LEFT, (int16_t)(BOX_TOP + ROW_HEIGHT * row), BOX_RIGHT,
        (int16_t)(BOX_BOTTOM + ROW_HEIGHT * row));
}

/* 2.2.4 970d:0612: the side list (network players, or the human sides offline), then each line of the log. */
void w2d_drawChat(const uint8_t *offline, const int16_t *handle, const uint8_t *chat, const int16_t *levels)
{
    if (!*offline) {
        for (int16_t player = 0; W2D_CALL(w2d_l22_a_playerNumber)() > player; ++player)
            draw_side((int16_t)(-2 - player), player, handle, chat);
    } else {
        for (int16_t side = 0; side < SIDES; ++side) {
            if (!levels[side])
                draw_side(side, side, handle, chat);
        }
    }
    W2D_CALL(w2d_l22_a_lock)(*handle);
    const int16_t count = rd16(chat, COUNT);
    for (int16_t line = 0; line < count; ++line) {
        W2D_CALL(w2d_l22_a_lock)(*handle);
        W2D_CALL(w2d_l22_a_setStrvf)((int16_t)(TURN_STRV + line), DS(TURN_FORMAT),
            rd16(chat, (uint16_t)(TURN + 2 * line)));
        W2D_CALL(w2d_l22_a_setStrP)((int16_t)(LINE_STRV + line), chat + text_at(line));
        W2D_CALL(w2d_l22_a_banner)(rd16(chat, (uint16_t)(SENDER + 2 * line)), BANNER_SIZE, 0, LINE_X,
            (int16_t)(LINE_Y + LINE_HEIGHT * line));
    }
    W2D_CALL(w2d_l22_a_refresh)();
}
