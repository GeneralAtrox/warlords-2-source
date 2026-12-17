#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"
#include "deluxe.h"
#include <stdio.h>

static const char *syllable(const uint8_t *ws, uint32_t *seed, int base, int16_t count)
{
    return (const char *)ws + base + 10 * w2d_scenarioDice(seed, 1, count, -1);
}

void w2d_rmNameCity(int16_t index, uint8_t *cities, const uint8_t *kind,
    const uint8_t *ws, uint32_t *seed)
{
    char *name = (char *)cities + index * 65 + 4;
    int middle = w2d_scenarioDice(seed, 1, 10, 0) < 7;
    int ending = 0xc16;
    strcpy(name, syllable(ws, seed, 0xa86, 20));
    if (middle)
        strcat(name, syllable(ws, seed, 0xb4e, 20));
    if (w2d_scenarioDice(seed, 1, 10, 0) < 7) {
        if (kind[4]) ending = 0xda6;
        else if (kind[1]) ending = 0xcde;
        else if (kind[0]) ending = 0xd42;
        else if (kind[3]) ending = 0xe0a;
        else if (w2d_scenarioDice(seed, 1, 10, 0) < 5) ending = 0xe6e;
    }
    strcat(name, syllable(ws, seed, ending, ending == 0xc16 ? 20 : 10));
}

static int rating(uint32_t *seed, int level)
{
    int roll = w2d_scenarioDice(seed, 1, 3, (int16_t)(level - 2));
    return roll <= 0 ? 0 : (roll >= 9 ? 9 : roll);
}

void w2d_rmDescribeCity(int16_t index, int16_t level, uint8_t *cities, const uint8_t *kind,
    uint8_t *ws, uint32_t *seed)
{
    uint8_t *city = cities + index * 65;
    int first, second, base, last = -1, a, b, offset;
    char *text;
    w2d_rmNameCity(index, cities, kind, ws, seed);
    rmPutWord(city + 42, 2 * level + w2d_scenarioDice(seed, 1, 8, 0) + 14);
    first = rating(seed, level);
    second = rating(seed, level);
    if ((kind[1] || kind[4] || kind[3]) && w2d_scenarioDice(seed, 1, 100, 0) < 80) {
        base = 0x12e8;
        last = kind[4] ? w2d_scenarioDice(seed, 1, 2, 7) :
            w2d_scenarioDice(seed, 1, 4, kind[3] ? 3 : -1);
    } else {
        base = w2d_scenarioDice(seed, 1, 100, 0) < 50 ? 0x16a8 : 0x14c8;
    }
    a = w2d_scenarioDice(seed, 1, 10, -1);
    b = w2d_scenarioDice(seed, 1, 10, -1);
    if (last < 0)
        last = w2d_scenarioDice(seed, 1, 10, -1);
    first = 3 * first + w2d_scenarioDice(seed, 1, 3, -1);
    offset = rmWord(ws + 0x1064);
    text = (char *)ws + 0x1f56 + offset;
    sprintf(text, "#%03d|%s is a %s|%s, %s|%s %s|\n", index, city + 4, ws + 0x1068 + first * 16,
        ws + 0x1248 + second * 16, ws + base + 16 * a, ws + base + 160 + 16 * b,
        ws + base + 320 + 16 * last);
    rmPutWord(ws + 0x1064, offset + (int)strlen(text));
}

/* RANDOM.DAT ruin formats insert a single name. */
static void ruinName(char *name, const char *pattern, const char *first, const char *last)
{
    const char *insert = strstr(pattern, "%s");
    if (!insert) {
        strcpy(name, pattern);
        return;
    }
    memcpy(name, pattern, (size_t)(insert - pattern));
    strcpy(name + (insert - pattern), first);
    strcat(name, last);
    strcat(name, insert + 2);
}

void w2d_rmSetupRandomRuins(uint8_t *sites, uint8_t *ws, int16_t *region, uint32_t *seed)
{
    int total = rmWord(ws + 0x2a) / 2;
    int percent = 0, used = 0;
    if (total > 40) total = 40;
    rmPutWord(sites, total);
    for (int i = 0; i < 40; ++i)
        memset(sites + 2 + 31 * i, 0xff, 4);
    for (int i = 0; i < total; ++i) {
        int16_t x, y;
        int offset = rmWord(ws + 0x1066);
        char *text = (char *)ws + 0x3e96 + offset;
        uint8_t *site = sites + 2 + 31 * used;
        char *name = (char *)site + 4;
        if (percent != i * 10 / total) {
            percent = i * 10 / total;
            W2D_CALL(w2d_l17_progress)((int16_t)(70 + percent));
        }
        w2d_rmFindSite(7, &x, &y, region, ws, seed);
        if (*rmTile(ws, x, y) == RM_WATER)
            continue;
        rmPutWord(site, x);
        rmPutWord(site + 2, y);
        *rmTile(ws, x, y) = RM_SITE;
        if (site[24] != 1) {
            int fmt = w2d_scenarioDice(seed, 1, rmWord(ws + 0xed2), -1);
            const char *suffix = syllable(ws, seed, 0xf9c, 10);
            ruinName(name, (const char *)ws + 0xed4 + 20 * fmt, syllable(ws, seed, 0xf38, 10), suffix);
            sprintf(text, "#%03d|%s is|inhabited by monsters and|full of treasure!|\n", used, name);
        } else {
            sprintf(name, "%s Temple", syllable(ws, seed, 0x1000, 10));
            sprintf(text, "#%03d|The %s can bless your|armies or give you|quests|\n", used, name);
        }
        rmPutWord(ws + 0x1066, offset + (int)strlen(text));
        ++used;
    }
    rmPutWord(sites, used);
}

void w2d_rmSetupCapitals(uint8_t *sides, int16_t *count, uint8_t *cities, uint32_t *seed)
{
    int chosen[8];
    for (int i = 0; i < 8; ++i) {
        chosen[i] = -1;
        rmPutWord(sides + 20 * i, -100);
        rmPutWord(sides + 20 * i + 2, -100);
    }
    for (int side = 0; side < 8; ++side) {
        int best = -1, farthest = 0;
        for (int tries = 0; tries < 200; ++tries) {
            int i = w2d_scenarioDice(seed, 1, *count, -1);
            const uint8_t *city = cities + i * 65;
            int nearest = 10000;
            for (int j = 0; j < 8; ++j) {
                if (chosen[j] == -1) continue;
                const uint8_t *home = sides + j * 20;
                int d = w2d_lordsDistance(rmWord(city), rmWord(city + 2), rmWord(home), rmWord(home + 2));
                if (d < nearest) nearest = d;
            }
            if (nearest > farthest) {
                farthest = nearest;
                best = i;
            }
            if (nearest >= 20) {
                chosen[side] = i;
                break;
            }
        }
        for (int i = *count; best == -1 && i-- > 0;) {
            int j = 0;
            while (j < side && chosen[j] != i) ++j;
            if (j == side) best = i;
        }
        if (chosen[side] == -1) chosen[side] = best;
        if (chosen[side] >= 0)
            memcpy(sides + 20 * side, cities + 65 * chosen[side], 4);
    }
    for (int16_t side = 0; side < 8; ++side) {
        uint8_t *city = cities + 65 * chosen[side];
        city[21] = (uint8_t)side;
        W2D_CALL(w2d_l17_paintCapital)(city, side);
    }
}
