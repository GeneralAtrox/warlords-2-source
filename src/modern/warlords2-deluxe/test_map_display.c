#include "map_display.h"
#include <stdlib.h>
#include <string.h>

static unsigned copies, overlays, fills, armies;
static void copy_tile(void *unused, int16_t p, int16_t x, int16_t y, int16_t w, int16_t h,
                      int16_t dst, int16_t dx, int16_t dy)
{
    (void)unused; (void)p; (void)x; (void)y; (void)w; (void)h; (void)dst; (void)dx; (void)dy;
    ++copies;
}
static void overlay(void *u, int16_t p, int16_t x, int16_t y, int16_t w, int16_t h,
                    int16_t dst, int16_t dx, int16_t dy)
{
    (void)u; (void)p; (void)x; (void)y; (void)w; (void)h; (void)dst; (void)dx; (void)dy;
    ++overlays;
}
static void fill(void *u, int16_t p, int16_t x, int16_t y, int16_t r, int16_t b, int16_t c)
{
    (void)u; (void)p; (void)x; (void)y; (void)r; (void)b; (void)c;
    ++fills;
}
static void army(void *u, int16_t p, int16_t side, int16_t unit, int16_t n, int16_t x, int16_t y)
{
    (void)u; (void)p; (void)side; (void)unit; (void)n; (void)x; (void)y;
    ++armies;
}

int main(void)
{
    static W2DArmyMap map;
    static W2DMapViewport view;
    static W2DMapDisplay current, previous;
    static uint8_t state[12003];
    W2DMapContents world = {state,&map,0,0};
    W2DMapPainter painter = {NULL,copy_tile,overlay,fill,army};
    W2DPoint center = {4,4};
    uint8_t *roads = calloc(17472u,1);
    uint8_t *tiles = calloc(34944u,1);
    if (!roads || !tiles || sizeof current != 669) return 1;
    view.tiles = tiles;
    view.roads = roads;
    view.bounds.high.x = view.bounds.high.y = 8;
    view.visibility_bit = 32;
    w2d_clearFogTiles(&view);
    w2d_redrawMapDisplay(&view,&world,center,&current,&previous,&painter);
    if (copies != 81 || overlays || fills || armies) return 1;
    copies = 0;
    w2d_redrawMapDisplay(&view,&world,center,&current,&previous,&painter);
    if (copies || overlays || fills || armies) return 1;
    tiles[2*(2*112+3)] = 81;
    roads[2*112+3] = 1;
    w2d_redrawMapDisplay(&view,&world,center,&current,&previous,&painter);
    if (copies != 1 || overlays != 1 || fills || armies) return 1;
    view.hidden_map = 1;
    w2d_invalidateMapDisplay(&previous);
    w2d_redrawMapDisplay(&view,&world,center,&current,&previous,&painter);
    free(tiles);
    free(roads);
    return fills == 81 && copies == 1 && overlays == 1 && !armies ? 0 : 1;
}
