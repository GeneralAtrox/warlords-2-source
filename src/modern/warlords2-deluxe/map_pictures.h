#ifndef WARLORDS2_DELUXE_MAP_PICTURES_H
#define WARLORDS2_DELUXE_MAP_PICTURES_H

#include "map_display.h"
#include <stdio.h>

typedef struct {
    uint8_t colors[256][3], attributes[256];
} W2DDisplayPalette;

/* Read a palette resource from the installed DATA/W2.FGI. DOS returns 25
 * when the requested resource is missing and leaves the active palette alone. */
int16_t w2d_xSetPal(FILE *archive, int16_t id, W2DDisplayPalette *palette);
int16_t w2d_loadGamePalette(const char *install, int16_t id, W2DDisplayPalette *palette);

typedef struct {
    uint8_t *pixels;
    int16_t width, height;
} W2DIndexedPicture;

typedef struct {
    W2DIndexedPicture pictures[167];
    W2DDisplayPalette palette;
} W2DMapPictures;

void w2d_drawMapArmyStack(const W2DMapPainter *painter, int16_t destination,
                          int16_t side, int16_t unit, int16_t count, int16_t col, int16_t row);
int w2d_rebuildCityPictures(W2DMapPictures *bank, const char *install,
                            const char *terrain, const char *city);
W2DMapPainter w2d_mapPicturePainter(W2DMapPictures *pictures);
void w2d_freeMapPictures(W2DMapPictures *pictures);
/* Start with a zero-initialized bank. Each allocated picture belongs to the
 * bank until w2d_freeMapPictures or the next load. */
int w2d_loadMapPictures(W2DMapPictures *pictures, const char *install,
                        const char *scenario, const char *terrain, const char *army);
#endif
