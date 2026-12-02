#include "production.h"
#include "search.h"

#include <stdio.h>

static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static int16_t service(W2cTurn *turn, W2cTurnEvent job, int16_t arg)
{
    (void)turn;
    (void)job;
    (void)arg;
    return 0;
}

int main(void)
{
    static W2cSelectedArmy armies[1000];
    static uint8_t classes[256], traits[29 * 6];
    static int8_t strengths[9 * 29];
    const W2cCity map_city = {{12, 23}, 15};
    W2cCityProduction starter = {{1, 2, -1, -1}, {3, 2}, {3, 9}, {12, 14}, {16, 24}, 22, 1, 1, 1};
    W2cSearch rules = {0};
    W2cMovement movement = {0};
    W2cSelection selection = {0};
    W2cArmyWorld world = {0};
    static W2cTurn turn;
    int tile = 23 * W2C_MAP_WIDTH + 12;
    for (int i = 0; i < 1000; ++i) {
        armies[i].owner = 255;
        armies[i].position.x = armies[i].position.y = -1;
    }
    tiles[tile] = 0x0f0a;
    classes[10] = 10;
    rules.current_side = 2;
    rules.city_count = 1;
    rules.cities = &map_city;
    movement.map.classes = classes;
    movement.map.tiles = tiles;
    movement.search = &rules;
    selection.movement = &movement;
    world.selection = &selection;
    world.armies = armies;
    world.army_capacity = 1000;
    world.tiles = tiles;
    world.strength = strengths;
    turn.world = &world;
    turn.unit_traits = traits;
    turn.production = &starter;
    turn.neutral_level = 2;
    turn.new_round = 1;
    turn.active[2] = 1;
    turn.round = 7;
    turn.gold[2] = 100;
    turn.service = service;
    w2c_nextSide(&turn);
    if (turn.round != 8 || rules.current_side != 2 || world.army_count != 1 || armies[0].owner != 15 ||
        armies[0].type != 1 || armies[0].position.x != 12 || armies[0].position.y != 23 ||
        armies[0].base_movement != 12 || armies[0].movement_points != 0 || armies[0].upkeep != 8 ||
        tiles[tile] != 0x1f0a || starter.current != 2 || starter.remaining != 2)
        return 1;
    turn.gold[2] = 0;
    w2c_doNeutralProduction(&turn);
    w2c_doNeutralProduction(&turn);
    if (world.army_count != 2 || armies[1].type != 2 || starter.current != -1 || starter.remaining != 0)
        return 1;
    puts("Two neutral garrisons produced. Low treasury prevented the next order.");
    return 0;
}
