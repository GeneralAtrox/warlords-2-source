#include "map_display.h"
#include "new_world.h"
#include <stddef.h>
#include <string.h>

void w2c_clearFogTiles(W2cMapView *view)
{
    memset(view->fog, 255, sizeof(view->fog));
}

static uint8_t fog_sprite(unsigned mask)
{
    static const uint8_t sprites[16] = {255, 10, 3, 12, 4, 13, 8, 9, 11, 1, 6, 2, 5, 0, 7, 14};
    unsigned corners = ((mask & 7) == 7) | (((mask & 28) == 28) << 1) | (((mask & 112) == 112) << 2) |
                       (((mask & 193) == 193) << 3);
    return sprites[corners];
}

void w2c_updateFogTiles(W2cMapView *view, int16_t x, int16_t y)
{
    if (!view->hidden)
        return;
    view->hidden_count = 0;
    int left = x < 0 ? view->low.x : x, right = x < 0 ? view->high.x : x;
    int top = y < 0 ? view->low.y : y, bottom = y < 0 ? view->high.y : y;
    for (int col = left; col <= right; ++col) {
        for (int row = top; row <= bottom; ++row) {
            uint8_t sprite = 255;
            if (!(view->overlay[(unsigned)row * W2C_MAP_WIDTH + col] & (view->previous_view ? 128 : 32))) {
                W2cPoint cell = {0, 0};
                cell.x = (int16_t)col;
                cell.y = (int16_t)row;
                sprite = fog_sprite(w2c_hiddenNeighbourMask(view->overlay, cell, view->previous_view));
                ++view->hidden_count;
            }
            view->fog[col - view->low.x][row - view->low.y] = sprite;
        }
    }
}

void w2c_initializeMapSquares(const W2cMapView *view, W2cMapDisplay *display)
{
    uint8_t default_unit[9] = {0};
    for (int side = 0; side < 9; ++side) {
        for (int unit = 0; unit < 29; ++unit) {
            if (view->priorities[29 * side + unit] == 0) {
                default_unit[side] = (uint8_t)unit;
                break;
            }
        }
    }
    memset(display->army_sides, 0, sizeof(display->army_sides));
    memset(display->squares, 0, sizeof(display->squares));
    for (int x = 0; x < 9; ++x) {
        for (int y = 0; y < 9; ++y) {
            unsigned pos = (view->low.y + y) * W2C_MAP_WIDTH + view->low.x + x;
            /* The original fills all nine strips, including the start of the
             * adjacent army bank when the view crosses the southern edge. */
            unsigned cells = W2C_MAP_WIDTH * W2C_MAP_HEIGHT;
            unsigned owner =
                (pos < cells ? view->tiles[pos] >> 8 : view->army_bytes[(pos - cells) * 2 + 1]) & 15;
            uint8_t *square = display->squares[x][y];
            square[0] = 1;
            square[1] = (uint8_t)(default_unit[owner < 8 ? owner : 8] << 2);
        }
    }
    display->layers[0] = 1;
    display->layers[1] &= 0xfe;
}

void w2c_constructTerrainData(W2cMapView *view, W2cMapDisplay *display)
{
    w2c_updateFogTiles(view, -1, -1);
    for (int x = view->low.x; x <= view->high.x; ++x) {
        for (int y = view->low.y; y <= view->high.y; ++y) {
            unsigned pos = (unsigned)y * W2C_MAP_WIDTH + x;
            unsigned terrain = view->tiles[pos], index = terrain & 255;
            uint8_t *s = display->squares[x - view->low.x][y - view->low.y];
            if (index >= 96) {
                index -= 96;
                s[0] |= 2;
                display->layers[0] |= 2;
            }
            s[0] = (uint8_t)((s[0] & 3) | (index << 2));
            s[1] = (uint8_t)((s[1] & 0xfc) | (index >> 6));
            if (terrain & 0x8000) {
                s[3] |= 0x20;
                display->layers[0] |= 0x10;
            }
            if (terrain & 0x2000) {
                s[5] |= 8;
                display->layers[0] |= 4;
            }
            unsigned road = view->overlay[pos] & 31;
            if (road) {
                --road;
                s[4] = (uint8_t)((s[4] & 31) | 0x20 | (road << 6));
                s[5] = (uint8_t)((s[5] & 0xf8) | (road >> 2));
                display->layers[0] |= 8;
            }
            unsigned fog = view->fog[x - view->low.x][y - view->low.y];
            if (fog < 128) {
                s[3] |= 0x80;
                s[4] = (uint8_t)((s[4] & 0xe0) | (fog & 31));
            }
        }
    }
}

