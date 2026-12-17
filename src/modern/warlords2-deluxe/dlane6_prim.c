#include "dlane6_ui.h"

void w2d_movePen(int16_t x, int16_t y, int16_t *origin)
{
    W2D_CALL(w2d_l6_move)((int16_t)(x + origin[0]), (int16_t)(y + origin[1]));
}

int16_t w2d_xGetPixel(int16_t x, int16_t y, int16_t *origin)
{
    int16_t color;
    int16_t hide = W2D_CALL(w2d_l6_overlap)(x, y, x, y);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    if (hide) W2D_CALL(w2d_l6_hide)();
    color = W2D_CALL(w2d_l6_readPixel)(x, y);
    if (hide) W2D_CALL(w2d_l6_show)();
    return color;
}

void w2d_xSetPixel(int16_t x, int16_t y, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l6_overlap)(x, y, x, y);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_pixel)(x, y);
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_xLine(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l6_overlap)(x, y, right, bottom);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    right = (int16_t)(right + origin[0]);
    bottom = (int16_t)(bottom + origin[1]);
    W2D_CALL(w2d_l6_move)(x, y);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_draw)(right, bottom);
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_drawXorLine(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l6_overlap)(x, y, right, bottom);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    right = (int16_t)(right + origin[0]);
    bottom = (int16_t)(bottom + origin[1]);
    W2D_CALL(w2d_l6_move)(x, y);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_xorLine)(right, bottom);
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_horizontalLine(int16_t x, int16_t y, int16_t length, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l6_overlap)(x, y, (int16_t)(x + length), y);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    W2D_CALL(w2d_l6_move)(x, y);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_draw)((int16_t)(x + length - 1), y);
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_verticalLine(int16_t x, int16_t y, int16_t length, int16_t *origin)
{
    int16_t hide = W2D_CALL(w2d_l6_overlap)(x, y, x, (int16_t)(y + length - 1));
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    W2D_CALL(w2d_l6_move)(x, y);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_draw)(x, (int16_t)(y + length - 1));
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_drawRelativeLine(int16_t x, int16_t y)
{
    int16_t px = W2D_CALL(w2d_l6_getX)();
    int16_t py = W2D_CALL(w2d_l6_getY)();
    int16_t hide = W2D_CALL(w2d_l6_overlap)(px, py, (int16_t)(px + x), (int16_t)(py + y));
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_drawRel)(x, y);
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_drawRelativeXorLine(int16_t x, int16_t y)
{
    int16_t px = W2D_CALL(w2d_l6_getX)();
    int16_t py = W2D_CALL(w2d_l6_getY)();
    int16_t hide = W2D_CALL(w2d_l6_overlap)(px, py, (int16_t)(px + x), (int16_t)(py + y));
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_xorLineRel)(x, y);
    if (hide) W2D_CALL(w2d_l6_show)();
}

void w2d_drawLineTo(int16_t x, int16_t y, int16_t *origin)
{
    int16_t px = W2D_CALL(w2d_l6_getX)();
    int16_t py = W2D_CALL(w2d_l6_getY)();
    int16_t hide = W2D_CALL(w2d_l6_overlap)(px, py, x, y);
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_draw)(x, y);
    if (hide) W2D_CALL(w2d_l6_show)();
}

int16_t w2d_xGetPixelBM(int16_t id, int16_t x, int16_t y, int16_t *pitch, uint8_t *pixels)
{
    int16_t status = W2D_CALL(w2d_l6_bitmap)(id);
    if (status) return status;
    return (int8_t)pixels[(uint16_t)(y * *pitch + x)];
}

void w2d_xSetPixelBM(int16_t id, int16_t x, int16_t y, int16_t *pitch, uint8_t *pixels)
{
    if (W2D_CALL(w2d_l6_bitmap)(id) == 0)
        pixels[(uint16_t)(y * *pitch + x)] = (uint8_t)W2D_CALL(w2d_l6_ink)();
}

void w2d_xLineBM(int16_t id, int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *size)
{
    int16_t dx, dy, sx, sy, swap;
    int16_t error = 0;
    int i;
    if (W2D_CALL(w2d_l6_bitmap)(id)) return;
    if (x == right && y == bottom) {
        /* The DOS point case passes both x coordinates. */
        W2D_CALL(w2d_l6_dot)(id, x, right);
        return;
    }
    if (bottom < y) {
        swap = y; y = bottom; bottom = swap;
        swap = x; x = right; right = swap;
    }
    if (right < x) {
        swap = x; x = right; right = swap;
        swap = y; y = bottom; bottom = swap;
    }
    dx = (int16_t)(right - x);
    dy = (int16_t)(bottom - y);
    sx = (int16_t)((dx > 0) - (dx < 0));
    sy = (int16_t)((dy > 0) - (dy < 0));
    if (dx < 0) dx = (int16_t)-dx;
    if (dy < 0) dy = (int16_t)-dy;
    for (i = 0; i <= (dx < dy ? dy : dx); ++i) {
        error = (int16_t)(error + (dx < dy ? dx : dy));
        if (dx < dy) {
            if (error >= dy) { error = (int16_t)(error - dy); x += sx; }
        } else if (error >= dx) { error = (int16_t)(error - dx); y += sy; }
        if (x >= 0 && y >= 0 && x < size[0] && y < size[1])
            W2D_CALL(w2d_l6_dot)(id, x, y);
        if (dx < dy) y += sy;
        else x += sx;
    }
}

int16_t w2d_initGraphicsPrimitives(void)
{
    return 0;
}

void w2d_closeGraphicsPrimitives(void)
{
    return;
}

void w2d_drawXorLineTo(int16_t x, int16_t y, int16_t *origin, int16_t *prior)
{
    /* BP-4 and BP-6 are read before either pen query. */
    int16_t hide = W2D_CALL(w2d_l6_overlap)(prior[1], prior[0], x, y);
    (void)W2D_CALL(w2d_l6_getX)();
    (void)W2D_CALL(w2d_l6_getY)();
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_xorLine)(x, y);
    if (hide) W2D_CALL(w2d_l6_show)();
}

