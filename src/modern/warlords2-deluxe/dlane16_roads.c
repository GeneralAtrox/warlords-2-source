/* Road pictures and signposts of a random world (W2.EXE 2.2.4, 951c). */
#include "dlane16_world.h"
#include "deluxe.h"
#include <stdio.h>

/* Movement classes of the map pictures. */
enum { ROAD_CLASS = 1, PLAIN_CLASS = 7 };

/* 951c:1129. A bit for each neighbour with a road or a city; squares off the map have none. */
int16_t w2d_rmRoadsAround(const uint8_t *ws, uint8_t *map, const uint8_t *roads, const uint8_t *state, int16_t x, int16_t y)
{
    int bits = 0;
    for (int i = 0; i < 8; ++i) {
        W2DPoint step = rmPoint(ws + RM_ROAD_STEPS + i * 4);
        int16_t nx = (int16_t)(x + step.x), ny = (int16_t)(y + step.y);
        if (nx < 0 || ny < 0 || nx >= RM_WIDTH || ny >= RM_HEIGHT) continue;
        if (roads[ny * RM_WIDTH + nx] & RM_ROAD_PICTURE || state[STATE_CLASSES + *rmPicture(map, nx, ny)] == ROAD_CLASS) bits |= 1 << i;
    }
    return (int16_t)bits;
}

/* Swaps 11 to 20 straight roads for their second picture. */
static void varyRoads(uint8_t *roads, uint32_t *seed, int from, int to)
{
    int count = w2d_scenarioDice(seed, 1, 10, 10);
    for (int i = 0; i < count; ++i)
        for (int tries = 0; tries < 10000; ++tries) {
            int x = w2d_scenarioDice(seed, 1, RM_WIDTH, -1), y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
            uint8_t *road = roads + y * RM_WIDTH + x;
            if ((*road & RM_ROAD_PICTURE) != from) continue;
            *road = (uint8_t)((*road & ~RM_ROAD_PICTURE) | to);
            break;
        }
}

/* 951c:0c51. A road no picture fits stays, and its square becomes plain or looks like a lone hill. */
void w2d_rmFinishRoads(uint8_t *ws, uint8_t *map, uint8_t *roads, const uint8_t *state, uint32_t *seed)
{
    for (int16_t y = 0; y < RM_HEIGHT; ++y)
        for (int16_t x = 0; x < RM_WIDTH; ++x) {
            uint8_t *road = roads + y * RM_WIDTH + x;
            if (!(*road & RM_ROAD_PICTURE)) continue;
            int shape = (int8_t)ws[RM_ROAD_SHAPES + w2d_rmRoadsAround(ws, map, roads, state, x, y)];
            if (shape >= 0) *road = (uint8_t)((*road & ~RM_ROAD_PICTURE) | ((shape + 1) & RM_ROAD_PICTURE));
            else if (w2d_scenarioDice(seed, 1, 10, 0) <= 5) rmLay(ws, map, x, y, RM_PLAIN, 0);
            else *rmPicture(map, x, y) = ws[RM_TILE_SETS + RM_HILL * 64 + 13 * 4 + rmVersion(x, y)];
        }
    varyRoads(roads, seed, 2, 17);
    varyRoads(roads, seed, 1, 16);
}

static int16_t signCount(int16_t cities, uint32_t *seed)
{
    if (cities <= 30) return w2d_scenarioDice(seed, 1, 5, 5);
    if (cities <= 40) return w2d_scenarioDice(seed, 1, 10, 10);
    if (cities <= 50) return w2d_scenarioDice(seed, 1, 15, 20);
    return w2d_scenarioDice(seed, 1, 30, 40);
}

/* Open plain, not beside a city or tile 9, off the road. */
static W2DPoint signPlace(uint8_t *ws, uint8_t *map, const uint8_t *roads, const uint8_t *state, uint32_t *seed)
{
    for (;;) {
        W2DPoint p;
        p.x = w2d_scenarioDice(seed, 1, RM_WIDTH, -1);
        p.y = w2d_scenarioDice(seed, 1, RM_HEIGHT, -1);
        if (state[STATE_CLASSES + *rmPicture(map, p.x, p.y)] == PLAIN_CLASS && !w2d_rmTypeAdjoins(ws, p.x, p.y, RM_CITY) &&
            !w2d_rmTypeAdjoins(ws, p.x, p.y, 9) && !(roads[p.y * RM_WIDTH + p.x] & RM_ROAD_PICTURE)) return p;
    }
}

static void pointToCity(const uint8_t *ws, const uint8_t *state, W2DPoint p, uint8_t *sign)
{
    static const char *const directions[8] = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"};
    const uint8_t *city = state + STATE_CITIES + 2 + STATE_CITY_BYTES * W2D_CALL(w2d_l16_nearestCity)(p.x, p.y, 14, 0);
    int16_t x = rmWord(city), y = rmWord(city + 2);
    int16_t distance = (int16_t)(w2d_lordsDistance(p.x, p.y, x, y) * 2);
    int16_t direction = W2D_CALL(w2d_l16_directionTo)(p.x, p.y, x, y);
    snprintf((char *)sign + 4, SIGN_LINE, (const char *)ws + RM_SIGN_TOWARDS, (const char *)city + 4);
    snprintf((char *)sign + 4 + SIGN_LINE, SIGN_LINE, (const char *)ws + RM_SIGN_DISTANCE, distance, directions[direction]);
}

/* 951c:13e1. signs is room for 70 signs after a count word, cleared; DOS takes it from the heap and
   writes it to the file uncleared. About a third of the signs carry a saying while there are any. */
void w2d_rmMakeSigns(uint8_t *ws, uint8_t *map, const uint8_t *roads, const uint8_t *state, uint32_t *seed,
                     const uint8_t *name, uint8_t *text, uint8_t *signs)
{
    int16_t used = 0, count = signCount(rmWord(ws + RM_CITY_COUNT), seed);
    uint16_t bytes = (uint16_t)(count * SIGN_BYTES + 2);
    uint32_t block = W2D_CALL(w2d_l16_allocSigns)(bytes);
    rmPutWord(signs, count);
    for (int i = 0; i < count; ++i) {
        uint8_t *sign = signs + 2 + i * SIGN_BYTES;
        W2DPoint p = signPlace(ws, map, roads, state, seed);
        *rmPicture(map, p.x, p.y) = 0;
        rmPutPoint(sign, p);
        if (w2d_scenarioDice(seed, 1, 10, 0) > 3 || rmWord(ws + RM_SAYINGS) <= used) {
            pointToCity(ws, state, p, sign);
            continue;
        }
        const char *saying = (const char *)ws + RM_SAYINGS + 2 + used * RM_SAYING_BYTES;
        strcpy((char *)sign + 4, saying);
        strcpy((char *)sign + 4 + SIGN_LINE, saying + RM_SAYING_LINE);
        ++used;
    }
    rmNamedFile(text, name, "sgn");
    int16_t file = W2D_CALL(w2d_l16_openResource)(RM_SCENARIO_FILE, text, RM_WRITE);
    if (file >= 0) {
        W2D_CALL(w2d_l16_writeFile)(file, signs, bytes);
        W2D_CALL(w2d_l16_closeFile)(file);
    }
    W2D_CALL(w2d_l16_freeSigns)(block);
}
