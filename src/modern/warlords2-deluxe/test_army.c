#include "army.h"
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
    puts("Deluxe army movement checks passed.");
    return 0;
}
