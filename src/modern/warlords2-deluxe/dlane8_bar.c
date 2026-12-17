#include "dlane8_ui.h"

/* Scrollbar geometry in a packed 89-byte record. */
#define BAR(off) lane8Word(p + (off))
#define PUT(off, value) lane8Store(p + (off), (int16_t)(value))

static int barContains(int16_t x, int16_t y, int16_t left, int16_t top, int16_t w, int16_t h)
{
    return x >= left && x < (int16_t)(left + w) && y >= top && y < (int16_t)(top + h);
}

static void paintThumb(uint8_t *p)
{
    if (BAR(26)) W2D_CALL(w2d_l8_image)(BAR(26), BAR(62), BAR(68));
    else {
        W2D_CALL(w2d_l8_color)(BAR(30));
        W2D_CALL(w2d_l8_fillRect)(BAR(62), BAR(68), (int16_t)(BAR(62) + BAR(34) - 1),
                  (int16_t)(BAR(68) + BAR(36) - 1));
    }
}

int16_t w2d_xGetScrollbarAt(int16_t x, int16_t y, int16_t *count, uint8_t *items)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 89 * i;
        if (!p[88] && barContains(x, y, BAR(4), BAR(6), BAR(8), BAR(10)))
            return BAR(0);
    }
    return 0;
}

int16_t w2d_scrollbarPart(int16_t id, int16_t x, int16_t y, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    uint8_t *p;
    if (i < 0) return 0;
    p = items + 89 * i;
    if (barContains(x, y, BAR(42), BAR(44), BAR(46), BAR(48))) return 0;
    if (barContains(x, y, BAR(50), BAR(52), BAR(54), BAR(56))) return 4;
    if (barContains(x, y, BAR(62), BAR(68), BAR(34), BAR(36))) return 2;
    if (BAR(2))
        return x >= (int16_t)(BAR(42) + BAR(46)) && x < BAR(62) ? 1 : 3;
    return y >= (int16_t)(BAR(44) + BAR(48)) && y < BAR(68) ? 1 : 3;
}

void w2d_xSetScrollbarRange(int16_t id, int16_t low, int16_t high, int16_t *count, uint8_t *items, int16_t *page)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    uint8_t *p;
    int16_t range, offset;
    if (i < 0) return;
    p = items + 89 * i;
    range = (int16_t)(BAR(72) - BAR(70));
    offset = (int16_t)(BAR(74) - BAR(70));
    PUT(70, low);
    PUT(72, high);
    PUT(74, range ? low + (int16_t)(offset * (int16_t)(high - low)) / range : low);
    /* Without a slider DOS clamps the word already in the stack slot. */
    if (p[40]) {
        int16_t span = (int16_t)(BAR(2) ? BAR(60) - BAR(58) : BAR(66) - BAR(64));
        *page = (int16_t)((int16_t)(BAR(34) * range) / span);
    }
    if (*page > 100) *page = 100;
    if (*page < 1) *page = 1;
    p[41] = (uint8_t)*page;
}

void w2d_xSetScrollbar(int16_t id, int16_t value, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_scrollbarIndex(id, count, items);
    uint8_t *p;
    int axis;
    int16_t low, delta, range, position;
    if (i < 0) return;
    p = items + 89 * i;
    low = BAR(70);
    delta = (int16_t)(value - low);
    range = (int16_t)(BAR(72) - low);
    if (delta < 0) delta = 0;
    if (delta > range) delta = range;
    axis = BAR(2) ? 58 : 64;
    position = BAR(axis);
    if (range) {
        int16_t span = (int16_t)(BAR(axis + 2) - position);
        position = (int16_t)(position + (int32_t)delta * span / range);
    }
    PUT(74, low + delta);
    PUT(axis + 4, position);
    if (!p[88]) W2D_CALL(w2d_l8_slider)(i);
}

int16_t w2d_drawScrollbar(int16_t index, uint8_t *items)
{
    uint8_t *p = items + 89 * index;
    if (p[38]) W2D_CALL(w2d_l8_image)(BAR(p[88] ? 16 : 12), BAR(42), BAR(44));
    if (p[39]) W2D_CALL(w2d_l8_image)(BAR(p[88] ? 22 : 18), BAR(50), BAR(52));
    if (p[40]) {
        int16_t x = BAR(58), y = BAR(64);
        if (BAR(24)) W2D_CALL(w2d_l8_image)(BAR(24), x, y);
        else {
            int16_t right = (int16_t)(x + BAR(76) - 2), bottom = (int16_t)(y + BAR(78) - 2);
            W2D_CALL(w2d_l8_color)(BAR(32));
            W2D_CALL(w2d_l8_outline)((int16_t)(x - 1), (int16_t)(y - 1), right, bottom);
            W2D_CALL(w2d_l8_color)(BAR(28));
            W2D_CALL(w2d_l8_fillRect)(x, y, (int16_t)(right - 1), (int16_t)(bottom - 1));
        }
        if (!p[88]) paintThumb(p);
    }
    PUT(80, BAR(62));
    PUT(82, BAR(68));
    return 0;
}

