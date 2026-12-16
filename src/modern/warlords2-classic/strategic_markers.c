/* Lane 2: strategic map marker wrappers (828e:07bf, 07f0, 0806, 0837, 0868, 0899, 08b3). */
#include <stddef.h>

#include "block_hooks.h"
#include "in_game_lanes.h"
#include "strategic_markers.h"

/* The planar blitters: original callees in the compare build, the native bridge in the game. */
W2C_CALLEE_HOOK(void, w2c_blitStrategicMarker4x4Planar, (int16_t x, int16_t y, int16_t color))
W2C_CALLEE_HOOK(void, w2c_blitStrategicBox8x8Planar, (int16_t x, int16_t y, int16_t color))

static W2cStrategicBlitSink markerSink, boxSink;

void w2c_setStrategicBlitSinks(W2cStrategicBlitSink marker4x4, W2cStrategicBlitSink box8x8)
{
    markerSink = marker4x4;
    boxSink = box8x8;
}

void w2c_blitStrategicMarker4x4Planar(int16_t x, int16_t y, int16_t color)
{
    if (markerSink)
        markerSink(x, y, color);
}

void w2c_blitStrategicBox8x8Planar(int16_t x, int16_t y, int16_t color)
{
    if (boxSink)
        boxSink(x, y, color);
}

static int16_t word16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at & 0xffff] | block[(at + 1) & 0xffff] << 8);
}

/* A city's x and y are the first two words of its 0x41-byte row, a site's the first two of its 0x1f-byte row. */
static int16_t cityX(const uint8_t *cities, int16_t city)
{
    return word16(cities, (uint16_t)(city * 0x41));
}

static int16_t cityY(const uint8_t *cities, int16_t city)
{
    return word16(cities, (uint16_t)(city * 0x41 + 2));
}

static int16_t siteX(const uint8_t *sites, int16_t site)
{
    return word16(sites, (uint16_t)(site * 0x1f));
}

static int16_t siteY(const uint8_t *sites, int16_t site)
{
    return word16(sites, (uint16_t)(site * 0x1f + 2));
}

void w2c_drawCityMarker4x4Block(int16_t city, int16_t color, const uint8_t *cities)
{
    W2C_CALL(w2c_blitStrategicMarker4x4Planar)(cityX(cities, city), cityY(cities, city), color);
}

void w2c_drawTileMarker4x4(int16_t x, int16_t y, int16_t color)
{
    W2C_CALL(w2c_blitStrategicMarker4x4Planar)(x, y, color);
}

void w2c_drawSiteMarker4x4Block(int16_t site, int16_t color, const uint8_t *sites)
{
    W2C_CALL(w2c_blitStrategicMarker4x4Planar)(siteX(sites, site), siteY(sites, site), color);
}

void w2c_drawCityHighlightBox8x8Block(int16_t city, int16_t color, const uint8_t *cities)
{
    W2C_CALL(w2c_blitStrategicBox8x8Planar)(cityX(cities, city), cityY(cities, city), color);
}

void w2c_drawSiteHighlightBox8x8Block(int16_t site, int16_t color, const uint8_t *sites)
{
    W2C_CALL(w2c_blitStrategicBox8x8Planar)(siteX(sites, site), siteY(sites, site), color);
}

void w2c_drawPointMarker4x4(const int16_t *point, int16_t color)
{
    W2C_CALL(w2c_blitStrategicMarker4x4Planar)(point[0], point[1], color);
}

void w2c_drawPointHighlightBox8x8(const int16_t *point, int16_t color)
{
    W2C_CALL(w2c_blitStrategicBox8x8Planar)(point[0], point[1], color);
}

/* Entry points of in_game_lanes.h: the live cities and sites are w2c_game's (the compare build has none). */
#ifdef W2C_LANE2_IMPL
#ifndef W2C_COMPARE
#include "game_world.h"

void w2c_drawCityMarker4x4(int16_t city, int16_t color)
{
    if (city >= 0 && city < W2C_GAME_CITIES)
        w2c_drawTileMarker4x4(w2c_game.cities[city].position.x, w2c_game.cities[city].position.y, color);
}

void w2c_drawSiteMarker4x4(int16_t site, int16_t color)
{
    if (site >= 0 && site < W2C_GAME_SITES)
        w2c_drawTileMarker4x4(w2c_game.sites[site].position.x, w2c_game.sites[site].position.y, color);
}

void w2c_drawCityHighlightBox8x8(int16_t city, int16_t color)
{
    if (city >= 0 && city < W2C_GAME_CITIES) {
        int16_t at[2] = {w2c_game.cities[city].position.x, w2c_game.cities[city].position.y};
        w2c_drawPointHighlightBox8x8(at, color);
    }
}

void w2c_drawSiteHighlightBox8x8(int16_t site, int16_t color)
{
    if (site >= 0 && site < W2C_GAME_SITES) {
        int16_t at[2] = {w2c_game.sites[site].position.x, w2c_game.sites[site].position.y};
        w2c_drawPointHighlightBox8x8(at, color);
    }
}
#else
void w2c_drawCityMarker4x4(int16_t city, int16_t color)
{
    (void)city;
    (void)color;
}

void w2c_drawSiteMarker4x4(int16_t site, int16_t color)
{
    (void)site;
    (void)color;
}

void w2c_drawCityHighlightBox8x8(int16_t city, int16_t color)
{
    (void)city;
    (void)color;
}

void w2c_drawSiteHighlightBox8x8(int16_t site, int16_t color)
{
    (void)site;
    (void)color;
}
#endif
#endif
