#ifndef WARLORDS2_CLASSIC_MAP_DISPLAY_H
#define WARLORDS2_CLASSIC_MAP_DISPLAY_H

#include "search.h"
#include "army_orders.h"
#include "economy.h"

enum { W2C_VIEW_SIZE = 9, W2C_TILE_PIXELS = 40 };

/* DOS keeps both display buffers in this layout. Squares are column-major. */
typedef struct {
    W2cPoint center;
    uint16_t army_sides[9];
    uint8_t squares[W2C_VIEW_SIZE][W2C_VIEW_SIZE][8], layers[2];
    W2cPoint selected;
    int16_t selected_picture;
} W2cMapDisplay;

typedef struct {
    W2cPoint low, high;
    const uint16_t *tiles;
    /* The southeast edge reads the first army records in their original
     * 22-byte layout. Priorities contain nine side rows of 29 signed ranks. */
    const uint8_t *overlay, *army_bytes, *priorities;
    int16_t hidden, previous_view, hidden_count;
    uint8_t fog[W2C_VIEW_SIZE][W2C_VIEW_SIZE];
} W2cMapView;

void w2c_clearFogTiles(W2cMapView *view);
void w2c_updateFogTiles(W2cMapView *view, int16_t x, int16_t y);
void w2c_initializeMapSquares(const W2cMapView *view, W2cMapDisplay *display);
void w2c_constructTerrainData(W2cMapView *view, W2cMapDisplay *display);
typedef struct {
    const W2cSelectedArmy *armies, *selected;
    const W2cItem *items;
    const W2cRoutePreview *route;
    int16_t army_count;
} W2cMapActors;
void w2c_constructArmyData(const W2cMapView *, const W2cMapActors *, W2cMapDisplay *);
void w2c_constructItemData(const W2cMapView *, const W2cMapActors *, W2cMapDisplay *);
void w2c_constructMovePathData(const W2cMapView *, const W2cMapActors *, W2cMapDisplay *);
void w2c_buildMapDisplay(W2cMapView *, const W2cMapActors *, W2cMapDisplay *, W2cPoint center);
void w2c_rememberMapDisplay(W2cMapDisplay *previous, const W2cMapDisplay *current);
void w2c_invalidateMapDisplay(W2cMapDisplay *previous);

typedef enum {
    W2C_PIC_COVER,
    W2C_PIC_SCENERY0,
    W2C_PIC_SCENERY1,
    W2C_PIC_ROAD,
    W2C_PIC_ROAD_MASK,
    W2C_PIC_TRANSPORT,
    W2C_PIC_TRANSPORT_MASK,
    W2C_PIC_MARKERS,
    W2C_PIC_MARKER_MASK,
    W2C_PIC_FOG_MASK,
    W2C_PIC_ARMY0 = 16,
    W2C_PIC_ARMY_MASK0 = 32
} W2cMapPictureId;

typedef struct {
    void *context;
    void (*prepare)(void *, int resource);
    void (*copy_tile)(void *, int picture, int sx, int sy, int x, int y);
    void (*overlay)(void *, int picture, int sx, int sy, int width, int height, int x, int y, int mask,
                    int mask_x, int mask_y);
    void (*army)(void *, int side, int type, int count, int column, int row);
    void (*fog)(void *, int x, int y, int mask_x, int mask_y);
    void (*scroll)(void *, int sx, int sy, int width, int height, int x, int y);
} W2cMapPainter;

void w2c_drawMapDisplay(W2cSearchEdition edition, const W2cMapDisplay *display, int hidden,
                        int16_t *refresh_pictures, const W2cMapPainter *painter);
int16_t w2c_mapScrollDirection(W2cPoint from, W2cPoint to);
void w2c_scrollMapDisplay(W2cMapDisplay *previous, unsigned direction, const W2cMapPainter *painter);
void w2c_skipUnchangedMapSquares(W2cMapDisplay *current, W2cMapDisplay *previous,
                                 const W2cMapPainter *painter);
void w2c_redrawMapDisplay(W2cSearchEdition, W2cMapView *, const W2cMapActors *, W2cPoint center,
                          W2cMapDisplay *current, W2cMapDisplay *previous, int16_t *refresh_pictures,
                          const W2cMapPainter *);
#endif
