#include "orders.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "army check failed at %d\n", __LINE__); return 1; } } while (0)

typedef char OriginalArmyRecordHas22Bytes[sizeof(W2DArmy) == 22 ? 1 : -1];

static W2DArmyMap map;
static W2DPathfinder finder;
static W2DMovementFrame frame;
static W2DArmy armies[3];
static uint8_t tiles[2u * W2D_MAP_HEIGHT * W2D_MAP_WIDTH];
static uint8_t terrain_flags[W2D_MAP_HEIGHT * W2D_MAP_WIDTH];
static uint8_t transport[29];
static int8_t classes[256];
static int view_calls;
static W2DArmyOrders orders;
static int16_t levels[8], modes[8], class_costs[12];
static int8_t priorities[9 * 29];
static uint8_t relations[72];

static int16_t view(void *context, W2DArmyMapEvent event, int16_t x, int16_t y, int16_t value)
{
    (void)context; (void)event; (void)x; (void)y; (void)value;
    ++view_calls;
    return 0;
}

int main(void)
{
    uint8_t path[] = {2, 2, 4, 255};
    W2DPoint start = {8, 12};
    map.finder = &finder;
    finder.frame = &frame;
    finder.world.side = 2;
    finder.world.map_flags = terrain_flags;
    finder.table.tile_classes = classes;
    map.tiles = tiles;
    map.armies = armies;
    map.army_count = 3;
    map.group_mode = 1;
    map.type_transport = transport;
    map.selected = map.group[0] = &armies[0];
    map.group[1] = &armies[1];
    map.visit_view = view;
    armies[0].position = armies[1].position = start;
    armies[0].movement = armies[1].movement = 12;
    tiles[2u*(12*112+8)+1] = 0xb3;
    w2d_buildArmyRoutePreview(&map.route, start, path);
    CHECK(map.route.length == 3 && map.route.end.x == 10 && map.route.end.y == 13);
    for (int i = 0; i < map.route.length; ++i)
        w2d_relocateSelectedArmies(&map, map.route.points[i].x, map.route.points[i].y);
    CHECK(map.route.index == 3 && view_calls == 6);
    CHECK(armies[0].position.x == 10 && armies[1].position.y == 13);
    CHECK(tiles[2u*(12*112+8)+1] == 0x83);
    frame.terrain[10][13] = 9;
    w2d_finishArmyMoveTile(&map, 1, 32);
    CHECK(map.water_change == 1 && armies[1].flags == 0x1000 && armies[0].movement == 0);
    CHECK(tiles[2u*(13*112+10)+1] == 0x12);
    terrain_flags[13*112+11] = 1;
    CHECK(w2d_canUseLastArmyMove(&map, 1) && !w2d_canUseLastArmyMove(&map, 0));
    orders.map = &map;
    orders.player_levels = levels;
    orders.player_modes = modes;
    orders.army_priorities = priorities;
    orders.relations = relations;
    orders.status = 1;
    orders.group_count = 2;
    orders.group_points = 8;
    armies[0].movement = 8;
    armies[1].movement = 7;
    finder.ready = 1;
    finder.table.tile_bytes = tiles;
    finder.table.class_costs = class_costs;
    class_costs[0] = 1;
    for (int x = 10; x <= 20; ++x) frame.terrain[x][13] = 17;
    CHECK(w2d_orderSelectedArmy(&orders, 15, 13, 0) == 0);
    CHECK(orders.affordable == 5 && orders.group_points == 3 && map.route.index == 5);
    CHECK(armies[0].position.x == 15 && armies[1].position.x == 15);
    CHECK(armies[0].movement == 3 && armies[1].movement == 2);
    tiles[2u * (13*112 + 17)] = 1;
    tiles[2u * (13*112 + 17) + 1] = 3;
    classes[1] = 10;
    CHECK(w2d_orderSelectedArmy(&orders, 18, 13, 1) == 5);
    CHECK(orders.encounter.x == 17 && orders.encounter.y == 13);
    CHECK(armies[0].position.x == 16 && orders.group_points == 2);
    puts("Deluxe army movement checks passed.");
    return 0;
}