int16_t w2d_redrawScrollbarThumb(int16_t index, uint8_t *items, uint32_t *callback, uint8_t *data)
{
    uint8_t *p = items + 89 * index;
    if (p[40]) {
        int16_t x = BAR(80), y = BAR(82);
        int16_t w = (int16_t)(BAR(34) - 1), height = (int16_t)(BAR(36) - 1);
        if (!BAR(24)) {
            W2D_CALL(w2d_l8_color)(BAR(28));
            W2D_CALL(w2d_l8_fillRect)(x, y, (int16_t)(x + w), (int16_t)(y + height));
        } else if (W2D_CALL(w2d_l8_imageData)(8, BAR(24), data)) {
            if (data[15]) {
                if (*callback) W2D_CALL(w2d_l8_customImage)(BAR(24));
            } else {
                int16_t sx = (int16_t)(lane8Word(data + 4) + x - BAR(58));
                int16_t sy = (int16_t)(lane8Word(data + 6) + y - BAR(64));
                if (data[12]) W2D_CALL(w2d_l8_trans)(lane8Word(data + 2), sx, sy, w, height, x, y);
                else W2D_CALL(w2d_l8_blit)(lane8Word(data + 2), sx, sy, w, height, x, y);
            }
        }
        paintThumb(p);
    }
    PUT(80, BAR(62));
    PUT(82, BAR(68));
    return 0;
}

int16_t w2d_scrollbarKey(int16_t key, int16_t *count, uint8_t *items, uint8_t *keys, int16_t *event)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 89 * i;
        int16_t id = BAR(0), value = BAR(74), low = BAR(70), high = BAR(72);
        int16_t flags = BAR(86), next;
        uint32_t now;
        int32_t field;
        if (p[88]) continue;
        if (((key == 200 && (flags & 4)) || (key == 203 && (flags & 2))) && value > low)
            next = (int16_t)(value - 1);
        else if (((key == 208 && (flags & 4)) || (key == 205 && (flags & 2))) && value < high)
            next = (int16_t)(value + 1);
        else if (key == 201 && (flags & 8) && value > low) next = (int16_t)(value - (int8_t)p[41]);
        else if (key == 209 && (flags & 8) && value < high) next = (int16_t)(value + (int8_t)p[41]);
        else if (key == 199 && (flags & 16) && value > low) next = low;
        else if (key == 207 && (flags & 16) && value < high) next = high;
        else continue;
        W2D_CALL(w2d_l8_setBar)(id, next);
        field = id;
        memcpy(event + 1, &field, 4);
        field = W2D_CALL(w2d_l8_getBar)(id);
        memcpy(event + 3, &field, 4);
        now = W2D_CALL(w2d_l8_ticks)();
        memcpy(event + 5, &now, 4);
        event[9] = lane8Modifiers(*keys);
        event[0] = 15;
        W2D_CALL(w2d_l8_post)(event);
        if (BAR(86) & 1) W2D_CALL(w2d_l8_listTop)(id, W2D_CALL(w2d_l8_getBar)(id));
        return 1;
    }
    return 0;
}

void w2d_initScrollbars(int16_t *count, uint8_t *items, uint8_t *data)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 89 * i;
        int x = BAR(4), y = BAR(6), w = BAR(8), height = BAR(10);
        p[85] = 1;
        p[84] = 0;
        p[88] = 0;
        p[38] = BAR(12) != 0;
        p[39] = BAR(18) != 0;
        p[40] = BAR(26) != 0 || BAR(34) > 0;
        if (p[38]) {
            if (!W2D_CALL(w2d_l8_imageData)(8, BAR(12), data)) return;
            PUT(42, x);
            PUT(44, y);
            PUT(46, lane8Word(data + 8));
            PUT(48, lane8Word(data + 10));
        } else memset(p + 42, 0, 8);
        if (p[39]) {
            if (!W2D_CALL(w2d_l8_imageData)(8, BAR(18), data)) return;
            PUT(50, x + w - lane8Word(data + 8));
            PUT(52, y + height - lane8Word(data + 10));
            PUT(54, lane8Word(data + 8));
            PUT(56, lane8Word(data + 10));
        } else memset(p + 50, 0, 8);
        if (p[40] && BAR(26)) {
            if (!W2D_CALL(w2d_l8_imageData)(8, BAR(26), data)) return;
            PUT(34, lane8Word(data + 8));
            PUT(36, lane8Word(data + 10));
        }
        PUT(70, 0);
        PUT(72, 100);
        PUT(74, 0);
        p[41] = 10;
        if (p[40]) {
            if (!BAR(2)) {
                PUT(58, x + 1);
                PUT(60, x + 1);
                PUT(64, y + BAR(48) + 1);
                PUT(66, y + height - BAR(56) - BAR(36) - 1);
                PUT(76, w);
                PUT(78, height - BAR(48) - BAR(56));
            } else {
                PUT(58, x + BAR(46) + 1);
                PUT(60, x + w - BAR(54) - BAR(34) - 1);
                PUT(64, y + 1);
                PUT(66, y + 1);
                PUT(76, w - BAR(46) - BAR(54));
                PUT(78, height);
            }
            PUT(62, BAR(58));
            PUT(68, BAR(64));
        }
        PUT(80, BAR(62));
        PUT(82, BAR(68));
    }
}

