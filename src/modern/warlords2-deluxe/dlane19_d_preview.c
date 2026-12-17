#include "dlane19_d.h"

/* The destination preview of a human army move in Deluxe 2.2.4 (segment 9789): flag byte ds:0x207e, the previewed
   square y at ds:0x8d06 and x at ds:0x8d08. */

static uint16_t rd16(const uint8_t *block, int at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

/* 2.2.4 9789:0d5a: tells the route controller the preview ended, with its square, if one is active. */
void w2d_pathPreviewSendEnd(const uint8_t *active, const uint8_t *square)
{
    if (active[0])
        W2D_CALL(w2d_l19_d_sendEndPath)((int16_t)rd16(square, 2), (int16_t)rd16(square, 0));
}

/* 2.2.4 9789:0d76: the controller's move (w2d_ccMove, 1762:2157). */
void w2d_pathPreviewMove(void)
{
    W2D_CALL(w2d_l19_d_ccMove)();
}
