#include "random_map.h"
#include "map_display.h"
#include <stdio.h>
#include <string.h>

static int readBlock(const char *root, const char *name, uint8_t *bytes, size_t length)
{
    char path[1024];
    int n = snprintf(path, sizeof(path), "%s/%s", root, name);
    if (n < 0 || n >= (int)sizeof(path)) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t count = fread(bytes, 1, length, f);
    fclose(f);
    return count == length;
}

int w2c_copyTemplateScenarioFile(W2cRandomWorld *w)
{
    const char *name = w->host.scenario;
    if (!name || !*name) name = "Erythea";
    if (strlen(name) > 8 || strpbrk(name, "/\\:.")) return 0;
    char file[64];
    snprintf(file, sizeof(file), "%s/%s.SCN", name, name);
    if (!readBlock(w->host.install, file, w->scenario, sizeof(w->scenario))) return 0;
    snprintf(file, sizeof(file), "TERRAIN%d/ARMYTYPE.DAT", w->host.terrain);
    return readBlock(w->host.install, file, w->types, sizeof(w->types));
}

static int output(const W2cRandomWorld *w, const char *ext, const uint8_t *bytes, size_t size)
{
    char path[1024];
    int n = snprintf(path, sizeof(path), "%s/RANDOM/RANDOM.%s", w->host.install, ext);
    if (n < 0 || n >= (int)sizeof(path)) return 0;
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    size_t written = fwrite(bytes, 1, size, f);
    return fclose(f) == 0 && written == size;
}

int w2c_writeRandomMapFile(W2cRandomWorld *w)
{
    int cities = w2c_bridgeWord(w->workspace, 0x1064);
    int sites = w2c_bridgeWord(w->workspace, 0x1066);
    if ((unsigned)cities > 0x1f40 || (unsigned)sites > 0x1f40) return 0;
    return output(w, "MAP", w->map, sizeof(w->map)) && output(w, "RD", w->flags, sizeof(w->flags)) &&
           output(w, "CTY", w->workspace + 0x1f56, (size_t)cities) &&
           output(w, "SPC", w->workspace + 0x3e96, (size_t)sites);
}

int w2c_writeRandomScenarioFile(W2cRandomWorld *w)
{
    return output(w, "SCN", w->scenario, sizeof(w->scenario));
}

int w2c_writeRandomSignpostsFile(W2cRandomWorld *w)
{
    static const char *const compass[8] = {
        "north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"
    };
    W2cRandom *r = w->pass.rng;
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesIn(b, w->scenario + RM_COUNT);
    int16_t count = w2c_dice(r, 1, 30, 40);
    w2c_bridgePut(w->signs, 0, count);
    int used = 0;
    for (int i = 0; i < count; ++i) {
        W2cPoint p;
        int at;
        do {
            p.x = w2c_dice(r, 1, RM_WIDTH, -1);
            p.y = w2c_dice(r, 1, RM_HEIGHT, -1);
            at = p.y * RM_WIDTH + p.x;
        } while (w->scenario[RM_CLASSES + w->map[2 * at]] != RM_PLAIN ||
                 w2c_terrainNear(p.x, p.y, 10, w->workspace) ||
                 w2c_terrainNear(p.x, p.y, 9, w->workspace) || (w->flags[at] & 31));
        w->map[2 * at] = 0;
        uint8_t *sign = w->signs + 2 + 104 * i;
        w2c_bridgePutPoint(sign, 0, p);
        char *line = (char *)sign + 4;
        if (w2c_dice(r, 1, 10, 0) < 4 && used < w2c_bridgeWord(w->workspace, 0x18b0)) {
            const char *text = (const char *)w->workspace + 0x18b2 + 60 * used++;
            snprintf(line, 50, "%.30s", text);
            snprintf(line + 50, 50, "%.30s", text + 30);
        } else {
            int city = w2c_getNearestCityAt(&b->turn, p, 14, 0);
            if (city < 0) return 0;
            W2cPoint q = b->cities[city].position;
            int distance = w2c_lordsDistance(p.x, p.y, q.x, q.y);
            int direction = w2c_mapScrollDirection(p, q);
            snprintf(line, 50, "%.16s", (const char *)w->scenario + RM_CITIES + 65 * city + 4);
            snprintf(line + 50, 50, "%d leagues %s", distance * 2, compass[direction]);
        }
    }
    return output(w, "SGN", w->signs, 2 + 104u * count);
}
