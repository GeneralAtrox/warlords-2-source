#include "dlane23_b.h"

#include <string.h>

/* The main screen's message box and the side progress bar under it (Deluxe 2.2.4, segment 91a2). Both draw only
   when no dialog is open (ds:0x37e2 zero) and the box is shown (ds:0x1e22). box is the block from ds:0x1e22: the
   shown byte, then the box's left (0x1e23), right (0x1e27), text x (0x1e2b) and text y (0x1e2d). */

enum { BOX_SHOWN = 0, BOX_LEFT = 1, BOX_RIGHT = 5, BOX_TEXT_X = 9, BOX_TEXT_Y = 11 };
enum { SIDE_COLOURS = 0xa0, LAST_MESSAGE = 0x8bdf, BAR_ROW = 0x13, BAR_STEP = 5, BAR_PIXELS = 16 };

static int box_visible(const int16_t *dialogs, uint8_t shown)
{
    return *dialogs == 0 && shown;
}

/* 2.2.4 91a2:2422: shows a message in a side's colour (byte ds:0x96 indexed by the side's colour word), waits
   when wait > 0, and keeps the text as the last message (ds:0x8bdf) in every case. */
void w2d_showSideMessage(const uint8_t *text, int16_t wait, int16_t side, const int16_t *dialogs,
    const uint8_t *box, const uint8_t *game, const uint8_t *colours, uint8_t *last)
{
    if (box_visible(dialogs, box[BOX_SHOWN])) {
        const int16_t top = l23b_rd16(box, BOX_TEXT_Y);
        W2D_CALL(w2d_l23_b_restoreRect)(l23b_rd16(box, BOX_LEFT), (int16_t)(top - 1), l23b_rd16(box, BOX_RIGHT),
            (int16_t)(top + 20));
        const uint16_t colour = (uint16_t)l23b_rd16(game, SIDE_COLOURS + 2u * (uint16_t)side);
        W2D_CALL(w2d_l23_b_drawText)(3, l23b_rd16(box, BOX_TEXT_X), top, text, (int8_t)colours[colour], 0x23,
            0x28, 0x20, 1);
        if (wait > 0)
            W2D_CALL(w2d_l23_b_wait)(wait);
    }
    strcpy((char *)last, (const char *)text);
}

/* 2.2.4 91a2:24a8: draws the empty progress bar and records it (ds:0x1e4b), or records that it is not drawn. */
void w2d_drawProgressFrame(const int16_t *dialogs, const uint8_t *shown, uint8_t *framed)
{
    if (!box_visible(dialogs, *shown)) {
        *framed = 0;
        return;
    }
    W2D_CALL(w2d_l23_b_restoreRect)(0x24, 0x1ba, 0x164, 0x1d0);
    W2D_CALL(w2d_l23_b_transScr)(0xcc, 0, 0x5d, 0x140, 0x12, 0x20, 0x1bc);
    *framed = 1;
}

/* 2.2.4 91a2:24f3: fills the side to move's progress bar, 16 pixels per 5%; first redraws the last message and the
   frame when the frame is not drawn. */
void w2d_drawSideProgress(int16_t percent, const int16_t *dialogs, const uint8_t *shown, const uint8_t *framed,
    const uint8_t *game)
{
    if (!box_visible(dialogs, *shown))
        return;
    const int16_t steps = (int16_t)(percent / BAR_STEP);
    const int16_t side = l23b_rd16(game, L23B_SIDE);
    const int16_t row = (int16_t)(side * BAR_ROW);
    if (!*framed) {
        W2D_CALL(w2d_l23_b_sideMessage)(L23B_DATA(LAST_MESSAGE), 0, side);
        W2D_CALL(w2d_l23_b_progressFrame)();
    }
    W2D_CALL(w2d_l23_b_transScr)(0x78, 0, row, (int16_t)(steps * BAR_PIXELS), 0x12, 0x20, 0x1bc);
}
