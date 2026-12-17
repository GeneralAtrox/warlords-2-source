#include "dlane13_map.h"
#include "map_pictures.h"

#include <string.h>

enum { WIDTH = 24, HANDLE = 30, TILE_153_SHEET = 141, UNITS = 131, UNIT_WIDTH = 32 };

static void blit_tile(void *context, int16_t picture, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t destination,
                      int16_t x, int16_t y)
{
    (void)context;
    if (destination)
        W2D_CALL(w2d_l13_blit)(picture, sx, sy, w, h, destination, x, y);
    else
        W2D_CALL(w2d_l13_blitScreen)(picture, sx, sy, w, h, x, y);
}

/* 2.2.4 bb3d:0b43 */
void w2d_drawTerrainTileBlocks(int16_t tile, int16_t destination, int16_t x, int16_t y)
{
    w2d_drawTerrainTile(blit_tile, NULL, tile, destination, x, y);
}

/* The original inlines its picture to picture blits: both headers, the pair locked, the two far addresses. */
static void lock_pair(L13Painter *c, int16_t picture, int16_t destination)
{
    W2D_CALL(w2d_l13_pictureInfo)(picture, c->info);
    W2D_CALL(w2d_l13_pictureInfo)(destination, c->info + L13_INFO);
    W2D_CALL(w2d_l13_lockPair)(l13_rd16(c->info, HANDLE), l13_rd16(c->info, L13_INFO + HANDLE));
    c->from = W2D_CALL(w2d_l13_sourceBits)(l13_rd16(c->info, HANDLE));
    c->to = W2D_CALL(w2d_l13_targetBits)(l13_rd16(c->info, L13_INFO + HANDLE));
}

static void copy(void *context, int16_t picture, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t destination,
                 int16_t x, int16_t y)
{
    L13Painter *c = context;
    lock_pair(c, picture, destination);
    W2D_CALL(w2d_l13_copyRect)(c->from, sx, sy, w, h, c->to, x, y, l13_rd16(c->info, WIDTH),
                               l13_rd16(c->info, L13_INFO + WIDTH));
}

static void masked(L13Painter *c, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t x, int16_t y)
{
    W2D_CALL(w2d_l13_maskRect)(c->from, sx, sy, w, h, c->to, x, y, l13_rd16(c->info, WIDTH),
                               l13_rd16(c->info, L13_INFO + WIDTH));
}

/* Two of the map's overlays, tile 153 and the route's end, go through xTrans; the others are inlined. */
static void overlay(void *context, int16_t picture, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t destination,
                    int16_t x, int16_t y)
{
    L13Painter *c = context;
    if (picture == TILE_153_SHEET || (picture == UNITS && w == UNIT_WIDTH)) {
        W2D_CALL(w2d_l13_transparent)(picture, sx, sy, w, h, destination, x, y);
        return;
    }
    lock_pair(c, picture, destination);
    masked(c, sx, sy, w, h, x, y);
}

static void set_color(L13Painter *c, int16_t color)
{
    if (c->color != color)
        W2D_CALL(w2d_l13_setColor)(color);
    c->color = color;
}

static void fill(void *context, int16_t picture, int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t color)
{
    (void)context;
    W2D_CALL(w2d_l13_setColor)(color);
    W2D_CALL(w2d_l13_fillRect)(picture, x1, y1, x2, y2);
}

static void army(void *context, int16_t picture, int16_t side, int16_t unit, int16_t count, int16_t x, int16_t y)
{
    (void)context;
    W2D_CALL(w2d_l13_armyStack)(picture, side, unit, count, x, y);
}

const W2DMapPainter *w2d_l13_painter(L13Painter *c, uint8_t *info)
{
    memset(c, 0, sizeof *c);
    c->info = info;
    c->p.context = c;
    c->p.copy = copy;
    c->p.overlay = overlay;
    c->p.fill = fill;
    c->p.army = army;
    return &c->p;
}

/* 2.2.4 bb3d:239a */
void w2d_drawMapDisplayBlocks(const uint8_t *display, const uint8_t *state, uint8_t *info)
{
    L13Painter c;
    w2d_drawMapDisplay((const W2DMapDisplay *)display, l13_rd16(state, L13_HIDDEN), w2d_l13_painter(&c, info));
    memset(info, 0, 2 * L13_INFO);
}

/* The army stack's three lines: on the screen (destination 0) vertical lines by length, else lines by end points. */
static void stack_line(void *context, int16_t picture, int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t color)
{
    L13Painter *c = context;
    set_color(c, color);
    if (picture)
        W2D_CALL(w2d_l13_line)(picture, x1, y1, x2, y2);
    else
        W2D_CALL(w2d_l13_verticalLine)(x1, y1, (int16_t)(y2 - y1 + 1));
}

/* Its unit and badges: the original locks the two pictures once. */
static void stack_part(void *context, int16_t picture, int16_t sx, int16_t sy, int16_t w, int16_t h,
                       int16_t destination, int16_t x, int16_t y)
{
    L13Painter *c = context;
    if (!destination) {
        W2D_CALL(w2d_l13_transparentScreen)(picture, sx, sy, w, h, x, y);
        return;
    }
    if (!c->ready)
        lock_pair(c, picture, destination);
    c->ready = 1;
    masked(c, sx, sy, w, h, x, y);
}

/* 2.2.4 bb3d:055c */
void w2d_drawMapArmyStackBlocks(int16_t destination, int16_t side, int16_t unit, int16_t count, int16_t column,
                                int16_t row, uint8_t *info)
{
    L13Painter c;
    w2d_l13_painter(&c, info);
    c.p.fill = stack_line;
    c.p.overlay = stack_part;
    w2d_drawMapArmyStack(&c.p, destination, side, unit, count, column, row);
    memset(info, 0, 2 * L13_INFO);
}