static uint8_t *map_square(const W2cMapView *view, W2cMapDisplay *display, W2cPoint pos)
{
    if (pos.x < view->low.x || pos.y < view->low.y || pos.x > view->high.x || pos.y > view->high.y)
        return NULL;
    return display->squares[pos.x - view->low.x][pos.y - view->low.y];
}

void w2c_constructArmyData(const W2cMapView *view, const W2cMapActors *actors, W2cMapDisplay *display)
{
    for (int i = actors->army_count; i-- > 0;) {
        const W2cSelectedArmy *army = &actors->armies[i];
        if (army->position.x < 0 || army->owner == 255)
            continue;
        uint8_t *s = map_square(view, display, army->position);
        if (!s)
            continue;
        unsigned number = (((s[1] >> 7) | ((s[2] & 15) << 1)) + 1) & 31;
        unsigned side = army->owner == 15 ? 8 : army->owner;
        s[1] = (uint8_t)((s[1] & 0x7f) | (number << 7));
        s[2] = (uint8_t)((side << 4) | (number >> 1));
        unsigned shown = (s[1] >> 2) & 31;
        const int8_t *rank = (const int8_t *)view->priorities + 29 * side;
        if (rank[shown] < rank[army->type])
            s[1] = (uint8_t)((s[1] & 0x83) | (army->type << 2));
        unsigned pos = (unsigned)army->position.y * W2C_MAP_WIDTH + army->position.x;
        if ((army->flags & 0x1000) && !(view->tiles[pos] & 0x8000))
            s[1] = (uint8_t)((s[1] & 0x83) | (5 << 2));
        display->army_sides[side] = 1;
    }
    if (actors->selected) {
        const W2cSelectedArmy *army = actors->selected;
        uint8_t *s = map_square(view, display, army->position);
        if (s) {
            int type = (army->flags & 0x1000) ? 5 : army->type;
            s[1] = (uint8_t)((s[1] & 0x83) | (type << 2));
            s[6] |= 0x10;
            s[2] = (uint8_t)((s[2] & 15) | (army->owner << 4));
        }
    }
}

void w2c_constructItemData(const W2cMapView *view, const W2cMapActors *actors, W2cMapDisplay *display)
{
    for (int i = 22; i-- > 0;) {
        const W2cItem *item = &actors->items[i];
        if (item->location != 1)
            continue;
        W2cPoint pos;
        pos.x = item->x;
        pos.y = item->y;
        uint8_t *s = map_square(view, display, pos);
        if (!s)
            continue;
        if (view->overlay[(unsigned)pos.y * W2C_MAP_WIDTH + pos.x] & 0x40) {
            s[3] = (uint8_t)((s[3] & 0xe0) | 1 | ((i & 15) << 1));
            display->layers[0] |= 0x40;
            /* DOS uses the item slot as a word index. Multiple items at a
             * planted standard can reach past the nine side flags. */
            uint8_t *slot = (uint8_t *)display + 4 + i * 2;
            slot[0] = 1;
            slot[1] = 0;
        } else {
            s[3] |= 0x40;
            display->layers[0] |= 0x20;
        }
    }
}

