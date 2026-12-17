#include "dlane5_ui.h"

/* A stack entry contains a type word, a 36-byte dialog and five callbacks. */
static uint8_t *level(uint8_t *stack, int depth)
{
    return stack + 58 * depth;
}

static int16_t smaller(int a, int b)
{
    return (int16_t)(a < b ? a : b);
}

static int tileBand(int p, int extent)
{
    return p < 40 ? 0 : p < extent - 40 ? 1 : 2;
}

static void tile(int transparent, int16_t id, int sx, int sy, int w, int h, int x, int y)
{
    if (transparent)
        W2D_CALL(w2d_l5_trans)(id, (int16_t)sx, (int16_t)sy, (int16_t)w, (int16_t)h, (int16_t)x, (int16_t)y);
    else
        W2D_CALL(w2d_l5_blit)(id, (int16_t)sx, (int16_t)sy, (int16_t)w, (int16_t)h, (int16_t)x, (int16_t)y);
}

int16_t w2d_xOpenDialog(int16_t id, uint32_t phase, uint32_t draw, uint32_t event, uint32_t legal, uint32_t cursor)
{
    return W2D_CALL(w2d_l5_openDialogAt)(id, -1000, -1000, phase, draw, event, legal, cursor);
}

int16_t w2d_xOpenDialogAt(int16_t id, int16_t x, int16_t y, uint32_t phase, uint32_t draw, uint32_t event, uint32_t legal, uint32_t cursor, int16_t *depth, int16_t *dialog, int16_t *origin, uint32_t *callback, uint8_t *stack, int16_t *key, uint8_t *picture)
{
    int16_t i, error;
    uint8_t *entry;
    uint8_t *flags = (uint8_t *)dialog;
    W2D_CALL(w2d_l5_deactivate)();
    if (*depth >= 7)
        return 0;
    if (!W2D_CALL(w2d_l5_dialogData)(6, id, flags))
        return 22;
    if (x != -1000)
        dialog[1] = (int16_t)(x + origin[0]);
    if (y != -1000)
        dialog[2] = (int16_t)(y + origin[1]);
    W2D_CALL(w2d_l5_saveArea)((int16_t)(dialog[1] - 8), (int16_t)(dialog[2] - 8),
              (int16_t)(dialog[3] + 16), (int16_t)(dialog[4] + 16));
    *callback = phase;
    if (*callback && (flags[26] & 1))
        W2D_CALL(w2d_l5_phase)(1);
    if (!flags[24]) {
        for (i = 0; i < dialog[5]; ++i) {
            int16_t pic = dialog[6 + i];
            W2D_CALL(w2d_l5_dialogData)(2, pic, picture);
            if (picture[22])
                W2D_CALL(w2d_l5_loadPic)(pic);
        }
    }
    origin[0] = dialog[1];
    origin[1] = dialog[2];
    W2D_CALL(w2d_l5_dialogRect)(0, 0, (int16_t)(dialog[3] - 1), (int16_t)(dialog[4] - 1));
    W2D_CALL(w2d_l5_saveView)();
    ++*depth;
    error = W2D_CALL(w2d_l5_openView)(dialog[11], draw, event, legal, cursor);
    if (error) {
        --*depth;
        return error;
    }
    entry = level(stack, *depth);
    entry[0] = 6;
    entry[1] = 0;
    memcpy(entry + 2, dialog, 36);
    memcpy(entry + 38, &phase, 4);
    memcpy(entry + 42, &draw, 4);
    memcpy(entry + 46, &event, 4);
    memcpy(entry + 50, &legal, 4);
    memcpy(entry + 54, &cursor, 4);
    if (*callback && (flags[26] & 2))
        W2D_CALL(w2d_l5_phase)(2);
    *key = 0;
    return 0;
}

