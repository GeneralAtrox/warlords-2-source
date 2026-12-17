#include "dlane2.h"
#include <string.h>

/* Only the low word of a DOS far address participates in pixel arithmetic. */
static int16_t pitch(const uint8_t *pic)
{
    int16_t value;
    memcpy(&value, pic + 24, sizeof value);
    return value;
}

static uint32_t pixels(const uint8_t *pic)
{
    uint32_t address;
    memcpy(&address, pic + 34, sizeof address);
    return address;
}

static uint32_t pixelAt(const uint8_t *pic, int16_t x, int16_t y)
{
    uint32_t base = pixels(pic);
    return (base & 0xffff0000UL) | (uint16_t)((uint16_t)base + x + y * pitch(pic));
}

int16_t w2d_xBlitScr(int16_t id, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dx, int16_t dy, const uint8_t *pic)
{
    int16_t hit, error = W2D_CALL(w2d_l2_loadPic)(id);
    if (error)
        return error;
    W2D_CALL(w2d_l2_move)(dx, dy);
    hit = W2D_CALL(w2d_l2_intersects)(dx, dy, (int16_t)(dx + w - 1), (int16_t)(dy + h - 1));
    if (hit)
        W2D_CALL(w2d_l2_hide)();
    W2D_CALL(w2d_l2_put)(pixelAt(pic, sx, sy), w, h, (int16_t)(pitch(pic) - w));
    if (hit)
        W2D_CALL(w2d_l2_show)();
    return 0;
}

int16_t w2d_xTransScr(int16_t id, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dx, int16_t dy, const uint8_t *pic)
{
    int16_t hit, error = W2D_CALL(w2d_l2_loadPic)(id);
    if (error)
        return error;
    W2D_CALL(w2d_l2_move)(dx, dy);
    hit = W2D_CALL(w2d_l2_intersects)(dx, dy, (int16_t)(dx + w - 1), (int16_t)(dy + h - 1));
    if (hit)
        W2D_CALL(w2d_l2_hide)();
    W2D_CALL(w2d_l2_trans)(pixelAt(pic, sx, sy), w, h, (int16_t)(pitch(pic) - w));
    if (hit)
        W2D_CALL(w2d_l2_show)();
    return 0;
}

int16_t w2d_xBlitFromScr(int16_t id, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dx, int16_t dy, const uint8_t *pic)
{
    int16_t hit, error = W2D_CALL(w2d_l2_loadPic)(id);
    if (error)
        return error;
    W2D_CALL(w2d_l2_move)(sx, sy);
    hit = W2D_CALL(w2d_l2_intersects)(sx, sy, (int16_t)(sx + w - 1), (int16_t)(sy + h - 1));
    if (hit)
        W2D_CALL(w2d_l2_hide)();
    W2D_CALL(w2d_l2_get)(pixelAt(pic, dx, dy), w, h, (int16_t)(pitch(pic) - w));
    if (hit)
        W2D_CALL(w2d_l2_show)();
    return 0;
}

int16_t w2d_copyBmapRect(uint32_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, uint32_t dst, int16_t dx, int16_t dy, int16_t sp, int16_t dp)
{
    W2D_CALL(w2d_l2_blitMM)(src, sx, sy, w, h, dst, dx, dy, sp, dp,
                   (int16_t)(sp - w), (int16_t)(dp - w));
    return 0;
}

int16_t w2d_copyBmapMaskedDestination(uint32_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, uint32_t dst, int16_t dx, int16_t dy, int16_t sp, int16_t dp)
{
    W2D_CALL(w2d_l2_backMM)(src, sx, sy, w, h, dst, dx, dy, sp, dp,
                   (int16_t)(sp - w), (int16_t)(dp - w));
    return 0;
}

int16_t w2d_transBmapRect(uint32_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, uint32_t dst, int16_t dx, int16_t dy, int16_t sp, int16_t dp)
{
    W2D_CALL(w2d_l2_transMM)(src, sx, sy, w, h, dst, dx, dy, sp, dp,
                   (int16_t)(sp - w), (int16_t)(dp - w));
    return 0;
}

void w2d_xClearBmap(int16_t id)
{
    W2D_CALL(w2d_l2_fillBmap)(id, 0);
}

