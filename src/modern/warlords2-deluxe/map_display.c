#include "map_display.h"
#include <string.h>

void w2d_drawTerrainTile(W2DTileBlit blit, void *context, int16_t tile, int16_t destination,
                         int16_t x, int16_t y)
{
    blit(context, (int16_t)(W2D_TERRAIN_PICTURE + tile / 16),
         (int16_t)((tile % 16) * W2D_TILE_PIXELS), 0, W2D_TILE_PIXELS, W2D_TILE_PIXELS,
         destination, x, y);
}

uint8_t w2d_hiddenNeighborMask(const W2DMapViewport *view, int16_t x, int16_t y)
{
    static const int8_t dx[] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
    uint8_t mask = 0;
    for (int i = 0; i < 8; ++i) {
        int16_t nx = (int16_t)((uint16_t)x + dx[i]);
        int16_t ny = (int16_t)((uint16_t)y + dy[i]);
        if (nx < 0 || nx >= W2D_MAP_WIDTH || ny < 0 || ny >= W2D_MAP_HEIGHT ||
            !(view->roads[(unsigned)ny * W2D_MAP_WIDTH + nx] & view->visibility_bit))
            mask |= (uint8_t)(1u << i);
    }
    return mask;
}

static uint8_t fog_tile(uint8_t neighbors)
{
    /* Each covered corner requires all three adjacent squares. The original
     * 256-way lookup uses only these sixteen combinations of four corners. */
    static const uint8_t sprites[] = {255, 10, 3, 12, 4, 13, 8, 9, 11, 1, 6, 2, 5, 0, 7, 14};
    unsigned corners = ((neighbors & 0x07) == 0x07) |
                       (((neighbors & 0x1c) == 0x1c) << 1) |
                       (((neighbors & 0x70) == 0x70) << 2) |
                       (((neighbors & 0xc1) == 0xc1) << 3);
    return sprites[corners];
}

void w2d_clearFogTiles(W2DMapViewport *view)
{
    memset(view->fog, 255, sizeof view->fog);
}

void w2d_updateFogTiles(W2DMapViewport *view, int16_t x, int16_t y)
{
    if (!view->hidden_map) return;
    view->hidden_count = 0;
    const W2DBounds *b = &view->bounds;
    int left = x < 0 ? b->low.x : x, right = x < 0 ? b->high.x : x;
    int top = y < 0 ? b->low.y : y, bottom = y < 0 ? b->high.y : y;
    for (int col = left; col <= right; ++col) {
        for (int row = top; row <= bottom; ++row) {
            uint8_t tile = 255;
            if (!(view->roads[(unsigned)row * W2D_MAP_WIDTH + col] & view->visibility_bit)) {
                tile = fog_tile(w2d_hiddenNeighborMask(view, (int16_t)col, (int16_t)row));
                ++view->hidden_count;
            }
            view->fog[col - b->low.x][row - b->low.y] = tile;
        }
    }
}

void w2d_constructTerrainData(W2DMapViewport *view, W2DMapDisplay *display)
{
    w2d_updateFogTiles(view, -1, -1);
    const W2DBounds *b = &view->bounds;
    for (int x = b->low.x; x <= b->high.x; ++x) {
        for (int y = b->low.y; y <= b->high.y; ++y) {
            unsigned pos = (unsigned)y * W2D_MAP_WIDTH + x;
            const uint8_t *tile = view->tiles + 2u * pos;
            uint8_t *square = display->squares[x - b->low.x][y - b->low.y];
            square[0] = (uint8_t)((square[0] & 3u) | tile[0] << 2);
            square[1] = (uint8_t)((square[1] & 0xfcu) | tile[0] >> 6);
            if (tile[1] & 0x80) {
                square[3] |= 0x20;
                display->layers[0] |= 0x10;
            }
            if (tile[1] & 0x20) {
                square[5] |= 8;
                display->layers[0] |= 4;
            }
            unsigned road = view->roads[pos] & 31;
            if (road) {
                unsigned index = road - 1;
                square[4] = (uint8_t)((square[4] & 31u) | 0x20 | index << 6);
                square[5] = (uint8_t)((square[5] & 0xf8u) | index >> 2);
                display->layers[0] |= 8;
            }
            uint8_t fog = view->fog[x - b->low.x][y - b->low.y];
            if (fog < 0x80) {
                square[3] |= 0x80;
                square[4] = (uint8_t)((square[4] & 0xe0u) | (fog & 31));
            }
        }
    }
}

