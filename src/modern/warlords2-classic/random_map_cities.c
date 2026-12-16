#include "random_map.h"
#include "pilot_e.h"
#include "pilot_r.h"
#include "pilot_u.h"
#include "pilot_z.h"
#include "startup.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void w2c_setupRandomCityLocations(W2cRandom *r, uint8_t *ws, uint8_t *count, uint8_t *traits,
                                  uint8_t **types, uint8_t **locked, const uint8_t *on, const uint8_t *flags)
{
    static const uint8_t offsets[16] = {0,0,1,0,0,0,1,0, 0,0,0,0,1,0,1,0};
    w2c_bridgePut(count, 0, 0);
    w2c_collectCityTopLeftTiles(ws, count);
    *locked = *types;
    w2c_buildArmyMoveFlags(*locked, traits);
    for (int i = w2c_bridgeWord(ws, 0xa84); i < w2c_bridgeWord(ws, 0x2a); ++i)
        w2c_placeRandomCitySite(r, offsets, count, count + 2, on, flags, ws);
}

/* The blueprint's 513d:003a label is historical. This loop actually
   places the forty sites and writes their numbered SPC descriptions. */
void w2c_populateNeutralCityDefenders(W2cRandomWorld *w)
{
    uint8_t *ws = w->workspace;
    W2cRandom *rng = w->pass.rng;
    uint8_t box[2] = {255,255};
    w2c_bridgePut(w->scenario, 0x80f, 40);
    for (int i = 0; i < 40; ++i) memset(w->scenario + RM_SITES + i * 31, 255, 4);
    for (int i = 0; i < 40; ++i) {
        uint8_t *site = w->scenario + RM_SITES + 31 * i;
        char *name = (char *)site + 4;
        if (i && i % 4 == 0) w2c_updateRandomMapProgress((int16_t)(70 + i / 4));
        w2c_pickRandomMapSpot(rng, RM_PLAIN, site, site + 2, ws, box);
        *rmCell(ws, w2c_bridgePoint(site, 0)) = 11;
        int temple = site[24] == 1;
        if (temple) {
            int n = w2c_dice(rng, 1, 10, -1);
            snprintf(name, 20, "%.9s Temple", (const char *)ws + 0x1000 + 10 * n);
        } else {
            int form = w2c_dice(rng, 1, w2c_bridgeWord(ws, 0xed2), -1);
            int suffix = w2c_dice(rng, 1, 10, -1);
            int prefix = w2c_dice(rng, 1, 10, -1);
            char root[20];
            snprintf(root, sizeof(root), "%.9s%.9s", (const char *)ws + 0xf38 + 10 * prefix,
                     (const char *)ws + 0xf9c + 10 * suffix);
            const char *text = (const char *)ws + 0xed4 + 20 * form;
            const char *token = strstr(text, "%s");
            if (token) snprintf(name, 20, "%.*s%s%s", (int)(token - text), text, root, token + 2);
            else snprintf(name, 20, "%.19s", text);
        }
        int length = w2c_bridgeWord(ws, 0x1066);
        int n = snprintf((char *)ws + 0x3e96 + length, 0x1f40 - length,
                         temple ? "#%03d|The %s can bless your|armies or give you|quests|\n" :
                                  "#%03d|%s is|inhabited by monsters and|full of treasure!|\n", i, name);
        w2c_bridgePut(ws, 0x1066, (int16_t)(length + n));
    }
}

/* 513d:08f0 returns a city index. The postincrement at 099b allows
   202 draws before falling back to the last city sampled. */
int16_t w2c_canPlaceCity2x2At(W2cRandom *rng, int16_t sector, const uint8_t *cities)
{
    int x = sector % 4 * 28, y = sector / 4 * 78;
    int16_t index;
    int tries = 0;
    do {
        index = w2c_dice(rng, 1, w2c_bridgeWord(cities, 0), -1);
        W2cPoint p = w2c_bridgePoint(cities, 2 + 65u * index);
        if (p.x >= x && p.x < x + 28 && p.y >= y && p.y < y + 78) break;
    } while (tries++ <= 200);
    return index;
}

static int spaced(const uint8_t *sides, W2cPoint p)
{
    if (p.x < 12 || p.x > 100 || p.y < 12 || p.y > 144) return 0;
    for (unsigned i = 0; i < 8; ++i) {
        W2cPoint q = w2c_bridgePoint(sides, 20 * i + 4);
        if (abs(p.x - q.x) < 20 || abs(p.y - q.y) < 20) return 0;
    }
    return 1;
}

void w2c_setupCapitols(W2cRandom *r, uint8_t *ws, uint8_t *scenario, uint8_t *map)
{
    uint8_t *sides = scenario + RM_SIDES, *cities = scenario + RM_COUNT;
    for (int pass = 1; pass <= 10; ++pass) {
        int used[8] = {0};
        W2cPoint invalid = {-100, -100};
        for (unsigned j = 0; j < 8; ++j) w2c_bridgePutPoint(sides, j * 20 + 4, invalid);
        unsigned i;
        for (i = 0; i < 8; ++i) {
            int16_t sector;
            do sector = w2c_dice(r, 1, 8, -1); while (used[sector]);
            used[sector] = 1;
            W2cPoint p;
            int tries = 0;
            do {
                int16_t chosen = w2c_canPlaceCity2x2At(r, sector, cities);
                p = w2c_bridgePoint(cities, 2 + 65u * chosen);
                ++tries;
            } while (!spaced(sides, p) && tries < 100);
            if (tries >= 100 && pass < 10) break;
            w2c_bridgePut(ws, 0x1d72 + 2u * sector, w2c_bridgeWord(ws, 0x1d62 + 2 * i));
            w2c_bridgePutPoint(sides, 4 + 20 * i, p);
        }
        if (i == 8) break;
    }
    for (int16_t i = 0; i < 8; ++i) {
        W2cPoint home = w2c_bridgePoint(sides, 4 + 20u * i);
        int16_t index = w2c_getCityAtBlock(home.x, home.y, cities);
        if (index < 0) continue;
        uint8_t *city = cities + 2 + 65 * index;
        int16_t point[2] = {w2c_bridgeWord(city, 0), w2c_bridgeWord(city, 2)};
        city[21] = (uint8_t)i;
        w2c_placeMapTileBlock(point, i, map);
    }
}

void w2c_setupRandomSides(W2cRandom *r, uint8_t *ws, uint8_t *scenario, uint8_t *map)
{
    w2c_setupCapitols(r, ws, scenario, map);
    w2c_rollSideNameSlots(r, scenario, ws);
    w2c_rollSideStartValues(r, scenario + RM_SIDES);
}
