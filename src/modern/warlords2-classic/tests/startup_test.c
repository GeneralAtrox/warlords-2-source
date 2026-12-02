#include "startup.h"
#include <stdio.h>
#include <string.h>

static int16_t maximum_roll(void *context, int16_t faces, int16_t adjustment)
{
    (void)context;
    return faces + adjustment;
}

static int exercise(W2cSearchEdition edition)
{
    static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
    static uint8_t records[29 * 62], traits[29 * 6], classes[256], relations[64];
    static W2cTurn turn;
    W2cCity cities[2] = {{{12, 23}, 15}, {{35, 50}, 15}};
    W2cCityProduction orders[2] = {{{5, 1, 2, -1}}, {{1, 2, -1, -1}}};
    W2cSelectedArmy armies[12] = {0};
    uint8_t defence[2] = {0};
    W2cSearch rules = {0};
    W2cMovement movement = {0};
    W2cSelection selection = {0};
    W2cArmyWorld world = {0};
    W2cStartup s = {&turn, NULL, NULL, records, 1, maximum_roll, NULL};
    s.cities = cities;
    s.defence = defence;
    memset(&turn, 0, sizeof(turn));
    for (int i = 0; i < 29; ++i) {
        uint8_t *row = records + 62 * (28 - i);
        row[0] = (uint8_t)i;
        row[22] = 4;
        row[24] = 2;
        row[26] = 8;
        row[28] = 12;
        row[30] = (uint8_t)(29 - i);
        row[54] = (uint8_t)(i % 2);
    }
    for (int i = 0; i < 12; ++i)
        armies[i].owner = 255;
    for (int i = 0; i < 8; ++i)
        turn.home[i].x = turn.home[i].y = -1;
    for (int i = 0; i < 256; ++i)
        classes[i] = 10;
    rules.cities = cities;
    rules.city_count = 2;
    rules.current_side = 2;
    rules.edition = edition;
    movement.search = &rules;
    movement.map.tiles = tiles;
    movement.map.classes = classes;
    selection.movement = &movement;
    world.armies = armies;
    world.army_capacity = 12;
    world.selection = &selection;
    world.tiles = tiles;
    turn.world = &world;
    turn.production = orders;
    turn.unit_traits = traits;
    turn.diplomacy = relations;
    memset(relations, 0xdc, sizeof(relations));
    turn.round = 1;
    turn.gold[2] = 100;
    turn.active[2] = 1;
    turn.home[2] = cities[0].position;
    w2c_buildArmyMoveFlags(records, traits);
    w2c_setupCapitals(&s);
    w2c_setupGarrisons(&s);
    w2c_diplomacyInit(&turn, 0);
    if (turn.capitol[2].x != 12 || turn.capitol[0].x != -1 || cities[0].owner != 2 || cities[1].owner != 2 ||
        defence[0] != 1 || orders[0].units[0] != 2 || orders[0].units[1] != 1 || orders[0].units[2] != -1 ||
        traits[6] != 1 || traits[12] != 0 || relations[0] != 0xca || relations[63] != 0xca)
        return 1;
    if (world.army_count != (edition == W2C_CLASSIC_111 ? 8 : 2))
        return 1;
    for (int i = 0; i < world.army_count; ++i)
        if (armies[i].owner != 2 || armies[i].type != 1 || armies[i].movement_points != 0 ||
            armies[i].upkeep != 4)
            return 1;
    return 0;
}

int main(void)
{
    if (exercise(W2C_CLASSIC_102) || exercise(W2C_CLASSIC_111))
        return 1;
    puts("Capitals, production options, opening defenders and diplomacy matched.");
    return 0;
}
