#include "random_map.h"
#include "pilot_c.h"
#include "pilot_q.h"
#include "pilot_r.h"
#include "pilot_z.h"
#include <stdio.h>
#include <stdlib.h>

/* The 1.02 entry has only four slider words. The setup caller supplies
   the installation, running random stream and drawing surface separately. */
static W2cRandomWorld *current;

#ifndef W2C_COMPARE
int16_t w2c_setDrawColour(int16_t colour)
{
    if (!current) return 0;
    int16_t old = current->colour;
    current->colour = colour;
    return old;
}

void w2c_plotDrawPixel(int16_t x, int16_t y)
{
    if (current && current->host.pixel)
        current->host.pixel(current->host.user, x, y, current->colour);
}

int16_t w2c_cityAtTileBlocks(int16_t x, int16_t y)
{
    return current ? w2c_getCityAtBlock(x, y, current->scenario + RM_COUNT) : -1;
}
#endif

/* Drawing remains with the caller's scroll renderer (creating_map.c). */
void w2c_updateRandomMapProgress(int16_t percent)
{
    if (current && current->host.progress) current->host.progress(current->host.user, percent);
}

/* 4fef:0014. The overlay's near calls resolve to 0a4b, 113d, 027c,
   and 10cf in that order in the relocated 1.02 image. */
static int w2c_populateRandomMapStructures(W2cRandomWorld *w)
{
    w2c_randomMapSettleTerrainFlags(w->pass.rng, w->workspace, w->flags, w->map, w->scenario + RM_CLASSES);
    w2c_updateRandomMapProgress(92);
    w2c_registerCityTilesFromMap(w->pass.rng, w->map, w->scenario + RM_COUNT, w->scenario + RM_CITIES);
    int count = w2c_bridgeWord(w->scenario, RM_COUNT);
    if (count < 8 || count > 100) return 0;
    w2c_setupRandomSides(w->pass.rng, w->workspace, w->scenario, w->map);
    w2c_updateRandomMapProgress(94);
    uint8_t nearby[10], *types = w->types, *locked = NULL;
    int16_t allies = (int16_t)w->host.allies;
    w2c_configureRandomCities(w->pass.rng, w->workspace, w->scenario, nearby, w->traits,
                              &allies, &types, &locked);
    w2c_updateRandomMapProgress(96);
    if (!w2c_writeRandomSignpostsFile(w)) return 0;
    w2c_updateRandomMapProgress(98);
    return w2c_writeRandomMapFile(w) && w2c_writeRandomScenarioFile(w);
}

static int w2c_createRandomMap(W2cRandomWorld *w)
{
    W2cTerrainPass *t = &w->pass;
    w2c_updateRandomMapProgress(0);
    if (!w2c_copyTemplateScenarioFile(w)) return 0;
    w2c_resetMapWorkspaceTiles(t->ws, w->flags);
    w2c_createCoast(t->rng, t->ws, t->preview, t->flags);
    w2c_updateRandomMapProgress(10);
    w2c_createHills(t->rng, t->ws, t->preview, t->flags);
    w2c_updateRandomMapProgress(20);
    w2c_createValleys(t->rng, t->ws, t->preview, t->flags);
    w2c_updateRandomMapProgress(30);
    w2c_createRivers(t->rng, t->ws, t->preview, t->flags);
    w2c_updateRandomMapProgress(40);
    w2c_createForest(t->rng, t->ws, t->preview, t->flags, w->water);
    w2c_updateRandomMapProgress(50);
    w2c_createMarsh(t->rng, t->ws, t->preview, t->flags);
    w2c_updateRandomMapProgress(60);
    uint8_t *types = w->types, *locked = NULL;
    w2c_setupRandomCityLocations(t->rng, t->ws, w->scenario + RM_COUNT, w->traits,
                                 &types, &locked, t->preview, t->flags);
    w2c_updateRandomMapProgress(70);
    w2c_populateNeutralCityDefenders(w);
    w2c_updateRandomMapProgress(80);
    w2c_setupRandomRuinsSitesAndRoads(w);
    w2c_updateRandomMapProgress(90);
    if (!w2c_populateRandomMapStructures(w)) return 0;
    w2c_updateRandomMapProgress(100);
    return 1;
}

static void adjust(uint8_t *ws, unsigned field, unsigned table, int16_t setting)
{
    int value = w2c_bridgeWord(ws, field) + w2c_bridgeWord(ws, table + 2u * setting);
    w2c_bridgePut(ws, field, (int16_t)value);
}

void w2c_generateRandomWorld(int16_t water, int16_t hills, int16_t cities, int16_t forest)
{
    W2cRandomWorld *w = current;
    if (!w || (unsigned)water > 6 || (unsigned)hills > 6 ||
        (unsigned)cities > 6 || (unsigned)forest > 6) return;
    uint8_t *ws = w->workspace;
    char path[1024];
    int n = snprintf(path, sizeof(path), "%s/RANDOM/RANDOM.DAT", w->host.install);
    if (n < 0 || n >= (int)sizeof(path)) return;
    FILE *file = fopen(path, "rb");
    if (!file) return;
    size_t got = fread(ws, 1, RM_BYTES, file);
    fclose(file);
    if (got != RM_BYTES) return;
    w->water = water;
    adjust(ws, 0x2a, 0x6e, cities);
    adjust(ws, 0x3c, 0x60, forest);
    adjust(ws, 0x36, 0x44, hills);
    adjust(ws, 0x34, 0x44, hills);
    adjust(ws, 0x38, 0x52, water);
    adjust(ws, 0x3a, 0x52, water);
    if (w2c_bridgeWord(ws, 0x2a) < 8 || w2c_bridgeWord(ws, 0x2a) > 100 ||
        w2c_bridgeWord(ws, 0x34) + w2c_bridgeWord(ws, 0x36) > 60) return;
    for (unsigned i = 0; i < 4; ++i)
        if ((unsigned)w2c_bridgeWord(ws, 0x2c + 2 * i) > 20) return;
    if ((unsigned)w2c_bridgeWord(ws, 0xed2) - 1u >= 5 ||
        (unsigned)w2c_bridgeWord(ws, 0x1d82) >= 29 ||
        w2c_bridgeWord(ws, 0x1064) || w2c_bridgeWord(ws, 0x1066)) return;
    w->success = w2c_createRandomMap(w);
}

int w2c_generateRandomMapFiles(const W2cRandomMapHost *host, W2cRandom *rng, const int16_t sliders[4])
{
    if (current || !host || !host->install || !rng || !sliders) return 0;
    W2cRandomWorld *w = calloc(1, sizeof(*w));
    if (!w) return 0;
    w->host = *host;
    w->preview[0] = host->pixel != NULL;
    w->pass.rng = rng;
    w->pass.ws = w->workspace;
    w->pass.flags = w->flags;
    w->pass.preview = w->preview;
    current = w;
    w2c_generateRandomWorld(sliders[0], sliders[1], sliders[2], sliders[3]);
    current = NULL;
    int result = w->success;
    free(w);
    return result;
}
