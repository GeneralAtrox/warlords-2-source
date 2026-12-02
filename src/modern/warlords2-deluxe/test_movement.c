#include "movement.h"
#include <stdio.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "check failed at line %d\n", __LINE__); return 1; } } while (0)

static W2DMovementFrame frame;
static W2DPathfinder finder;
static uint8_t tiles[2u * 112u * 156u];
static int8_t classes[256];
static uint8_t map_flags[W2D_MAP_WIDTH * W2D_MAP_HEIGHT];
static int16_t class_costs[12];
static int allocations, legal_calls, resets, scans, generated;

static W2DMovementFrame *allocate(void *context)
{
    (void)context;
    ++allocations;
    return &frame;
}

static void legal(void *context, W2DMove *move, int16_t distance)
{
    (void)context; (void)move; (void)distance;
    ++legal_calls;
}

static void reset(void *context, W2DMove *move, int16_t setup)
{
    (void)context; (void)move; (void)setup;
    ++resets;
}

static int16_t scan(void *context, W2DMove *move, int16_t pass)
{
    (void)context; (void)move;
    ++scans;
    return pass;
}

static void generate(void *context, W2DMove *move)
{
    (void)context;
    ++generated;
    move->path[0] = 2;
    move->path[1] = 2;
}

static int lines_read, file_closed;
static int16_t open_terrain(void *context, int16_t path, const char *name, uint16_t mode)
{
    (void)context;
    return path == 1 && mode == 0x8001u && !strcmp(name, "Grass\\TERRINFO.DAT") ? 7 : -1;
}

static int16_t read_terrain_line(void *context, int16_t handle, char *line, uint16_t size)
{
    (void)context;
    if (handle != 7 || size != 127) return -1;
    ++lines_read;
    line[0] = lines_read == 34 ? '0' : '1';
    line[1] = 0;
    return 1;
}

static void close_terrain(void *context, int16_t handle)
{
    (void)context;
    file_closed = handle == 7;
}

int main(void)
{
    W2DMove move;
    uint8_t costs[W2D_COST_STEPS];
    int16_t stop = 0, sea, land;
    finder.allocate_frame = allocate;
    finder.set_legal = legal;
    finder.reset_legal = reset;
    finder.scan = scan;
    finder.generate_path = generate;
    finder.table.tile_bytes = tiles;
    finder.table.tile_classes = classes;
    finder.table.class_costs = class_costs;
    class_costs[0] = 1;
    memset(&move, 0, sizeof(move));
    move.from.x = 10;
    move.from.y = 10;
    move.to.x = 11;
    move.to.y = 10;
    move.status = 1;
    CHECK(w2d_testMovement(&finder, &move) == 1);
    CHECK(allocations == 1 && legal_calls == 0 && move.path[0] == 2 && move.path[1] == 255);

    move.to.x = 30;
    CHECK(w2d_testMovement(&finder, &move) == 1);
    CHECK(scans == 2 && generated == 1 && resets == 1 && frame.weights[10][10] == -10);
    CHECK(frame.cache.slots[1].count == 2);
    CHECK(w2d_testMovement(&finder, &move) == 1 && scans == 2 && move.path[1] == 2);
    CHECK(w2d_terrainInfo(0x2d, &sea, &land) == 5 && sea == 8 && land == 0);
    move.bonus = 32;
    CHECK(w2d_terrainCost(&move, 0x0b, 32, &stop) == 3 && stop == 1);
    CHECK(w2d_terrainCost(&move, 1, 32, &stop) == 128);
    frame.terrain[11][10] = 0x0b;
    CHECK(w2d_generateCosting(&move, &frame.terrain[0][0], 130, costs) == 1);
    CHECK(costs[0] == 3 && costs[1] == 131 && costs[2] == 255);
    w2d_scanThisArmyLoc(&finder, 19, 12, 12, 1, 0);
    CHECK(finder.scan_radius == 19 && scans == 4 && generated == 1);
    CHECK(w2d_lockMapSystem(&finder) == &frame && allocations == 1);
    w2d_unlockMapSystem();
    memset(&frame, 0, sizeof(frame));
    for (int x = 0; x < W2D_MAP_WIDTH; ++x)
        for (int y = 0; y < W2D_MAP_HEIGHT; ++y) frame.weights[x][y] = 30001;
    for (int x = 10; x <= 21; ++x) {
        frame.terrain[x][10] = 17;
        frame.weights[x][10] = 30000;
    }
    finder.scan = NULL;
    finder.generate_path = NULL;
    finder.search.phase = 32766;
    move.from.x = move.from.y = move.to.y = 10;
    move.to.x = 21;
    move.bonus = 0;
    CHECK(w2d_testMovement(&finder, &move) == 1);
    for (int i = 0; i < 11; ++i) CHECK(move.path[i] == 2);
    CHECK(move.path[11] == 255 && frame.weights[21][10] == 21);
    CHECK(frame.cache.slots[0].count == 2 && finder.search.phase < 0);
    finder.world.map_flags = map_flags;
    finder.world.terrain_player = -1;
    finder.set_legal = NULL;
    finder.reset_legal = NULL;
    w2d_clearStorePaths(&frame.cache, 1);
    w2d_setTerrain(&finder, 1, 1);
    CHECK(frame.terrain[11][10] == 17 && finder.world.terrain_player == 1);
    CHECK(w2d_testMovement(&finder, &move) == 1);
    for (int i = 0; i < 11; ++i) CHECK(move.path[i] == 2);
    CHECK(move.path[11] == 255 && frame.cache.slots[0].count == 2);
    W2DMoveData descriptor;
    uint8_t external_path[200];
    w2d_setMoveData(&descriptor, move.from, move.to, 35, 2, external_path);
    CHECK(descriptor.path == external_path && descriptor.bonus == 35 && descriptor.status == 2);
    CHECK(descriptor.from.x == 10 && descriptor.to.x == 21);
    W2DTerrainFile files;
    char filename[32];
    int16_t random_costs[12] = {0};
    files.context = NULL;
    files.open = open_terrain;
    files.read_line = read_terrain_line;
    files.close = close_terrain;
    w2d_setupRandomMoveCost(random_costs, "Grass", filename, &files);
    CHECK(lines_read == 36 && file_closed && random_costs[4] == 4 && random_costs[5] == 6);
    CHECK(random_costs[6] == 6 && random_costs[7] == 0 && random_costs[8] == 5);
    puts("Deluxe movement checks passed.");
    return 0;
}
