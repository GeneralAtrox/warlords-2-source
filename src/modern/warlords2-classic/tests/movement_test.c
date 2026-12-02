#include "movement.h"
#include "search.h"
#include "army_orders.h"
#include "army_movement.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); return 1; } } while (0)

static uint8_t terrain[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static int16_t weights[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static W2cPathCache cache;
static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static uint8_t classes[256];
static int16_t tile_costs[128];
static uint8_t overlays[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static int passes, resets, allocations;
static int order_event = -1;

static void pick_destination(W2cSelection *selection, W2cPoint *mouse)
{
    (void)selection;
    mouse->x = 424; mouse->y = 44; /* Minimap tile (12,7). */
}

static int visible_tile(W2cSelection *selection, W2cPoint tile)
{
    (void)selection;
    return tile.x == 12 && tile.y == 7;
}

static void record_order_event(W2cSelection *selection, W2cOrderEvent event)
{
    (void)selection;
    order_event = event;
}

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

    /* The DOS editions take different equally short routes across this plain. */
    {
        static const uint8_t expected[2][8] = {
            {3, 3, 3, 3, 2, 1, 1, 255}, {3, 3, 2, 2, 2, 2, 2, 255}
        };
        W2cSearch rules;
        memset(&rules, 0, sizeof(rules));
        memset(&system, 0, sizeof(system));
        system.cache = &cache;
        system.weights = weights;
        system.terrain = terrain;
        system.map.tiles = tiles;
        system.map.classes = classes;
        system.map.move_cost = tile_costs;
        system.search = &rules;
        rules.visibility = overlays;
        classes[0] = 7;
        tile_costs[7] = 1;
        for (int edition = 0; edition < 2; ++edition) {
            rules.edition = (W2cSearchEdition)edition;
            system.memory_ready = 0;
            move.from.x = 5; move.from.y = 5;
            move.to.x = 12; move.to.y = 7;
            move.status = 1; move.bonus = 0;
            w2c_setTerrain(&system, 0, 1);
            CHECK(terrain[100] == 1);
            CHECK(w2c_testMovement(&system, &move) == 1);
            CHECK(memcmp(move.path, expected[edition], 8) == 0);
            CHECK(move.to.x == 12 && move.to.y == 7);
            CHECK(w2c_generateCosting(&move, terrain, 7, costs) == 7 && costs[6] == 7);
        }
        {
            W2cSelection selection;
            W2cSelectedArmy group[2] = {{{5,5}, {-1,-1}, 3}, {{5,5}, {-1,-1}, 2}};
            memset(&selection, 0, sizeof(selection));
            selection.movement = &system;
            selection.leader = selection.armies[0] = &group[0];
            selection.armies[7] = &group[1];
            selection.status = selection.multiple = 1;
            selection.group_movement_points = 2;
            selection.mouse_position = pick_destination;
            selection.tile_visible = visible_tile;
            selection.notify = record_order_event;
            w2c_setSelectedArmyDestination(&selection, 0, 1);
            CHECK(group[0].destination.x == 12 && group[1].destination.y == 7);
            CHECK(selection.preview.count == 7 && selection.preview.affordable == 2);
            CHECK(selection.preview.endpoint.x == 12 && selection.preview.endpoint.y == 7);
            CHECK(order_event == W2C_REFRESH_DISPLAY);
            {
                static const int8_t strength[9 * 29] = {0};
                static const uint8_t relations[80] = {0}, flight[29] = {0};
                W2cArmyWorld world;
                memset(&world, 0, sizeof(world));
                world.selection = &selection;
                world.armies = group;
                world.army_count = world.group_count = 2;
                world.tiles = tiles;
                world.strength = strength;
                world.diplomacy = relations;
                world.can_fly = flight;
                CHECK(w2c_moveStack(&world, group[0].destination, 1) == 2);
                CHECK(group[0].position.x == 7 && group[1].position.y == 7);
                CHECK(group[0].movement_points == 1 && group[1].movement_points == 0);
                CHECK(selection.group_movement_points == 0 && selection.preview.cursor == 2);
                CHECK(tiles[7 * W2C_MAP_WIDTH + 7] & 0x1000);
            }
        }
    }
    return 0;
}
