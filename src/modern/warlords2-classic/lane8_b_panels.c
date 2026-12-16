#include <string.h>

#include "lane8_b_calls.h"

/* 54e0:0000 (W3 prodctyDraw): the unit slot's frame from picture 0x1e, then its name and four numbers in font 2,
 * one under another (formats at ds:0x60e, 0x617, 0x620 and 0x62d). */
void w2c_drawCityArmySlotStrip(int32_t port, int16_t x, int16_t y, int16_t type, int16_t show, int16_t turns,
                               int16_t cost, int16_t strength, int16_t moves, const uint8_t *layout, uint8_t *work)
{
    static const uint32_t formats[4] = {0x3125060eu, 0x31250617u, 0x31250620u, 0x3125062du};
    const int16_t values[4] = {turns, cost, strength, moves};
    (void)port;
    W2C_CALL(w2c_l4MouseHide)();
    if (type >= 0)
        W2C_CALL(w2c_l4Part)(0x1e, l4_word(layout, 0), l4_word(layout, 2), l4_word(layout, 4), l4_word(layout, 6), x,
                             (int16_t)(y + 10));
    if (show) {
        W2C_CALL(w2c_l4Font)(2, 0xf, 0, 3);
        uint32_t label = W2C_CALL(w2c_l4ArmyName)(type);
        int16_t left = (int16_t)(x + l4_word(layout, 0xc));
        W2C_CALL(w2c_l4TextAt)(left, (int16_t)(y + 10), label);
        for (int i = 0; i < 4; ++i) {
            W2C_CALL(w2c_l4FormatWord)(work, formats[i], values[i]);
            W2C_CALL(w2c_l4TextAtOwn)(left, (int16_t)(y + 0x28 + 0x14 * i), work);
        }
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(work, 0, 0x50);
}

/* The view box: 32 by 19 pixels of the strategic map (at 0x190, 0x1e on the screen, two pixels a tile), the view
 * 8 tiles across from its top left. */
#define BOX_AT 0x31252f4au /* ds:0x2f4a */
enum { BOX_WIDTH = 0x20, BOX_HEIGHT = 0x13, BOX_DONE = 0x3d, VIEW_MAX_X = 0x67, VIEW_MAX_Y = 0x93, STEP = 8 };

static int16_t boxX(int16_t tile)
{
    return (int16_t)((tile * 2 + 0x190) & 0xfff8);
}

static int16_t boxY(int16_t tile)
{
    return (int16_t)(tile * 2 + 0x1e);
}

/* The view's corner for a tile: four tiles up and left, kept on the map. */
static int16_t corner(int16_t tile, int16_t most)
{
    int16_t at = tile - 4 > 0 ? (int16_t)(tile - 4) : 0;
    return at < most ? at : most;
}

/* At most eight tiles towards the goal. */
static int16_t stepTowards(int16_t from, int16_t to)
{
    int16_t gap;
    if (from <= to) {
        gap = (int16_t)(to - from);
        return (int16_t)(from + (gap < STEP ? gap : STEP));
    }
    gap = (int16_t)(from - to);
    return (int16_t)(from - (gap < STEP ? gap : STEP));
}

/* Copies between the screen and the box's picture with its planes locked. */
static void copyLocked(uint8_t *box, int to_box, int16_t x, int16_t y)
{
    for (int i = 0; i < l4_planes(box); ++i)
        l4_putLong(box, L4_PLANE_AT + 4 * i, W2C_CALL(w2c_l4LockPlane)(l4_long(box, L4_PLANE_HANDLES + 4 * i)));
    if (to_box)
        W2C_CALL(w2c_l4CopyRect)(L4_SCREEN, x, y, BOX_WIDTH, BOX_HEIGHT, BOX_AT, 0, 0);
    else
        W2C_CALL(w2c_l4CopyRect)(BOX_AT, 0, 0, BOX_WIDTH, BOX_HEIGHT, L4_SCREEN, x, y);
    for (int i = 0; i < l4_planes(box); ++i)
        W2C_CALL(w2c_l4MemUnlock)(l4_long(box, L4_PLANE_HANDLES + 4 * i));
}

/* The box's double white frame, 18 pixels square. */
static void drawFrame(int16_t x, int16_t y)
{
    static const int16_t offsets[4] = {0, 1, 0x10, 0x11};
    W2C_CALL(w2c_l4Pen)(0xf);
    for (int i = 0; i < 4; ++i)
        W2C_CALL(w2c_l4Rule)(x, (int16_t)(y + offsets[i]), 0x12);
    for (int i = 0; i < 4; ++i)
        W2C_CALL(w2c_l4Line)((int16_t)(x + offsets[i]), y, 0x12);
}

void w2c_moveStrategicViewBox(int16_t x, int16_t y, uint8_t *box, uint8_t *at, uint8_t *view)
{
    if (l4_word(box, BOX_DONE) == 0)
        W2C_CALL(w2c_l8bAllocViewBoxSave)();
    int16_t to_x = corner(x, VIEW_MAX_X), to_y = corner(y, VIEW_MAX_Y);
    int16_t box_x = l4_word(at, 0), box_y = l4_word(at, 2);
    W2C_CALL(w2c_l4MouseHide)();
    while (box_x != to_x || box_y != to_y) {
        box_x = stepTowards(box_x, to_x);
        box_y = stepTowards(box_y, to_y);
        copyLocked(box, 0, boxX(l4_word(at, 0)), boxY(l4_word(at, 2)));
        copyLocked(box, 1, boxX(box_x), boxY(box_y));
        l4_put(at, 0, box_x);
        l4_put(at, 2, box_y);
        drawFrame((int16_t)(box_x * 2 + 0x190), boxY(box_y));
        W2C_CALL(w2c_l4Retrace)();
        W2C_CALL(w2c_l4Retrace)();
    }
    l4_put(view, 8, x);
    l4_put(view, 10, y);
    l4_put(view, 0, corner(y, VIEW_MAX_Y));
    l4_put(view, 2, corner(x, VIEW_MAX_X));
    l4_put(view, 6, l4_word(view, 2) + STEP);
    l4_put(view, 4, l4_word(view, 0) + STEP);
    W2C_CALL(w2c_l4MouseShow)();
}
