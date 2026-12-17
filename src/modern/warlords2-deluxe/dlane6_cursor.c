#include "dlane6_ui.h"

void w2d_setMouseSensitivity(int16_t x, int16_t y)
{
    W2D_CALL(w2d_l6_speed)(x > 0 ? x : 8, y > 0 ? y : 16);
}

void w2d_getMouseButtons(int16_t *left, int16_t *right, int16_t *buttons)
{
    *left = buttons[0];
    *right = buttons[1];
}

void w2d_showMouse(int16_t *depth)
{
    if (*depth > 0) --*depth;
    if (*depth <= 0) W2D_CALL(w2d_l6_visible)(1);
}

void w2d_hideMouse(int16_t *depth)
{
    ++*depth;
    if (*depth == 1) W2D_CALL(w2d_l6_visible)(0);
}

void w2d_setMousePosition(int16_t x, int16_t y, int16_t *origin)
{
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_position)(x, y);
    W2D_CALL(w2d_l6_show)();
}

int16_t w2d_mouseIntersectsRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *origin, int16_t *hot, int16_t *mouse)
{
    int16_t mx = (int16_t)(mouse[0] - origin[0]);
    int16_t my = (int16_t)(mouse[1] - origin[1]);
    if (x > right) { int16_t swap = x; x = right; right = swap; }
    if (y > bottom) { int16_t swap = y; y = bottom; bottom = swap; }
    return (int16_t)(x + hot[0] - 18) <= mx && (int16_t)(right + hot[0] + 2) >= mx &&
           (int16_t)(y + hot[1] - 18) <= my && (int16_t)(bottom + hot[1] + 2) >= my;
}

int16_t w2d_setMouseCursor(int16_t id, int16_t *current, int16_t *hot, int16_t *data)
{
    if (*current != id) {
        if (!W2D_CALL(w2d_l6_resource)(4, id, data)) return 15;
        W2D_CALL(w2d_l6_hide)();
        W2D_CALL(w2d_l6_shape)(&data[1], data[33], data[34]);
        W2D_CALL(w2d_l6_show)();
        *current = id;
        memcpy(hot, &data[33], 3 * sizeof(*hot));
    }
    return 0;
}

