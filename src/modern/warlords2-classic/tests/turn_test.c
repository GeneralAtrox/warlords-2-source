#include "turn.h"
#include "search.h"
#include "production.h"

#include <stdio.h>
#include <string.h>

static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static uint8_t flags[W2C_MAP_WIDTH * W2C_MAP_HEIGHT], terrain[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static int16_t weights[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
static W2cPathCache cache;
static int move_result = -1, computer_turns;

static int16_t play_turn(W2cTurn *turn, W2cTurnEvent event, int16_t arg)
{
    (void)arg;
    if (event == W2C_COMPUTER_TURN)
        ++computer_turns;
    if (event == W2C_HUMAN_TURN) {
        W2cPoint target = {14, 10};
        move_result = w2c_moveStack(turn->world, target, 1);
    }
    return 0;
}

static int play_fixture(W2cSearchEdition edition)
{
    static uint8_t diplomacy[80], classes[256], flight[29];
    static int8_t strength[9 * 29];
    static int16_t costs[12];
    W2cSelectedArmy armies[3] = {{{10, 10}, {-1, -1}, 8, 4, 5, 0},
                                 {{41, 41}, {-1, -1}, 5, 2, 2, 0x1082},
                                 {{51, 47}, {-1, -1}, 12, 28, 5, 0}};
    W2cCityProduction queues[3] = {0};
    static W2cItem items[22] = {{"Gold ring", 7, 3, 3, 2}};
    const W2cCity cities[] = {{{40, 40}, 2}, {{45, 42}, 5}, {{74, 25}, 5}};
    W2cSite sites[] = {{{65, 52}, 1, 0, 0}, {{66, 52}, 0, 1, 4}, {{67, 52}, 0, 1, 32}};
    static W2cTurn turn;
    W2cArmyWorld world;
    W2cSelection selection;
    W2cMovement movement;
    W2cSearch rules;
    memset(&turn, 0, sizeof(turn));
    memset(&world, 0, sizeof(world));
    memset(&selection, 0, sizeof(selection));
    memset(&movement, 0, sizeof(movement));
    memset(&rules, 0, sizeof(rules));
    memset(&cache, 0, sizeof(cache));
    computer_turns = 0;
    move_result = -1;
    for (unsigned i = 0; i < W2C_MAP_WIDTH * W2C_MAP_HEIGHT; ++i)
        tiles[i] = 7;
    classes[7] = 7;
    classes[10] = 10;
    costs[7] = 1;
    for (int i = 0; i < 3; ++i)
        tiles[cities[i].position.y * W2C_MAP_WIDTH + cities[i].position.x] = 10;
    rules.edition = edition;
    rules.current_side = 2;
    rules.visibility = flags;
    rules.cities = cities;
    rules.city_count = 3;
    movement.cache = &cache;
    movement.weights = weights;
    movement.terrain = terrain;
    movement.map.tiles = tiles;
    movement.map.classes = classes;
    movement.map.move_cost = costs;
    movement.search = &rules;
    selection.movement = &movement;
    selection.leader = selection.armies[0] = &armies[0];
    selection.status = 1;
    world.selection = &selection;
    world.armies = armies;
    world.army_count = 3;
    world.group_count = 1;
    world.sites = sites;
    world.site_count = 3;
    world.tiles = tiles;
    world.diplomacy = diplomacy;
    world.strength = strength;
    world.can_fly = flight;
    turn.world = &world;
    turn.production = queues;
    turn.economy.items = items;
    turn.gold[2] = turn.gold[5] = 100;
    queues[0].income = 15;
    queues[1].income = 10;
    queues[2].income = 7;
    armies[0].base_movement = 6;
    armies[0].upkeep = 2;
    armies[1].upkeep = 4;
    armies[2].upkeep = 1;
    turn.diplomacy = diplomacy;
    turn.round = 1;
    turn.active[2] = turn.active[5] = 1;
    turn.capitol[2] = turn.capitol[5] = cities[0].position;
    turn.home[5].x = 47;
    turn.home[5].y = 42;
    turn.hide_sites = 1;
    turn.levels[2] = 1;
    turn.service = play_turn;
    w2c_setTurnOrder(&turn);
    turn.order_index = 3;
    w2c_turnLoop(&turn);
    if (computer_turns != 1 || move_result != 0 || turn.displayed_side != 5 || armies[0].position.x != 14 ||
        armies[0].position.y != 10 || armies[0].movement_points != 4 ||
        (tiles[10 * W2C_MAP_WIDTH + 14] & 0x1f00) != 0x1500)
        return 1;
    if (armies[1].flags != 0x82 || turn.cities_owned[2] != 1 || turn.cities_owned[5] != 2 ||
        turn.home[2].x != 40 || turn.home[2].y != 40 || turn.home[5].x != 45 || turn.home[5].y != 42 ||
        (uint8_t)tiles[52 * W2C_MAP_WIDTH + 65] != 11 || (uint8_t)tiles[52 * W2C_MAP_WIDTH + 66] != 9 ||
        (uint8_t)tiles[52 * W2C_MAP_WIDTH + 67] != 10)
        return 1;
    if (turn.gold[2] != 111 || turn.gold[5] != 120 || turn.economy.income[5] != 23 ||
        turn.economy.upkeep[5] != 3 || turn.economy.carried_count != 1 ||
        strcmp(turn.economy.carried_names[0], "Gold ring") != 0)
        return 1;
    turn.gold[5] = 32765;
    w2c_applyIncome(&turn);
    if (turn.gold[5] != (edition == W2C_CLASSIC_111 ? 30000 : 0))
        return 1;
    world.army_count = 1;
    armies[0].owner = (uint8_t)rules.current_side;
    armies[0].flags = 0;
    armies[0].base_movement = armies[0].movement_points = 12;
    unsigned square = (unsigned)armies[0].position.y * W2C_MAP_WIDTH + armies[0].position.x;
    tiles[square] = 0x1507;
    flags[square] = 0;
    w2c_fortifyStationaryArmies(&turn);
    if (tiles[square] != 0x3507)
        return 1;
    tiles[square] = 0x150a;
    w2c_fortifyStationaryArmies(&turn);
    if (tiles[square] != 0x150a)
        return 1;
    flags[square] = 8;
    w2c_fortifyStationaryArmies(&turn);
    if (tiles[square] != 0x350a)
        return 1;
    selection.leader = NULL;
    if (w2c_markSelectedArmiesDone(&selection))
        return 1;
    selection.leader = &armies[0];
    selection.armies[0] = selection.leader;
    selection.armies[7] = &armies[1];
    armies[0].flags = armies[1].flags = 1;
    selection.preview.count = 3;
    selection.multiple = 0;
    if (!w2c_markSelectedArmiesDone(&selection) || armies[0].flags != 0x41 || armies[1].flags != 1 ||
        selection.preview.count != 3)
        return 1;
    selection.multiple = 1;
    if (!w2c_markSelectedArmiesDone(&selection) || armies[0].flags != 0x41 || armies[1].flags != 0x41 ||
        selection.preview.count != 0)
        return 1;
    printf("Round %u, side %d: army moved from (10,10) to (%d,%d), %d movement points remain.\n",
           (unsigned)turn.round, turn.displayed_side, armies[0].position.x, armies[0].position.y,
           armies[0].movement_points);
    static uint8_t move_traits[29 * 6];
    turn.unit_traits = move_traits;
    world.army_count = 2;
    armies[0].flags = 0;
    armies[1].flags = 0x1000;
    armies[1].position = armies[0].position;
    armies[1].owner = (uint8_t)rules.current_side;
    classes[2] = 2;
    tiles[square] = 2;
    W2cPoint all_tiles = {-1,-1};
    if (w2c_sinkUnsupportedArmies(&turn, all_tiles) || armies[0].owner == 255)
        return 1;
    if (!w2c_sinkUnsupportedArmies(&turn, armies[0].position) || armies[0].owner != 255 ||
        armies[1].owner != rules.current_side || selection.leader || world.group_count)
        return 1;
    return 0;
}

int main(void)
{
    return play_fixture(W2C_CLASSIC_102) || play_fixture(W2C_CLASSIC_111);
}
