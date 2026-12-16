#ifndef WARLORDS2_CLASSIC_RANDOM_MAP_H
#define WARLORDS2_CLASSIC_RANDOM_MAP_H
#include "in_game_lanes.h"
#include "image_bridge.h"
#include "pilot_a.h"
#include "pilot_b.h"
#include "pilot_d.h"
#include "pilot_g.h"
#include "pilot_i.h"
#include "pilot_p.h"

enum {
    RM_WIDTH = 112, RM_HEIGHT = 156, RM_CELLS = 112 * 156,
    RM_TILES = 0x6120, RM_BYTES = 0xa560, RM_DIRECTIONS = 0xbc,
    RM_WATER = 2, RM_SHORE = 3, RM_FOREST = 4, RM_HILL = 5,
    RM_MOUNTAIN = 6, RM_PLAIN = 7, RM_MARSH = 8
};

/* DOS uses the same three blocks for all the terrain passes. The workspace
   has a 16-bit offset space. The final row ends at the end of RANDOM.DAT,
   but several neighbourhood reads go one row beyond it. */
typedef struct {
    W2cRandom *rng;
    uint8_t *ws;
    const uint8_t *preview;
    const uint8_t *flags;
} W2cTerrainPass;

static inline int rmSame(W2cPoint a, W2cPoint b)
{
    return a.x == b.x && a.y == b.y;
}

static inline W2cPoint rmOffset(W2cPoint p, W2cPoint step, int n)
{
    p.x = (int16_t)(p.x + step.x * n);
    p.y = (int16_t)(p.y + step.y * n);
    return p;
}

static inline W2cPoint rmDelta(const uint8_t *ws, int i)
{
    return w2c_bridgePoint(ws, (unsigned)(RM_DIRECTIONS + i * 4));
}

static inline int rmIndex(const uint8_t *ws, W2cPoint d)
{
    int result = -1;
    for (int i = 0; i < 8; ++i)
        if (rmSame(d, rmDelta(ws, i))) result = i;
    return result;
}

static inline uint8_t *rmCell(uint8_t *ws, W2cPoint p)
{
    return ws + (uint16_t)(RM_TILES + p.y * RM_WIDTH + p.x);
}

static inline void rmPaint(W2cTerrainPass *t, W2cPoint p, uint8_t tile)
{
    *rmCell(t->ws, p) = tile;
    if ((unsigned)p.x < RM_WIDTH && (unsigned)p.y < RM_HEIGHT)
        w2c_drawMiniMapCell(p.x, p.y, t->preview, t->flags, t->ws);
}

void w2c_giveDirection(int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t *step);
W2cPoint w2c_rmDirection(W2cPoint a, W2cPoint b);
W2cPoint w2c_rmCrookedStep(W2cTerrainPass *t, W2cPoint a, W2cPoint b, W2cPoint *last);
void w2c_createCoast(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags);
void w2c_createHills(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags);
void w2c_createValleys(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags);
void w2c_createRivers(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags);
void w2c_createExtraChannels(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, int16_t count);
void w2c_createForest(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags, int16_t di);
void w2c_createMarsh(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags);
typedef struct {
    const char *install;
    const char *scenario;  /* Folder of the template selected by setup. NULL selects Erythea. */
    int terrain, allies;
    void *user;
    void (*progress)(void *user, int16_t percent);
    void (*pixel)(void *user, int16_t x, int16_t y, int16_t colour);
    void (*road_marker)(void *user, int16_t x, int16_t y, int16_t kind, int16_t colour);
} W2cRandomMapHost;

typedef struct {
    W2cTerrainPass pass;
    W2cRandomMapHost host;
    uint8_t workspace[65536], preview[2], flags[RM_CELLS], map[2 * RM_CELLS];
    uint8_t scenario[12001], types[29 * 62], traits[29 * 6];
    uint8_t signs[2 + 70 * 104];
    int16_t colour, water;
    int success;
} W2cRandomWorld;

enum { RM_SIDES = 0x185, RM_CLASSES = 0x710, RM_SITES = 0x811, RM_COUNT = 0x157b, RM_CITIES = 0x157d };

/* Setup supplies the four resolved positions (water, hills, cities, forest).
   Returns 1 after all six files in install/RANDOM have been written.
   Callbacks run synchronously, while the four-word DOS entry has its host. */
int w2c_generateRandomMapFiles(const W2cRandomMapHost *host, W2cRandom *rng, const int16_t sliders[4]);
void w2c_setupRandomCityLocations(W2cRandom *r, uint8_t *ws, uint8_t *count, uint8_t *traits,
                                  uint8_t **types, uint8_t **locked, const uint8_t *on, const uint8_t *flags);
void w2c_populateNeutralCityDefenders(W2cRandomWorld *w);
void w2c_setupRandomSides(W2cRandom *r, uint8_t *ws, uint8_t *scenario, uint8_t *map);
void w2c_configureRandomCities(W2cRandom *r, uint8_t *ws, uint8_t *scenario, uint8_t *nearby,
                               const uint8_t *traits, const int16_t *allies, uint8_t **handle, uint8_t **locked);
void w2c_setupRandomRuinsSitesAndRoads(W2cRandomWorld *w);
void w2c_smoothRandomMapTerrain(W2cRandom *r, uint8_t *ws, const uint8_t *on, const uint8_t *flags,
                                uint8_t *map, const uint8_t *sites);
int w2c_copyTemplateScenarioFile(W2cRandomWorld *w);
int w2c_writeRandomMapFile(W2cRandomWorld *w);
int w2c_writeRandomScenarioFile(W2cRandomWorld *w);
int w2c_writeRandomSignpostsFile(W2cRandomWorld *w);
#endif
