#ifndef WARLORDS2_DELUXE_MAP_DISPLAY_H
#define WARLORDS2_DELUXE_MAP_DISPLAY_H

#include "orders.h"

enum { W2D_VIEW_TILES = 9, W2D_TILE_PIXELS = 40, W2D_TERRAIN_PICTURE = 132 };

/* Both DOS display buffers contain 669 bytes. The eight-byte squares are
 * column-major, while terrain and roads on disk are row-major. */
typedef struct {
    uint8_t center[4], army_sides[9], squares[9][9][8], layers[2], tail[6];
} W2DMapDisplay;

typedef struct {
    W2DBounds bounds;
    const uint8_t *tiles, *roads;
    uint8_t hidden_map, visibility_bit, hidden_count, fog[9][9];
} W2DMapViewport;

/* A zero destination is the display. Other values are SAGE picture IDs. */
typedef void (*W2DTileBlit)(void *, int16_t picture, int16_t source_x, int16_t source_y,
                            int16_t width, int16_t height, int16_t destination,
                            int16_t x, int16_t y);
void w2d_drawTerrainTile(W2DTileBlit blit, void *context, int16_t tile, int16_t destination,
                         int16_t x, int16_t y);
uint8_t w2d_hiddenNeighborMask(const W2DMapViewport *view, int16_t x, int16_t y);
void w2d_clearFogTiles(W2DMapViewport *view);
void w2d_updateFogTiles(W2DMapViewport *view, int16_t x, int16_t y);
void w2d_constructTerrainData(W2DMapViewport *view, W2DMapDisplay *display);
void w2d_rememberMapDisplay(W2DMapDisplay *previous, const W2DMapDisplay *current);
void w2d_invalidateMapDisplay(W2DMapDisplay *previous);
void w2d_skipUnchangedMapSquares(W2DMapDisplay *current, const W2DMapDisplay *previous);

/* The DOS map bank stores 1,000 22-byte army records directly after the tiles.
 * state supplies the original game fields, including priorities and ground items. */
typedef struct {
    const uint8_t *state;
    const W2DArmyMap *map;
    int16_t affordable, show_route;
} W2DMapContents;
void w2d_initializeMapSquares(const W2DMapViewport *, const W2DMapContents *, W2DMapDisplay *);
void w2d_constructArmyDisplayData(const W2DMapViewport *, const W2DMapContents *, W2DMapDisplay *);
void w2d_constructItemDisplayData(const W2DMapViewport *, const W2DMapContents *, W2DMapDisplay *);
void w2d_constructRouteDisplayData(const W2DMapViewport *, const W2DMapContents *, W2DMapDisplay *);
void w2d_buildMapDisplay(W2DMapViewport *, const W2DMapContents *, W2DMapDisplay *, W2DPoint center);

typedef struct {
    void *context;
    W2DTileBlit copy, overlay;
    void (*fill)(void *, int16_t picture, int16_t x1, int16_t y1,
                 int16_t x2, int16_t y2, int16_t color);
    void (*army)(void *, int16_t picture, int16_t side, int16_t unit,
                 int16_t count, int16_t x, int16_t y);
} W2DMapPainter;
void w2d_drawMapDisplay(const W2DMapDisplay *display, int hidden_map, const W2DMapPainter *painter);

void w2d_redrawMapDisplay(W2DMapViewport *, const W2DMapContents *, W2DPoint center,
                          W2DMapDisplay *current, W2DMapDisplay *previous, const W2DMapPainter *);

#endif
