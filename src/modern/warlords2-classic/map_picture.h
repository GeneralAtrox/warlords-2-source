#ifndef WARLORDS2_CLASSIC_MAP_PICTURE_H
#define WARLORDS2_CLASSIC_MAP_PICTURE_H

#include <stdint.h>
#include <stdio.h>
#include "search.h"

typedef struct {
    uint16_t width, height, stride;
    uint8_t *planes[4];
} W2cPicture;

/* Initialise a picture to zero before its first allocation. Loads replace
 * its planes only after the new file has decoded completely. */
int w2c_createPicture(W2cPicture *picture, uint16_t width, uint16_t height);
void w2c_releasePicture(W2cPicture *picture);
int w2c_decodePicturePlanes(FILE *file, W2cPicture *picture);
int w2c_loadPackedPicture(W2cPicture *picture, const char *path);

/* The map painter calls this for a 40 by 40 tile with EGA planar byte alignment. */
void w2c_copyMapTile(W2cSearchEdition edition, const W2cPicture *sheet, int sx, int sy,
                     W2cPicture *view, int dx, int dy);

typedef struct {
    uint8_t colors[16][3];
} W2cMapPalette;

int w2c_readPaletteFile(FILE *file, int16_t components[3][16]);
int w2c_setGamePalette(const char *install, int terrain, int mode,
                       void (*set_color)(void *, int, uint8_t, uint8_t, uint8_t), void *context);
int w2c_loadMapPalette(W2cMapPalette *palette, const char *install, int terrain);
/* A 16-entry .PAL file as VGA DAC values (0-63), entry for entry. */
int w2c_loadPaletteFile(const char *path, uint8_t rgb[16][3]);

#endif