void w2d_rememberMapDisplay(W2DMapDisplay *previous, const W2DMapDisplay *current)
{
    *previous = *current;
    previous->layers[0] |= 1;
    for (int x = 0; x < W2D_VIEW_TILES; ++x)
        for (int y = 0; y < W2D_VIEW_TILES; ++y)
            previous->squares[x][y][0] |= 1;
}

void w2d_invalidateMapDisplay(W2DMapDisplay *previous)
{
    previous->layers[0] &= 0xfe;
}

static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)(p[0] | (uint16_t)p[1] << 8);
}

void w2d_skipUnchangedMapSquares(W2DMapDisplay *current, const W2DMapDisplay *previous)
{
    if (!(previous->layers[0] & 1)) return;
    for (int axis = 0; axis < 2; ++axis) {
        uint16_t delta = (uint16_t)(read_word(previous->center + 2 * axis) -
                                    read_word(current->center + 2 * axis));
        /* The original's signed, 16-bit ABS also admits INT16_MIN. */
        if (delta > 1 && delta != 0xffff && delta != 0x8000) return;
    }
    for (int x = 0; x < W2D_VIEW_TILES; ++x) {
        for (int y = 0; y < W2D_VIEW_TILES; ++y) {
            const uint8_t *old = previous->squares[x][y];
            uint8_t *square = current->squares[x][y];
            if ((old[0] & 1) && memcmp(square, old, 8) == 0)
                square[0] &= 0xfe;
        }
    }
}

typedef struct { uint8_t x, y; } DisplayCell;

void w2d_drawMapDisplay(const W2DMapDisplay *display, int hidden_map, const W2DMapPainter *painter)
{
    DisplayCell dirty[W2D_VIEW_TILES * W2D_VIEW_TILES];
    unsigned count = 0;
    for (int16_t x = 0; x < W2D_VIEW_TILES; ++x) {
        for (int16_t y = 0; y < W2D_VIEW_TILES; ++y) {
            const uint8_t *square = display->squares[x][y];
            if (!(square[0] & 1)) continue;
            if ((square[4] & 31) == 14) {
                painter->fill(painter->context,146+y,40*x,0,40*x+39,39,1);
            } else {
                dirty[count].x = (uint8_t)x;
                dirty[count++].y = (uint8_t)y;
            }
        }
    }
    for (unsigned i = 0; i < count; ++i) {
        int16_t x = dirty[i].x, y = dirty[i].y;
        const uint8_t *square = display->squares[x][y];
        int16_t tile = (int16_t)((square[0] >> 2) | ((square[1] & 3) << 6));
        w2d_drawTerrainTile(painter->copy,painter->context,tile,146+y,40*x,0);
    }
    /* Every cell of one layer is drawn before the next layer starts. */
    if (display->layers[0] & 8) {
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            const uint8_t *square = display->squares[x][y];
            if (square[4] & 0x20) {
                int16_t road = (square[4] >> 6) | ((square[5] & 7) << 2);
                painter->overlay(painter->context,144+road/13,48*(road%13),0,40,40,146+y,40*x,0);
            }
        }
    }
    if (display->layers[0] & 0x10) {
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            if (display->squares[x][y][3] & 0x20)
                painter->overlay(painter->context,141,360,0,40,40,146+y,40*x,0);
        }
    }
    if (display->layers[0] & 4) {
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            const uint8_t *square = display->squares[x][y];
            if (square[5] & 8)
                painter->overlay(painter->context,145,192+48*(square[2] >> 4),0,40,40,146+y,40*x,0);
        }
    }
    if (display->layers[0] & 0x20) {
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            if (display->squares[x][y][3] & 0x40)
                painter->overlay(painter->context,131,464,32,30,22,146+y,40*x+5,18);
        }
    }
    for (int16_t side = 0; side < 9; ++side) {
        if (!display->army_sides[side]) continue;
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            const uint8_t *square = display->squares[x][y];
            int16_t number = (square[1] >> 7) | ((square[2] & 15) << 1);
            if (number && (square[2] >> 4) == side && (!(square[5] & 8) || (square[6] & 0x10)))
                painter->army(painter->context,146+y,side,(square[1] >> 2) & 31,number,x,0);
        }
    }
    if (display->layers[0] & 0x80) {
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            unsigned step = display->squares[x][y][5] & 0x30;
            if (step)
                painter->overlay(painter->context,131,496,step == 0x10 ? 31 : 48,16,14,146+y,40*x+16,13);
        }
    }
    if (display->layers[1] & 1) {
        int16_t x = (int16_t)read_word(display->tail);
        int16_t y = (int16_t)read_word(display->tail+2);
        int16_t unit = (int16_t)read_word(display->tail+4);
        painter->overlay(painter->context,131,(unit%16)*32,(unit/16)*29,32,29,146+y,40*x+8,5);
    }
    if (hidden_map) {
        for (unsigned i = 0; i < count; ++i) {
            int16_t x = dirty[i].x, y = dirty[i].y;
            const uint8_t *square = display->squares[x][y];
            if (square[3] & 0x80) {
                int16_t fog = square[4] & 31;
                painter->overlay(painter->context,112,48*(fog%7),41*(fog/7),40,40,146+y,40*x,0);
            }
        }
    }
}

