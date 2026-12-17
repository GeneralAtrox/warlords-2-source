#include "dlane24.h"

/* The shadow a dialog throws on the screen in Deluxe 2.2.4 (segment b15b). */

enum { RECORD_W = 6, RECORD_H = 8, RECORD_PICTURES = 0xc, RECORD_SHAPED = 0x19, INFO_H = 0x1a };
enum { RESOURCE_DIALOG = 6, DEPTH = 8, SPEED_PLAIN = 0x546, SPEED_SHAPED = 0xa28 };

/* The part of row y where the shadow of a dialog with a ragged edge can show: the left end, and the right end in
   *right. Only the rows above the last eight have one. */
static int16_t shadow_from(int16_t dialog, int16_t y, int16_t *right)
{
    const int16_t width = *right;
    switch (dialog) {
    case 0x1e: return (int16_t)(y <= 0x36 ? 0xea : 0);
    case 0x1f: return (int16_t)(y <= 0x32 ? 0xe0 : 0);
    case 0x20:
        if (y < 0x23) {
            *right = 0xc8;
            return 0xaa;
        }
        return (int16_t)(y < 0x2a ? width : y < 0x5a ? 0xc8 : 0);
    case 0x25:
        if (y > 0x25)
            *right = 0x12c;
        return (int16_t)(y > 0x50 && y < 0x5a ? 0x109 : y < 0x12c ? 0x118 : 0);
    default: return 0;
    }
}

/* 2.2.4 b15b:0000: darkens the screen eight pixels right of and below a dialog, when shadows are on and the machine
   is fast enough. A plain dialog has two dark bars. A shaped one, made of pictures one below the other, darkens the
   screen eight right of and below each of its pixels where it has none itself; darker gives the colour. record is
   the dialog's resource, info a picture's record. */
void w2d_xDropShadow(int16_t dialog, const uint8_t *shadows, const int16_t *left, const int16_t *top, const int8_t *darker,
    uint8_t *record, uint8_t *info)
{
    if (*shadows == 0)
        return;
    const int16_t speed = W2D_CALL(w2d_l24_speedOf)();
    if (speed < SPEED_PLAIN || W2D_CALL(w2d_l24_dialogRecord)(RESOURCE_DIALOG, dialog, record) == 0)
        return;
    const int16_t w = l24_rd16(record, RECORD_W), h = l24_rd16(record, RECORD_H);
    if (record[RECORD_SHAPED] == 0) {
        W2D_CALL(w2d_l24_shade)(w, DEPTH, (int16_t)(w + DEPTH - 1), (int16_t)(h + DEPTH - 1));
        W2D_CALL(w2d_l24_shade)(DEPTH, h, (int16_t)(w - 1), (int16_t)(h + DEPTH - 1));
        return;
    }
    if (speed < SPEED_SHAPED)
        return;
    W2D_CALL(w2d_l24_hideMouse)();
    const uint8_t *here = record + RECORD_PICTURES, *below = record + RECORD_PICTURES;
    int16_t here_top = 0, below_top = 0;
    W2D_CALL(w2d_l24_pictureInfo)(l24_rd16(here, 0), info);
    int16_t here_h = l24_rd16(info, INFO_H);
    W2D_CALL(w2d_l24_pictureInfo)(l24_rd16(below, 0), info);
    int16_t below_h = l24_rd16(info, INFO_H);
    for (int16_t y = 0; y < h; ++y) {
        if (y >= here_h) {
            here_top = (int16_t)(here_top + here_h);
            here += 2;
            W2D_CALL(w2d_l24_pictureInfo)(l24_rd16(here, 0), info);
            here_h = (int16_t)(here_h + l24_rd16(info, INFO_H));
        }
        if (y + DEPTH >= below_h) {
            below_top = (int16_t)(below_top + below_h);
            below += 2;
            W2D_CALL(w2d_l24_pictureInfo)(l24_rd16(below, 0), info);
            below_h = (int16_t)(below_h + l24_rd16(info, INFO_H));
        }
        int16_t right = w;
        for (int16_t x = y + DEPTH >= h ? 0 : shadow_from(dialog, y, &right); x < right; ++x) {
            const int edge = x >= w - DEPTH || y >= h - DEPTH;
            if (!W2D_CALL(w2d_l24_hasPixel)(l24_rd16(here, 0), x, (int16_t)(y - here_top)))
                continue;
            if (!edge && W2D_CALL(w2d_l24_hasPixel)(l24_rd16(below, 0), (int16_t)(x + DEPTH), (int16_t)(y - below_top + DEPTH)))
                continue;
            const int16_t sx = (int16_t)(*left + x + DEPTH), sy = (int16_t)(*top + y + DEPTH);
            const int16_t color = W2D_CALL(w2d_l24_screenPixel)(sx, sy);
            W2D_CALL(w2d_l24_setInk)(darker[color]);
            W2D_CALL(w2d_l24_putPixel)(sx, sy);
        }
    }
    W2D_CALL(w2d_l24_showMouse)();
}
