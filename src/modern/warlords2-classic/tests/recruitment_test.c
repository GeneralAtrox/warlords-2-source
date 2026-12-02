#include "recruitment.h"
#include "search.h"
#include <stdio.h>

static unsigned int events[W2C_TUTORIAL_PRODUCTION_MESSAGE + 1];
static int16_t service(W2cTurn *turn, W2cTurnEvent event, int16_t argument)
{
    (void)turn;
    (void)argument;
    ++events[event];
    return 0;
}

int main(void)
{
    static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
    static uint8_t visibility[W2C_MAP_WIDTH * W2C_MAP_HEIGHT], classes[256], traits[29 * 6];
    static int8_t strength[9 * 29];
    static int16_t costs[12] = {1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2};
    static W2cTurn turn;
    W2cCity cities[2] = {{{12, 23}, 2}, {{57, 93}, 2}};
    W2cCityProduction orders[2] = {{{3, -1, -1, -1}, {1}, {7}, {14}, {20}}};
    W2cSelectedArmy armies[2] = {0};
    W2cRecruit report[2];
    W2cArmyWorld world = {0};
    W2cSearch rules = {0};
    W2cMovement movement = {0};
    W2cSelection selection = {0};
    armies[0].owner = armies[1].owner = 255;
    movement.map.tiles = tiles;
    movement.map.classes = classes;
    movement.map.move_cost = costs;
    movement.search = &rules;
    rules.visibility = visibility;
    rules.cities = cities;
    rules.city_count = 2;
    rules.current_side = 2;
    selection.movement = &movement;
    world.selection = &selection;
    world.armies = armies;
    world.army_capacity = 2;
    world.strength = strength;
    world.tiles = tiles;
    turn.world = &world;
    turn.gold[2] = 100;
    turn.recruits = report;
    turn.recruit_capacity = 2;
    turn.production = orders;
    turn.unit_traits = traits;
    turn.service = service;
    turn.round = 1;
    w2c_humanProductionPhase(&turn, 0);
    if (events[W2C_OPEN_HOME_PRODUCTION] != 1 || world.army_count)
        return 1;
    if (!w2c_setCityProduction(&turn, 0, 3, 0, -1))
        return 2;
    orders[0].vectoring = 1;
    orders[0].vector_target = cities[1].position;
    ++turn.round;
    w2c_humanProductionPhase(&turn, 0);
    if (turn.recruit_count != 1 || report[0].kind != 1 || report[0].army != armies ||
        report[0].destination != 1 || armies[0].arrival != 101 || armies[0].position.x != -1)
        return 3;
    ++turn.round;
    w2c_humanProductionPhase(&turn, 0);
    if (turn.recruit_count || armies[0].arrival != 102)
        return 4;
    ++turn.round;
    w2c_humanProductionPhase(&turn, 0);
    if (turn.recruit_count != 1 || report[0].kind != 0 || armies[0].position.x != 57 ||
        armies[0].position.y != 93 || armies[0].arrival != 255 || armies[0].movement_points != 14 ||
        armies[0].strength != 7 || armies[0].upkeep != 10 || events[W2C_SHOW_PRODUCTION_REPORT] != 2)
        return 5;
    puts("Human opening production choice, vector dispatch, delay and arrival matched.");
    return 0;
}