static void store_word(uint8_t *p, int16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

static uint8_t *visible_square(const W2DMapViewport *view, W2DMapDisplay *display, W2DPoint p)
{
    const W2DBounds *bounds = &view->bounds;
    if (p.x < bounds->low.x || p.x > bounds->high.x || p.y < bounds->low.y || p.y > bounds->high.y)
        return NULL;
    return display->squares[p.x - bounds->low.x][p.y - bounds->low.y];
}

void w2d_initializeMapSquares(const W2DMapViewport *view, const W2DMapContents *world, W2DMapDisplay *display)
{
    uint8_t default_unit[9] = {0};
    for (int side = 0; side < 9; ++side) {
        const uint8_t *ranks = world->state + 0x60b + side * 29;
        for (int unit = 0; unit < 29; ++unit) {
            if (ranks[unit] == 0) {
                default_unit[side] = (uint8_t)unit;
                break;
            }
        }
    }
    memset(display->army_sides, 0, sizeof display->army_sides);
    memset(display->squares, 0, sizeof display->squares);
    for (int x = 0; x < 9; ++x) {
        for (int y = 0; y < 9; ++y) {
            unsigned cell = (unsigned)(view->bounds.low.y + y) * W2D_MAP_WIDTH + view->bounds.low.x + x;
            /* At the southeast map edge DOS initializes the ninth strip from
             * the beginning of the adjacent army bank, before cropping terrain. */
            unsigned cells = W2D_MAP_WIDTH * W2D_MAP_HEIGHT;
            unsigned owner = cell < cells ? view->tiles[2u*cell+1] & 15 :
                ((const uint8_t *)world->map->armies)[2u*(cell-cells)+1] & 15;
            uint8_t *square = display->squares[x][y];
            square[0] = 1;
            square[1] = (uint8_t)(default_unit[owner < 8 ? owner : 8] << 2);
        }
    }
    display->layers[0] = 1;
    display->layers[1] &= 0xfe;
}

static int unit_picture(const W2DMapContents *world, const W2DArmy *army)
{
    int unit = army->type;
    if (unit == 28 && read_word(world->state + 0x593 + 2 * (int8_t)army->bytes8to11[2]) == 1)
        ++unit;
    return unit;
}

void w2d_constructArmyDisplayData(const W2DMapViewport *view, const W2DMapContents *world, W2DMapDisplay *display)
{
    const W2DArmyMap *map = world->map;
    for (int i = map->army_count; i-- > 0;) {
        const W2DArmy *army = &map->armies[i];
        if (army->position.x < 0 || army->owner == -1) continue;
        uint8_t *square = visible_square(view,display,army->position);
        if (!square) continue;
        unsigned number = (((square[1] >> 7) | ((square[2] & 15) << 1)) + 1) & 31;
        unsigned side = army->owner == 15 ? 8 : (unsigned)army->owner;
        square[1] = (uint8_t)((square[1] & 0x7f) | number << 7);
        square[2] = (uint8_t)((side << 4) | number >> 1);
        unsigned shown = (square[1] >> 2) & 31;
        const int8_t *rank = (const int8_t *)world->state + 0x60b + 29 * side;
        if (rank[shown == 29 ? 28 : shown] < rank[army->type])
            square[1] = (uint8_t)((square[1] & 0x83) | unit_picture(world,army) << 2);
        unsigned cell = (unsigned)army->position.y * W2D_MAP_WIDTH + army->position.x;
        if ((army->flags & 0x1000) && !(view->tiles[2u*cell+1] & 0x80))
            square[1] = (uint8_t)((square[1] & 0x83) | 5 << 2);
        display->army_sides[side] = 1;
    }
    const W2DArmy *selected = map->selected;
    if (!selected) return;
    uint8_t *square = visible_square(view,display,selected->position);
    if (square) {
        int unit = selected->flags & 0x1000 ? 5 : unit_picture(world,selected);
        square[1] = (uint8_t)((square[1] & 0x83) | unit << 2);
        square[6] |= 0x10;
        square[2] = (uint8_t)((square[2] & 15) | (unsigned)selected->owner << 4);
    }
}

void w2d_constructItemDisplayData(const W2DMapViewport *view, const W2DMapContents *world, W2DMapDisplay *display)
{
    for (int i = 22; i-- > 0;) {
        const uint8_t *item = world->state + 0xcff + 29*i;
        if (item[0] != 1) continue;
        W2DPoint pos;
        pos.x = (int16_t)read_word(item+3);
        pos.y = (int16_t)read_word(item+5);
        uint8_t *square = visible_square(view,display,pos);
        if (!square) continue;
        if (view->roads[(unsigned)pos.y * W2D_MAP_WIDTH + pos.x] & 0x40) {
            square[3] = (uint8_t)((square[3] & 0xe0) | 1 | ((i & 15) << 1));
            display->layers[0] |= 0x40;
            /* The original uses the item slot here, even if several different
             * objects occupy the planted standard's square. */
            ((uint8_t *)display)[4+i] = 1;
        } else {
            square[3] |= 0x40;
            display->layers[0] |= 0x20;
        }
    }
}

void w2d_constructRouteDisplayData(const W2DMapViewport *view, const W2DMapContents *world, W2DMapDisplay *display)
{
    const W2DArmyRoute *route = &world->map->route;
    const W2DArmy *selected = world->map->selected;
    if (!world->show_route || !selected || route->length <= 0 || route->index >= route->length) return;
    for (int i = route->index; i < route->length - 1; ++i) {
        uint8_t *square = visible_square(view,display,route->points[i]);
        if (!square) continue;
        square[5] = (uint8_t)((square[5] & 0xcf) | (i < world->affordable ? 0x10 : 0x20));
        display->layers[0] |= 0x80;
    }
    uint8_t *square = visible_square(view,display,route->end);
    if (square) {
        unsigned unit = (unsigned)selected->type & 31;
        square[5] = (uint8_t)((square[5] & 0x7f) | 0x40 | unit << 7);
        square[6] = (uint8_t)((square[6] & 0xf0) | unit >> 1);
        display->layers[1] |= 1;
        store_word(display->tail,(int16_t)(route->end.x - view->bounds.low.x));
        store_word(display->tail+2,(int16_t)(route->end.y - view->bounds.low.y));
        store_word(display->tail+4,(int16_t)unit_picture(world,selected));
    }
}

void w2d_buildMapDisplay(W2DMapViewport *view, const W2DMapContents *world, W2DMapDisplay *display, W2DPoint center)
{
    store_word(display->center,center.x);
    store_word(display->center+2,center.y);
    w2d_initializeMapSquares(view,world,display);
    w2d_constructTerrainData(view,display);
    w2d_constructArmyDisplayData(view,world,display);
    w2d_constructItemDisplayData(view,world,display);
    w2d_constructRouteDisplayData(view,world,display);
}

void w2d_redrawMapDisplay(W2DMapViewport *view, const W2DMapContents *world, W2DPoint center,
                          W2DMapDisplay *current, W2DMapDisplay *previous, const W2DMapPainter *painter)
{
    w2d_buildMapDisplay(view,world,current,center);
    w2d_skipUnchangedMapSquares(current,previous);
    w2d_drawMapDisplay(current,view->hidden_map,painter);
    w2d_rememberMapDisplay(previous,current);
}