void w2c_constructMovePathData(const W2cMapView *view, const W2cMapActors *actors, W2cMapDisplay *display)
{
    const W2cRoutePreview *route = actors->route;
    if (!actors->selected || route->count <= 0 || route->cursor >= route->count)
        return;
    for (int i = route->cursor; i < route->count - 1; ++i) {
        uint8_t *s = map_square(view, display, route->points[i]);
        if (s) {
            s[5] = (uint8_t)((s[5] & 0xcf) | (i < route->affordable ? 0x10 : 0x20));
            display->layers[0] |= 0x80;
        }
    }
    uint8_t *s = map_square(view, display, route->endpoint);
    if (s) {
        unsigned type = actors->selected->type & 31;
        s[5] = (uint8_t)((s[5] & 0x7f) | 0x40 | (type << 7));
        s[6] = (uint8_t)((s[6] & 0xf0) | (type >> 1));
        display->layers[1] |= 1;
        display->selected.x = route->endpoint.x - view->low.x;
        display->selected.y = route->endpoint.y - view->low.y;
        display->selected_picture = (int8_t)actors->selected->type;
    }
}

void w2c_buildMapDisplay(W2cMapView *view, const W2cMapActors *actors, W2cMapDisplay *display,
                         W2cPoint center)
{
    display->center = center;
    w2c_initializeMapSquares(view, display);
    w2c_constructTerrainData(view, display);
    w2c_constructArmyData(view, actors, display);
    w2c_constructItemData(view, actors, display);
    w2c_constructMovePathData(view, actors, display);
}

void w2c_rememberMapDisplay(W2cMapDisplay *previous, const W2cMapDisplay *current)
{
    *previous = *current;
    previous->layers[0] |= 1;
    for (int x = 0; x < 9; ++x)
        for (int y = 0; y < 9; ++y)
            previous->squares[x][y][0] |= 1;
}

void w2c_invalidateMapDisplay(W2cMapDisplay *previous)
{
    previous->layers[0] &= 0xfe;
}

typedef struct {
    uint8_t x, y;
} MapCell;

int16_t w2c_mapScrollDirection(W2cPoint from, W2cPoint to)
{
    if (from.x == to.x && from.y == to.y)
        return 0;
    return w2c_lordsDirection(from.x, from.y, to.x, to.y);
}