static uint16_t handle(const uint8_t *pic)
{
    uint16_t value;
    memcpy(&value, pic + 30, sizeof value);
    return value;
}

void w2d_fillBmap(int16_t id, int16_t color, const uint8_t *pic)
{
    int16_t height;
    if (!W2D_CALL(w2d_l2_loadPic)(id)) {
        memcpy(&height, pic + 26, sizeof height);
        W2D_CALL(w2d_l2_map)(handle(pic));
        W2D_CALL(w2d_l2_fill)(pixels(pic), color, (uint16_t)(pitch(pic) * height));
    }
}

uint8_t w2d_getBmapInfo(int16_t id, uint8_t *out, const uint8_t *pic)
{
    if (W2D_CALL(w2d_l2_loadPic)(id))
        return 0;
    memcpy(out, pic, 38);
    return 1;
}

int16_t w2d_xBlit(int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dst, int16_t dx, int16_t dy, const uint8_t *pic)
{
    uint8_t source[38];
    int16_t error = W2D_CALL(w2d_l2_selectPic)(src);
    if (error)
        return error;
    memcpy(source, pic, sizeof source);
    error = W2D_CALL(w2d_l2_selectPic)(dst);
    if (error)
        return error;
    if (!source[28] && !pic[28]) {
        /* Two EMS surfaces cannot share the same page frame. */
        uint32_t temp = W2D_CALL(w2d_l2_allocateTemp)((uint32_t)(int16_t)(w * h));
        if (!temp)
            return 14;
        W2D_CALL(w2d_l2_map)(handle(source));
        W2D_CALL(w2d_l2_blitMM)(pixels(source), sx, sy, w, h, temp, 0, 0,
                     pitch(source), w, (int16_t)(pitch(source) - w), 0);
        W2D_CALL(w2d_l2_map)(handle(pic));
        W2D_CALL(w2d_l2_blitMM)(temp, 0, 0, w, h, pixels(pic), dx, dy,
                     w, pitch(pic), 0, (int16_t)(pitch(pic) - w));
        W2D_CALL(w2d_l2_freeTemp)(temp);
    } else {
        W2D_CALL(w2d_l2_map)(handle(source));
        W2D_CALL(w2d_l2_map)(handle(pic));
        W2D_CALL(w2d_l2_blitMM)(pixels(source), sx, sy, w, h, pixels(pic), dx, dy,
                     pitch(source), pitch(pic), (int16_t)(pitch(source) - w),
                     (int16_t)(pitch(pic) - w));
    }
    return 0;
}

int16_t w2d_xTrans(int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dst, int16_t dx, int16_t dy, const uint8_t *pic)
{
    uint8_t source[38];
    int16_t error = W2D_CALL(w2d_l2_selectPic)(src);
    if (error)
        return error;
    memcpy(source, pic, sizeof source);
    error = W2D_CALL(w2d_l2_selectPic)(dst);
    if (error)
        return error;
    if (!source[28] && !pic[28]) {
        /* Two EMS surfaces cannot share the same page frame. */
        uint32_t temp = W2D_CALL(w2d_l2_allocateTemp)((uint32_t)(int16_t)(w * h));
        if (!temp)
            return 14;
        W2D_CALL(w2d_l2_map)(handle(source));
        W2D_CALL(w2d_l2_blitMM)(pixels(source), sx, sy, w, h, temp, 0, 0,
                     pitch(source), w, (int16_t)(pitch(source) - w), 0);
        W2D_CALL(w2d_l2_map)(handle(pic));
        W2D_CALL(w2d_l2_transMM)(temp, 0, 0, w, h, pixels(pic), dx, dy,
                     w, pitch(pic), 0, (int16_t)(pitch(pic) - w));
        W2D_CALL(w2d_l2_freeTemp)(temp);
    } else {
        W2D_CALL(w2d_l2_map)(handle(source));
        W2D_CALL(w2d_l2_map)(handle(pic));
        W2D_CALL(w2d_l2_transMM)(pixels(source), sx, sy, w, h, pixels(pic), dx, dy,
                     pitch(source), pitch(pic), (int16_t)(pitch(source) - w),
                     (int16_t)(pitch(pic) - w));
    }
    return 0;
}
