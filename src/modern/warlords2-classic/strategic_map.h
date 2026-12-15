#ifndef WARLORDS2_CLASSIC_STRATEGIC_MAP_H
#define WARLORDS2_CLASSIC_STRATEGIC_MAP_H

#include "movement.h"
#include "ui_kit.h"
#include <stdint.h>

/* The strategic map, the whole world at two pixels a tile, right of the
 * tactical map (WARLORD2.EXE 1.02 overlays 834b and 8961). */

enum {
    W2C_STRATEGIC_W = 224, W2C_STRATEGIC_H = 312, W2C_STRATEGIC_X = 400, W2C_STRATEGIC_Y = 30,
    W2C_MAPCOLOR_BYTES = 1200
};

/* 834b:2a11: TERRAIN<n>\MAPCOLOR.DAT. Four 256-byte tables (a tile's top
 * left, top right, bottom left and bottom right pixel, DS 5e92, 5e8e, 5e8a,
 * 5e86), three 16-word colour maps (DS 5e72, 5e6e, 5e6a) and four 20-byte
 * road tables (DS 5e82, 5e7e, 5e7a, 5e76). The tail stays zero: a road
 * index past its table reads on, as the original's does. */
typedef struct {
    uint8_t bytes[W2C_MAPCOLOR_BYTES + 32];
} W2cMapColors;

int w2c_loadMapColors(W2cMapColors *colors, const char *install, int terrain);
/* 834b:232b's picture (DS 581d) from the map words and the road overlay,
 * colour map set (3c04:0x161; 0 for any value but 1 and 2). Water tiles
 * (0x50-0x5f) take its noise bytes, dice(3, 1, 1), which is always 4: the
 * dice themselves are drawn by the Creating screen (creating_map.c). */
void w2c_buildStrategicMap(const W2cMapColors *colors, int16_t set, const uint16_t *tiles,
                           const uint8_t *overlay, uint8_t *pixels);
/* 834b:0000(1, 1, NULL) on the game screen: the picture (through the
 * explored tiles when the map is hidden), the city markers (834b:0ed7,
 * none selected) and the view box (8961:0698) around the 9 by 9 view at
 * centre. Nothing is drawn while a computer side plays a hidden map. */
void w2c_drawStrategicMap(W2cUi *ui, const uint8_t *pixels, W2cPoint centre);

#endif
