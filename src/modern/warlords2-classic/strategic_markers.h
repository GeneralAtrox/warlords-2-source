#ifndef WARLORDS2_CLASSIC_STRATEGIC_MARKERS_H
#define WARLORDS2_CLASSIC_STRATEGIC_MARKERS_H

#include <stdint.h>

/* Lane 2 rebuild of the strategic map's marker wrappers (828e:07bf .. 08b3). They hand map coordinates to the
   planar blitters 828e:08cd (4x4 marker) and 828e:099e (8x8 box), which the game replaces natively: the
   native bridge below forwards each blit to a sink the strategic map registers (NULL sinks draw nothing). */

typedef void (*W2cStrategicBlitSink)(int16_t x, int16_t y, int16_t color);

void w2c_setStrategicBlitSinks(W2cStrategicBlitSink marker4x4, W2cStrategicBlitSink box8x8);

/* The blitter names the wrappers call (W2C_CALLEE; in game builds these are the bridge). */
void w2c_blitStrategicMarker4x4Planar(int16_t x, int16_t y, int16_t color); /* 828e:08cd */
void w2c_blitStrategicBox8x8Planar(int16_t x, int16_t y, int16_t color);    /* 828e:099e */

/* Wrappers that take only coordinates. */
void w2c_drawTileMarker4x4(int16_t x, int16_t y, int16_t color);            /* 828e:07f0 */
void w2c_drawPointMarker4x4(const int16_t *point, int16_t color);           /* 828e:0899 */
void w2c_drawPointHighlightBox8x8(const int16_t *point, int16_t color);     /* 828e:08b3 */

/* Block forms: `cities` is the city table from abs:3c04:0x157d (0x41-byte rows, x then y words); `sites` the site
   table from abs:3c04:0x811 (0x1f-byte rows). */
void w2c_drawCityMarker4x4Block(int16_t city, int16_t color, const uint8_t *cities);         /* 828e:07bf */
void w2c_drawSiteMarker4x4Block(int16_t site, int16_t color, const uint8_t *sites);          /* 828e:0806 */
void w2c_drawCityHighlightBox8x8Block(int16_t city, int16_t color, const uint8_t *cities);   /* 828e:0837 */
void w2c_drawSiteHighlightBox8x8Block(int16_t site, int16_t color, const uint8_t *sites);    /* 828e:0868 */

#endif
