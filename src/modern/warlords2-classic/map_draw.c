#include "map_display.h"

/* The draw half of the map view: paint the squares built by map_display.c. */

typedef struct {
    uint8_t x, y;
} MapCell;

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