void w2d_xCloseDialog(int16_t *depth, uint32_t *callback, uint8_t *flags, uint8_t *stack, int16_t *key)
{
    if (!*depth)
        return;
    if (*callback && (*flags & 4))
        W2D_CALL(w2d_l5_phase)(4);
    W2D_CALL(w2d_l5_closeText)();
    W2D_CALL(w2d_l5_deactivate)();
    W2D_CALL(w2d_l5_closeLists)();
    W2D_CALL(w2d_l5_restoreArea)();
    if (*callback && (*flags & 8))
        W2D_CALL(w2d_l5_phase)(8);
    if (*(int16_t *)level(stack, *depth - 1) == 12)
        W2D_CALL(w2d_l5_restoreScreen)();
    else
        W2D_CALL(w2d_l5_restoreDialog)();
    *key = 0;
}

void w2d_restoreDialog(int16_t *depth, uint32_t *callback, uint32_t *handlers, int16_t *dialog, int16_t *origin, uint8_t *stack)
{
    const uint8_t *entry;
    --*depth;
    entry = level(stack, *depth);
    memcpy(dialog, entry + 2, 36);
    memcpy(callback, entry + 38, 4);
    memcpy(&handlers[2], entry + 42, 4);
    memcpy(&handlers[1], entry + 50, 4);
    memcpy(&handlers[0], entry + 46, 4);
    memcpy(&handlers[3], entry + 54, 4);
    origin[0] = dialog[1];
    origin[1] = dialog[2];
    W2D_CALL(w2d_l5_activate)();
    W2D_CALL(w2d_l5_refresh)();
    if (*callback && (((uint8_t *)dialog)[26] & 16))
        W2D_CALL(w2d_l5_phase)(16);
}

void w2d_paintDialogRect(int16_t left, int16_t top, int16_t right, int16_t bottom, int16_t *dialog, int16_t *dimensions)
{
    int x, y, index = 0, start, end;
    int count = dialog[5], transparent = ((uint8_t *)dialog)[25];
    int16_t id = dialog[6];
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right >= dialog[3])
        right = (int16_t)(dialog[3] - 1);
    if (bottom >= dialog[4])
        bottom = (int16_t)(dialog[4] - 1);

    if (((uint8_t *)dialog)[24]) {
        if (W2D_CALL(w2d_l5_loadPic)(id))
            return;
        /* The border sheet is three by three. The DOS loop starts at
           the first intersecting row's top, even for partial redraws. */
        for (start = 0; start <= bottom; start += 40) {
            end = smaller(start + 39, bottom);
            if (end < top && end < bottom)
                continue;
            y = start;
            if (y >= end)
                continue;
            for (x = left; x < right; x += 40) {
                int col = x / 40 * 40;
                int last = smaller(col + 39, right);
                if (x >= last)
                    break;
                tile(transparent, id, tileBand(x, dialog[3]) * 40 + x - col,
                     tileBand(y, dialog[4]) * 40, last - x + 1, end - y + 1, x, y);
            }
        }
    } else if (count == 1) {
        int w, h;
        if (W2D_CALL(w2d_l5_loadPic)(id))
            return;
        w = dimensions[0];
        h = dimensions[1];
        for (y = top; y < bottom; y += h)
            for (x = left; x < right; x += w)
                tile(transparent, id, x % w, y % h, smaller(w, right - x + 1),
                     smaller(h, bottom - y + 1), x, y);
    } else if (count > 1) {
        start = 0;
        end = -1;
        while (end <= bottom && start <= bottom) {
            if (W2D_CALL(w2d_l5_loadPic)(dialog[6 + index]))
                return;
            start = end + 1;
            end = smaller(end + dimensions[1], bottom);
            if (top < start || top > end) {
                index = (index + 1) % count;
                continue;
            }
            y = top;
            while (start <= y && y <= end) {
                int w, h;
                id = dialog[6 + index];
                if (W2D_CALL(w2d_l5_loadPic)(id))
                    return;
                w = dimensions[0];
                h = dimensions[1];
                for (x = left; x < right; x += w)
                    tile(transparent, id, x % w, (y - start) % h, smaller(w, right - x + 1),
                         smaller(h, end - y + 1), x, y);
                y += smaller(h, end - y + 1);
                index = (index + 1) % count;
                start = end + 1;
                end = smaller(end + h, bottom);
            }
        }
    }
}
