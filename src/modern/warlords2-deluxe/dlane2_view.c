#include "dlane2.h"
#include <string.h>

static int16_t wordAt(const uint8_t *p)
{
    int16_t value;
    memcpy(&value, p, sizeof value);
    return value;
}

void w2d_returnToStart(uint8_t *sides)
{
    memset(sides, 0, 16);
    W2D_CALL(w2d_l2_startMenu)(1);
}

void w2d_dispatchViewHelp(int16_t view, const uint8_t *event)
{
    int16_t x = wordAt(event + 14), y = wordAt(event + 16);
    int16_t button = W2D_CALL(w2d_l2_hitButton)(x, y);
    int16_t area = W2D_CALL(w2d_l2_hitArea)(x, y);
    if (button > 0)
        W2D_CALL(w2d_l2_help)(view, button, x, y);
    else if (area > 0)
        W2D_CALL(w2d_l2_help)(view, (int16_t)(area + 100), x, y);
}

int16_t w2d_openView(int16_t id, uint32_t event, uint32_t draw, uint32_t ready, uint32_t close, uint8_t *callbacks, uint8_t *view)
{
    int16_t i;
    memcpy(callbacks + 8, &event, sizeof event);
    memcpy(callbacks, &draw, sizeof draw);
    memcpy(callbacks + 4, &ready, sizeof ready);
    memcpy(callbacks + 12, &close, sizeof close);
    if (!W2D_CALL(w2d_l2_viewResource)(16, id, view))
        return 21;
    for (i = 0; i < wordAt(view + 2); ++i)
        memset(view + 36 + 33 * i, 0xff, 2);
    W2D_CALL(w2d_l2_initImages)();
    W2D_CALL(w2d_l2_initText)();
    W2D_CALL(w2d_l2_initDoc)();
    W2D_CALL(w2d_l2_initLayout)();
    W2D_CALL(w2d_l2_initWindows)();
    W2D_CALL(w2d_l2_initControls)();
    W2D_CALL(w2d_l2_initScroll)();
    W2D_CALL(w2d_l2_initList)();
    W2D_CALL(w2d_l2_refresh)();
    W2D_CALL(w2d_l2_registerView)();
    return 0;
}

/* The view occupies 4e97:0000 in the disassembler, 3e97:0000 at load. */
#define VIEW_BASE 0x3e970000UL
#define VIEW_BYTES 0x3aff

void w2d_saveView(const uint8_t *depth, uint8_t *slots)
{
    int16_t level = wordAt(depth);
    uint16_t h = W2D_CALL(w2d_l2_allocView)(VIEW_BYTES);
    memcpy(slots + 2 * level, &h, sizeof h);
    if (h) {
        uint32_t dst = W2D_CALL(w2d_l2_lockView)(h);
        W2D_CALL(w2d_l2_copyView)(dst, VIEW_BASE, VIEW_BYTES);
        W2D_CALL(w2d_l2_unlockView)(h);
    } else {
        int16_t file;
        int16_t name[20] = {0};
        W2D_CALL(w2d_l2_viewName)(name, 0x457339b6UL, level);
        file = W2D_CALL(w2d_l2_openTemp)(name, 0x8302);
        if (file >= 0) {
            W2D_CALL(w2d_l2_writeView)(file, VIEW_BASE, VIEW_BYTES);
            W2D_CALL(w2d_l2_closeFile)(file);
        }
    }
}

void w2d_restoreView(const uint8_t *depth, uint8_t *slots)
{
    int16_t level = wordAt(depth);
    uint8_t *slot = slots + 2 * level;
    uint16_t h = (uint16_t)wordAt(slot);
    if (h) {
        uint32_t src = W2D_CALL(w2d_l2_lockView)(h);
        W2D_CALL(w2d_l2_copyView)(VIEW_BASE, src, VIEW_BYTES);
        W2D_CALL(w2d_l2_unlockView)(h);
        W2D_CALL(w2d_l2_freeView)(h);
        memset(slot, 0, sizeof h);
    } else {
        int16_t file;
        int16_t name[20] = {0};
        W2D_CALL(w2d_l2_viewName)(name, 0x457339a8UL, level);
        file = W2D_CALL(w2d_l2_openTemp)(name, 0x8001);
        if (file >= 0) {
            W2D_CALL(w2d_l2_readView)(file, VIEW_BASE, VIEW_BYTES);
            W2D_CALL(w2d_l2_closeFile)(file);
        }
    }
}