int16_t w2d_scrollbarMouse(int16_t x, int16_t y, int16_t down, int16_t held, int16_t up, int16_t *active, int16_t *part, uint32_t *last, int16_t *previous, uint8_t *keys, int16_t *event, uint8_t *items)
{
    int16_t id, value, low, high;
    uint8_t *p;
    int hold = *active && held;
    uint32_t now;
    int32_t field;
    if (hold) {
        now = W2D_CALL(w2d_l8_ticks)();
        if (*part != 2 && (int32_t)now >= (int32_t)*last &&
            (int32_t)(*last + 2u) >= (int32_t)now) return 1;
        *last = now;
        p = items + 89 * W2D_CALL(w2d_l8_barIndex)(*active);
        id = *active;
    } else if (*active && up) {
        p = items + 89 * W2D_CALL(w2d_l8_barIndex)(*active);
        if (*part == 0) W2D_CALL(w2d_l8_image)(BAR(12), BAR(42), BAR(44));
        else if (*part == 4) W2D_CALL(w2d_l8_image)(BAR(18), BAR(50), BAR(52));
        *active = 0;
        return 1;
    } else {
        if (!down) return 0;
        id = W2D_CALL(w2d_l8_barAt)(x, y);
        if (!id) return 0;
        *active = id;
        *part = W2D_CALL(w2d_l8_barPart)(id, x, y);
        p = items + 89 * W2D_CALL(w2d_l8_barIndex)(*active);
        if (p[88]) return 1;
    }
    value = BAR(74);
    low = BAR(70);
    high = BAR(72);
    switch (*part) {
    case 0:
        if (value > low) {
            W2D_CALL(w2d_l8_setBar)(id, (int16_t)(value - 1));
            if (!hold) W2D_CALL(w2d_l8_image)(BAR(14), BAR(42), BAR(44));
        }
        break;
    case 4:
        if (value < high) {
            W2D_CALL(w2d_l8_setBar)(id, (int16_t)(value + 1));
            if (!hold) W2D_CALL(w2d_l8_image)(BAR(20), BAR(50), BAR(52));
        }
        break;
    case 1:
        if (value > low) W2D_CALL(w2d_l8_setBar)(id, (int16_t)(value - (int8_t)p[41]));
        break;
    case 3:
        if (value < high) W2D_CALL(w2d_l8_setBar)(id, (int16_t)(value + (int8_t)p[41]));
        break;
    case 2:
        if (hold) {
            int horizontal = BAR(2) != 0;
            int16_t coord = horizontal ? x : y;
            int axis = horizontal ? 58 : 64;
            int16_t offset = (int16_t)(coord - BAR(axis));
            int16_t range = (int16_t)(high - low);
            int16_t span = (int16_t)(BAR(axis + 2) - BAR(axis));
            if (coord == previous[horizontal ? 0 : 1]) break;
            W2D_CALL(w2d_l8_setBar)(id, (int16_t)(low + (int32_t)offset * range / span));
        }
        previous[0] = x;
        previous[1] = y;
        break;
    }
    field = *active;
    memcpy(event + 1, &field, 4);
    field = W2D_CALL(w2d_l8_getBar)(*active);
    memcpy(event + 3, &field, 4);
    now = W2D_CALL(w2d_l8_ticks)();
    memcpy(event + 5, &now, 4);
    event[9] = lane8Modifiers(*keys);
    event[0] = 15;
    W2D_CALL(w2d_l8_post)(event);
    *last = now;
    if (BAR(86) & 1) W2D_CALL(w2d_l8_listTop)(id, W2D_CALL(w2d_l8_getBar)(id));
    return 1;
}
