#include "assault.h"
#include <stdio.h>
#include <string.h>

#define CHECK(value) do { if (!(value)) { fprintf(stderr, "City assault failed at line %d\n", __LINE__); return 1; } } while (0)

static uint8_t tiles[2u * W2D_MAP_WIDTH * W2D_MAP_HEIGHT];
static int8_t classes[256], priorities[9 * 29];
static int16_t costs[12], levels[8];
static W2DUnitBonuses units[29];
static W2DArmyMap map;
static W2DPathfinder finder;
static W2DArmyOrders orders;
static W2DBattle battle;
static W2DFieldRoster roster;
static W2DAssaultState state;
static W2DCityRecord city;
static W2DCity projection;
static W2DArmy armies[2];

int main(void)
{
    const int offset = 2 * (3 * W2D_MAP_WIDTH + 4);
    const W2DPoint target = {4,3};
    classes[10] = 10;
    costs[10] = 3;
    map.tiles = tiles;
    map.finder = &finder;
    finder.table.tile_bytes = tiles;
    finder.table.tile_classes = classes;
    finder.table.class_costs = costs;
    finder.world.side = 3;
    finder.world.cities = &projection;
    finder.world.city_count = 1;
    map.army_count = 2;
    map.armies = armies;
    map.group[0] = map.selected = &armies[0];
    map.selected->position.x = 3;
    map.selected->position.y = 3;
    map.selected->owner = 3;
    map.selected->movement = 7;
    armies[1].position.x = armies[1].position.y = -1;
    armies[1].owner = 2;
    armies[1].bytes14to17[0] = 1;
    orders.map = &map;
    orders.encounter = target;
    orders.player_levels = levels;
    orders.army_priorities = priorities;
    city.bytes[0] = 4;
    city.bytes[2] = 3;
    city.bytes[0x15] = 2;
    projection.position = target;
    projection.owner = 2;
    state.cities = &city;
    state.movement_cities = &projection;
    state.city_count = 1;
    state.units = units;
    state.gold[2] = 125;
    state.gold[3] = 29998;
    tiles[offset] = 10;
    tiles[offset+1] = 2;
    battle.seed = 41;
    map.selected->type = 28;
    CHECK(w2d_resolveCityAssault(&orders,5,&battle,&roster,&state) == -1);
    CHECK(map.selected->position.x == 3 && battle.seed == 41 && state.gold[2] == 125);
    map.selected->type = 1;
    CHECK(w2d_resolveCityAssault(&orders,5,&battle,&roster,&state) == 1);
    CHECK(battle.unopposed == 1 && battle.seed == 41);
    CHECK(armies[0].movement == 4 && armies[0].position.x == 4 && armies[0].order.x == -1);
    CHECK(armies[1].type == -1 && map.selected == &armies[0]);
    CHECK(state.gold[3] == 30000 && state.gold[2] == 1);
    CHECK(city.bytes[0x15] == 3 && projection.owner == 3 && city.bytes[0x2f] == 2);
    CHECK(tiles[offset] == 104 && tiles[offset+1] == 0x13);
    CHECK(tiles[offset+2] == 105 && tiles[offset+3] == 3);
    CHECK(tiles[offset+2*W2D_MAP_WIDTH] == 120);
    return 0;
}
