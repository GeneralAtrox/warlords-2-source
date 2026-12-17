#include "dlane8_ui.h"

void w2d_xDrawRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l8_overlap)(x, y, right, bottom);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    right = (int16_t)(right + origin[0]);
    bottom = (int16_t)(bottom + origin[1]);
    if (hide) W2D_CALL(w2d_l8_hide)();
    W2D_CALL(w2d_l8_box)(x, right, y, bottom);
    if (hide) W2D_CALL(w2d_l8_show)();
}

void w2d_xFillRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l8_overlap)(x, y, right, bottom);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    right = (int16_t)(right + origin[0]);
    bottom = (int16_t)(bottom + origin[1]);
    if (hide) W2D_CALL(w2d_l8_hide)();
    W2D_CALL(w2d_l8_fill)(x, right, y, bottom);
    if (hide) W2D_CALL(w2d_l8_show)();
}

void w2d_xFillRectBM(int16_t id, int16_t x, int16_t y, int16_t right, int16_t bottom, uint32_t *pixels, int16_t *stride, int16_t *handle)
{
    if (!W2D_CALL(w2d_l8_load)(id)) {
        W2D_CALL(w2d_l8_lock)(*handle);
        W2D_CALL(w2d_l8_fillBuffer)(*pixels, x, y, right, bottom, *stride);
    }
}

void w2d_fillPixelBuffer(uint8_t *pixels, int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t stride)
{
    int16_t width = (int16_t)(right - x + 1);
    int16_t height = (int16_t)(bottom - y + 1);
    uint16_t pos = (uint16_t)(y * stride + x);
    uint8_t color = (uint8_t)W2D_CALL(w2d_l8_ink)();
    int row, col;
    for (row = 0; row < height; ++row) {
        for (col = 0; col < width; ++col) pixels[pos++] = color;
        pos = (uint16_t)(pos + stride - width);
    }
}

void w2d_xShadowRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t light, int16_t dark)
{
    int16_t old = W2D_CALL(w2d_l8_ink)();
    int16_t hide = W2D_CALL(w2d_l8_overlap)(x, y, right, bottom);
    if (hide) W2D_CALL(w2d_l8_hide)();
    W2D_CALL(w2d_l8_color)(light);
    W2D_CALL(w2d_l8_line)(x, y, x, bottom);
    W2D_CALL(w2d_l8_line)(x, y, right, y);
    W2D_CALL(w2d_l8_color)(dark);
    W2D_CALL(w2d_l8_line)(right, bottom, x, bottom);
    W2D_CALL(w2d_l8_line)(right, bottom, right, y);
    if (hide) W2D_CALL(w2d_l8_show)();
    W2D_CALL(w2d_l8_color)(old);
}

void w2d_shadeRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *origin, int8_t *shade)
{
    int16_t col, row;
    int16_t hide = W2D_CALL(w2d_l8_overlap)(x, y, right, bottom);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    right = (int16_t)(right + origin[0]);
    bottom = (int16_t)(bottom + origin[1]);
    if (hide) W2D_CALL(w2d_l8_hide)();
    for (row = y; row <= bottom; ++row) {
        for (col = x; col <= right; ++col) {
            int16_t index = W2D_CALL(w2d_l8_readPixel)(col, row);
            W2D_CALL(w2d_l8_fgColor)(shade[index]);
            W2D_CALL(w2d_l8_pixel)(col, row);
        }
    }
    if (hide) W2D_CALL(w2d_l8_show)();
}
