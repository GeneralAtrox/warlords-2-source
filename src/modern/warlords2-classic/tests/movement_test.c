#include "movement.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); return 1; } } while (0)

static uint8_t terrain[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static int16_t weights[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static W2cPathCache cache;
static int passes, resets, allocations;

static int16_t distance(int16_t x, int16_t y, int16_t xx, int16_t yy)
{
    (void)x; (void)y; (void)xx; (void)yy;
    return 15;
}
static void allocate_grid(W2cMovement *system, uint16_t bytes)
{
    static const uint16_t sizes[] = {34944u, 17472u, 4280u};
    if (allocations < 3 && sizes[allocations] == bytes && !system->memory_ready)
        ++allocations;
}
static void prepare_grid(W2cMovement *system, W2cMove *move, int16_t d)
{
    if (d == 15)
        system->weights[move->to.x * W2C_MAP_HEIGHT + move->to.y] = 111;
}
static int16_t scan_grid(W2cMovement *system, W2cMove *move, int16_t pass)
{
    if (pass == passes && system->weights[move->to.x * W2C_MAP_HEIGHT + move->to.y] == -1)
        ++passes;
    return pass == 1;
}
static void reset_grid(W2cMovement *system, W2cMove *move)
{
    (void)system; (void)move;
    ++resets;
}

int main(void)
{
    W2cMove move = {{1, 1}, {8, 7}, 0, 1, {0}};
    uint8_t costs[W2C_MAX_COST];
    int16_t stop = 0;
    W2cMovement system;
    memset(&system, 0, sizeof(system));
    system.cache = &cache; system.weights = weights; system.terrain = terrain;
    system.distance = distance; system.allocate = allocate_grid;
    system.prepare = prepare_grid; system.scan = scan_grid; system.reset = reset_grid;
    CHECK(w2c_terrainCost(&move, 8 | 5, 0, &stop) == 5 && stop == 1);
    CHECK(w2c_terrainCost(&move, 16 | 1, 0, &stop) == 128);
    CHECK(w2c_lordsDirection(0, 0, -1, 1) == 5);
    memset(terrain, 16 | 7, sizeof(terrain));
    memset(move.path, 2, sizeof(move.path));
    CHECK(w2c_generateCosting(&move, terrain, 8, NULL) == 1);
    CHECK(w2c_generateCosting(&move, terrain, 8, costs) == 1);
    CHECK(costs[0] == 7 && costs[1] == 14 && costs[99] == 255);
    w2c_scanThisArmyLoc(&system, 21, move.from, move.status, 0);
    CHECK(system.ai_scan_distance == 21 && system.memory_ready == 1);
    CHECK(allocations == 3 && passes == 2 && resets == 1);
    return 0;
}