void w2c_scrollMapDisplay(W2cMapDisplay *previous, unsigned direction, const W2cMapPainter *painter)
{
    static const int8_t offset_x[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t offset_y[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    if (!(previous->layers[0] & 1) || direction >= 8)
        return;
    int dx = offset_x[direction], dy = offset_y[direction];
    int source_y = dy < 0, target_y = dy > 0;
    int rows = dy ? 8 : 9;
    for (int i = 0; i < 9; ++i) {
        int x = dx > 0 ? 8 - i : i, source_x = x - dx;
        if (source_x >= 0 && source_x < 9) {
            /* Northwest copies nine rows before invalidating the exposed
             * strip. Its last read reaches the two layer bytes and six tail
             * bytes of the saved display. Address the complete DOS record. */
            size_t size = (size_t)(direction == 7 ? 9 : rows) * sizeof(previous->squares[0][0]);
            const uint8_t *source =
                (const uint8_t *)previous + offsetof(W2cMapDisplay, squares) + (source_x * 9 + source_y) * 8;
            memmove(previous->squares[x][target_y], source, size);
            if (dy)
                previous->squares[x][dy > 0 ? 0 : 8][0] &= 0xfe;
        } else {
            for (int y = 0; y < 9; ++y)
                previous->squares[x][y][0] &= 0xfe;
        }
    }
    /* The EGA copy runs forwards. Downward and rightward shifts use strips
     * in reverse order so unread pixels survive an in-place scroll. */
    int width = dx ? 320 : 360, height = dy ? 320 : 360;
    if (direction == 2 || direction == 3) {
        for (int x = 8; x > 0; --x)
            painter->scroll(painter->context, (x - 1) * 40, 0, 40, height, x * 40, target_y * 40);
    } else if (direction == 4 || direction == 5) {
        for (int y = 8; y > 0; --y)
            painter->scroll(painter->context, (dx < 0) * 40, (y - 1) * 40, width, 40, 0, y * 40);
    } else {
        painter->scroll(painter->context, (dx < 0) * 40, source_y * 40, width, height, (dx > 0) * 40,
                        target_y * 40);
    }
}

static int within_scroll_step(int16_t a, int16_t b)
{
    /* DOS computes signed 16-bit ABS. The wrapped -32768 also passes. */
    uint16_t distance = (uint16_t)((uint16_t)a - (uint16_t)b);
    return distance <= 1 || distance == 65535 || distance == 32768;
}

void w2c_skipUnchangedMapSquares(W2cMapDisplay *current, W2cMapDisplay *previous,
                                 const W2cMapPainter *painter)
{
    if (!(previous->layers[0] & 1))
        return;
    W2cPoint now = current->center, old = previous->center;
    if (now.x != old.x || now.y != old.y) {
        if (!within_scroll_step(old.x, now.x) || !within_scroll_step(old.y, now.y))
            return;
        w2c_scrollMapDisplay(previous, w2c_mapScrollDirection(now, old), painter);
    }
    for (int x = 0; x < 9; ++x) {
        for (int y = 0; y < 9; ++y) {
            uint8_t *cell = current->squares[x][y];
            const uint8_t *saved = previous->squares[x][y];
            if ((saved[0] & 1) && memcmp(saved, cell, 8) == 0)
                cell[0] &= 0xfe;
        }
    }
}

void w2c_drawMapDisplay(W2cSearchEdition edition, const W2cMapDisplay *display, int hidden,
                        int16_t *refresh_pictures, const W2cMapPainter *painter)
{
    void *ctx = painter->context;
    if (*refresh_pictures) {
        *refresh_pictures = 0;
        painter->prepare(ctx, 26);
        painter->prepare(ctx, 27);
        for (int i = 16; i < 25; ++i)
            painter->prepare(ctx, i);
        painter->prepare(ctx, 42);
        painter->prepare(ctx, 41);
    }
    painter->prepare(ctx, 9);
    MapCell dirty[81];
    int count = 0;
    for (int x = 0; x < 9; ++x) {
        for (int y = 0; y < 9; ++y) {
            const uint8_t *s = display->squares[x][y];
            if (!(s[0] & 1))
                continue;
            if ((s[4] & 31) == 14) {
                painter->copy_tile(ctx, W2C_PIC_COVER, 0, 0, 40 * x, 40 * y);
            } else {
                dirty[count].x = (uint8_t)x;
                dirty[count++].y = (uint8_t)y;
            }
        }
    }
    for (int sheet = 0; sheet < 2; ++sheet) {
        if (sheet && !(display->layers[0] & 2))
            continue;
        for (int i = 0; i < count; ++i) {
            int x = dirty[i].x, y = dirty[i].y;
            const uint8_t *s = display->squares[x][y];
            if (((s[0] >> 1) & 1) != sheet)
                continue;
            int tile = (s[0] >> 2) | ((s[1] & 3) << 6);
            painter->copy_tile(ctx, W2C_PIC_SCENERY0 + sheet, (tile % 16) * 40, ((tile % 96) / 16) * 40,
                               40 * x, 40 * y);
        }
    }
    /* The original finishes a layer across the entire view before starting
     * the next one. Some masked road pieces cross the right edge of a tile. */
    static const uint8_t layer_order[] = {8, 16, 4, 32, 64};
    for (unsigned pass = 0; pass < sizeof(layer_order); ++pass) {
        int layer = layer_order[pass];
        if (!(display->layers[0] & layer))
            continue;
        for (int i = 0; i < count; ++i) {
            int x = dirty[i].x, y = dirty[i].y;
            const uint8_t *s = display->squares[x][y];
            int sx, sy, w, h, pic, mask;
            if (layer == 8 || layer == 4) {
                if (layer == 8) {
                    if (!(s[4] & 0x20))
                        continue;
                    int road = (s[4] >> 6) | ((s[5] & 7) << 2);
                    sx = (road % 13) * 48;
                    sy = (road / 13) * 40;
                } else {
                    if (!(s[5] & 8))
                        continue;
                    sx = 192 + (s[2] >> 4) * 48;
                    sy = 40;
                }
                w = 48;
                h = 40;
                pic = W2C_PIC_ROAD;
                mask = W2C_PIC_ROAD_MASK;
            } else if (layer == 64) {
                if (!(s[3] & 1))
                    continue;
                int side = (s[3] >> 1) & 15;
                sx = 416;
                sy = 29;
                w = 32;
                h = 29;
                pic = W2C_PIC_ARMY0 + side;
                mask = W2C_PIC_ARMY_MASK0 + (edition == W2C_CLASSIC_111 ? side : 0);
            } else {
                if (!(s[3] & (layer == 16 ? 0x20 : 0x40)))
                    continue;
                sx = layer == 16 ? 0 : 64;
                sy = 0;
                w = 32;
                h = 29;
                pic = W2C_PIC_TRANSPORT;
                mask = W2C_PIC_TRANSPORT_MASK;
            }
            painter->overlay(ctx, pic, sx, sy, w, h, x * 40, y * 40, mask, sx, sy);
        }
    }
    for (int side = 0; side < 9; ++side) {
        if (!display->army_sides[side])
            continue;
        for (int i = 0; i < count; ++i) {
            int x = dirty[i].x, y = dirty[i].y;
            const uint8_t *s = display->squares[x][y];
            int number = (s[1] >> 7) | ((s[2] & 15) << 1);
            if (number && (s[2] >> 4) == side && (!(s[5] & 8) || (s[6] & 0x10)))
                painter->army(ctx, side, (s[1] >> 2) & 31, number, x, y);
        }
    }
    if (display->layers[0] & 0x80) {
        for (int i = 0; i < count; ++i) {
            int x = dirty[i].x, y = dirty[i].y;
            unsigned step = display->squares[x][y][5] & 0x30;
            if (step) {
                int sy = step == 0x10 ? 31 : 48;
                painter->overlay(ctx, W2C_PIC_MARKERS, 496, sy, 16, 14, x * 40 + 16, y * 40 + 13,
                                 W2C_PIC_MARKER_MASK, 496, sy);
            }
        }
    }
    if (display->layers[1] & 1) {
        int type = display->selected_picture, sx = (type % 16) * 32, sy = (type / 16) * 29;
        painter->overlay(ctx, W2C_PIC_MARKERS, sx, sy, 32, 29, display->selected.x * 40 + 8,
                         display->selected.y * 40 + 5, W2C_PIC_MARKER_MASK, sx, sy);
    }
    if (hidden) {
        for (int i = 0; i < count; ++i) {
            int x = dirty[i].x, y = dirty[i].y;
            const uint8_t *s = display->squares[x][y];
            if (s[3] & 0x80) {
                int fog = s[4] & 31;
                painter->fog(ctx, 40 * x, 40 * y, (fog % 7) * 48, (fog / 7) * 41);
            }
        }
    }
}

void w2c_redrawMapDisplay(W2cSearchEdition edition, W2cMapView *view, const W2cMapActors *actors,
                          W2cPoint center, W2cMapDisplay *current, W2cMapDisplay *previous,
                          int16_t *refresh_pictures, const W2cMapPainter *painter)
{
    w2c_buildMapDisplay(view, actors, current, center);
    w2c_skipUnchangedMapSquares(current, previous, painter);
    w2c_drawMapDisplay(edition, current, view->hidden, refresh_pictures, painter);
    w2c_rememberMapDisplay(previous, current);
}
