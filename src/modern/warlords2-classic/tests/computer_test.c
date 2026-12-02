#include "computer.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static W2cTurn turn;
    static W2cComputer ai;
    static W2cNewWorld map;
    static W2cArmyWorld world;
    static W2cSelection selection;
    static W2cMovement movement;
    static W2cSearch rules;
    static W2cCity cities[7];
    static W2cCityProduction queues[7];
    static int8_t grades[9 * 29];
    static uint8_t traits[29 * 6], classes[256], visibility[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
    static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
    W2cRandom random;
    turn.computer = &ai;
    turn.world_map = &map;
    turn.world = &world;
    turn.production = queues;
    turn.unit_traits = traits;
    world.tiles = tiles;
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &rules;
    movement.map.classes = classes;
    movement.map.tiles = tiles;
    rules.visibility = visibility;
    rules.cities = cities;
    rules.city_count = 7;
    ai.random = &random;
    ai.unit_grades = grades;
    ai.card[7][8] = 1;
    ai.card[7][14] = 22;
    turn.active[0] = turn.active[7] = 1;
    turn.levels[7] = 1;
    rules.current_side = 7;
    classes[10] = 10;
    traits[3 * 6] = 1;
    for (int i = 0; i < 7; ++i) {
        cities[i].position.x = (int16_t)(10 + i * 3);
        cities[i].position.y = 10;
        cities[i].owner = i ? 15 : 7;
        tiles[10 * W2C_MAP_WIDTH + cities[i].position.x] = 10;
        queues[i].units[0] = 3;
        queues[i].time[0] = 4;
        queues[i].strength[0] = 5;
        queues[i].movement[0] = 12;
        for (int j = 1; j < 4; ++j)
            queues[i].units[j] = -1;
        map.region[i] = 15;
        memset(map.neighbour[i], 255, 6);
    }
    map.region[0] = 7;
    map.neighbour[0][0] = 1;
    turn.capitol[7] = cities[0].position;
    if (sizeof(W2cAIPlayer) != 1068 || !w2c_configureSetupSides(&turn, cities) || turn.levels[1] != 1 ||
        ai.personality[0] != 2)
        return 1;
    for (int edition = 0; edition < 3; ++edition) {
        rules.edition = (W2cSearchEdition)edition;
        grades[7 * 29] = -1;
        w2c_srand(&random, 22);
        w2c_initComputerPlayers(&turn);
        if (grades[7 * 29] != (edition == W2C_CLASSIC_111 ? -1 : 22))
            return 1;
    }
    rules.hidden_map = 1;
    ai.distribute_cities = 1;
    w2c_prepareComputerCities(&turn);
    if (ai.player[7].role[0] != 13)
        return 1;
    w2c_claimNearbyRegion(&turn);
    if (map.region[1] != 7 || map.region[2] != 15)
        return 1;
    ai.player[7].role[0] = 0;
    ai.player[7].flags[1] = 1;
    visibility[9 * W2C_MAP_WIDTH + 12] = 32;
    w2c_prepareComputerHeroes(&turn);
    w2c_evaluateComputerCities(&turn, 7);
    if (ai.player[7].role[0] != 3 || ai.player[7].flags[1] != 2 || ai.player[7].settings[1] != 1 ||
        ai.player[7].settings[3] != 6)
        return 1;
    w2c_computerProduction(&turn);
    if (queues[0].current != 3 || queues[0].remaining != 4)
        return 1;
    for (int i = 0; i < 7; ++i) {
        cities[i].owner = 7;
        ai.player[7].role[i] = 8;
        queues[i].current = 3;
        queues[i].remaining = 1;
    }
    W2cAIPlan *plan = &ai.player[7].plans[0];
    plan->active = 1;
    plan->target = 0;
    w2c_computerProduction(&turn);
    w2c_vectorPlanProduction(&turn);
    int donors = 0;
    for (int i = 0; i < 7; ++i)
        donors += queues[i].vectoring && queues[i].vector_target.x == cities[0].position.x;
    if (donors != 4 || ai.player[7].role[0] != 7)
        return 1;
    static W2cSelectedArmy army[4];
    static uint8_t diplomacy[64];
    turn.diplomacy = diplomacy;
    world.armies = army;
    world.army_count = 4;
    world.strength = grades;
    rules.hidden_map = 0;
    cities[1].owner = 0;
    diplomacy[7*8] = 2;
    if (w2c_wantedGarrison(&turn, 0) != 8)
        return 1;
    cities[1].owner = 15;
    ai.player[7].role[0] = 3;
    ai.player[7].turns_held[0] = 2;
    for (int i = 0; i < 4; ++i) {
        army[i].owner = 7;
        army[i].type = (uint8_t)(i + 1);
        army[i].flags = 1;
        army[i].base_movement = 12;
        army[i].position = cities[0].position;
        army[i].orders = 0xb0;
        army[i].strength = (int8_t)(i + 2);
    }
    int16_t input[4] = {0,1,2,3}, output[4] = {-1,-1,-1,-1};
    if (w2c_rankGarrison(&turn,0,4,input,output) != 1 || output[0] != 2)
        return 1;
    if (!w2c_positionCityGarrison(&turn,0,1) || ai.player[7].garrison[0] != 4)
        return 1;
    for (int i = 0; i < 4; ++i)
        if (army[i].orders != 0x80 || army[i].position.x != cities[0].position.x || army[i].arrival != 0)
            return 1;
    if (w2c_nextComputerArmy(&turn) != &army[3])
        return 1;
    if (!w2c_issueSoloExpeditionOrder(&turn,3,1) || army[3].orders != 0x81 ||
        army[3].vector != 2 || army[3].destination.x != cities[1].position.x)
        return 1;
    puts("Computer city production, supply routes, garrison positioning and solo army orders matched.");
    return 0;
}
