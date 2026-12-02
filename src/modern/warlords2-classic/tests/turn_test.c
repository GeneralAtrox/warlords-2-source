#include "turn.h"
#include "search.h"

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

int main(void)
{
    static uint8_t diplomacy[80], classes[256], flight[29];
    static int8_t strength[9 * 29];
    static int16_t costs[12];
    W2cSelectedArmy army = {{10, 10}, {-1, -1}, 8, 4, 5, 0};
    W2cTurn turn;
    W2cArmyWorld world;
    W2cSelection selection;
    W2cMovement movement;
    W2cSearch rules;
    memset(&turn, 0, sizeof(turn));
    memset(&world, 0, sizeof(world));
    memset(&selection, 0, sizeof(selection));
    memset(&movement, 0, sizeof(movement));
    memset(&rules, 0, sizeof(rules));
    for (unsigned i = 0; i < W2C_MAP_WIDTH * W2C_MAP_HEIGHT; ++i)
        tiles[i] = 7;
    classes[7] = 7;
    costs[7] = 1;
    rules.edition = W2C_CLASSIC_111;
    rules.current_side = 2;
    rules.visibility = flags;
    movement.cache = &cache;
    movement.weights = weights;
    movement.terrain = terrain;
    movement.map.tiles = tiles;
    movement.map.classes = classes;
    movement.map.move_cost = costs;
    movement.search = &rules;
    selection.movement = &movement;
    selection.leader = selection.armies[0] = &army;
    selection.status = 1;
    world.selection = &selection;
    world.armies = &army;
    world.army_count = world.group_count = 1;
    world.tiles = tiles;
    world.diplomacy = diplomacy;
    world.strength = strength;
    world.can_fly = flight;
    turn.world = &world;
    turn.diplomacy = diplomacy;
    turn.round = 1;
    turn.active[2] = turn.active[5] = 1;
    turn.levels[2] = 1;
    turn.service = play_turn;
    w2c_setTurnOrder(&turn);
    turn.order_index = 3;
    w2c_turnLoop(&turn);
    if (computer_turns != 1 || move_result != 0 || turn.displayed_side != 5 || army.position.x != 14 ||
        army.position.y != 10 || army.movement_points != 4 ||
        (tiles[10 * W2C_MAP_WIDTH + 14] & 0x1f00) != 0x1500)
        return 1;
    printf("Round %u, side %d: army moved from (10,10) to (%d,%d), %d movement points remain.\n",
           (unsigned)turn.round, turn.displayed_side, army.position.x, army.position.y, army.movement_points);
    return 0;
}
