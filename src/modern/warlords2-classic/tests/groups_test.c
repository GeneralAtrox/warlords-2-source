#include "groups.h"
#include "search.h"
#include <stdio.h>

#define CHECK(condition)                                                                                \
    do {                                                                                                \
        if (!(condition)) {                                                                             \
            fprintf(stderr, "Group check failed on line %d\n", __LINE__);                               \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)

int main(void)
{
    static W2cTurn turn;
    static W2cArmyWorld world;
    static W2cSelection selection;
    W2cSearch rules = {0};
    static W2cMovement movement;
    W2cSelectedArmy armies[3] = {0};
    W2cGroupPanel panel;
    int8_t strength[9 * 29] = {0};
    uint8_t traits[29 * 6] = {0};

    turn.world = &world;
    turn.unit_traits = traits;
    world.armies = armies;
    world.army_count = 3;
    world.strength = strength;
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &rules;
    rules.current_side = 2;
    for (int i = 0; i < 3; ++i) {
        W2cSelectedArmy *a = &armies[i];
        a->owner = 2;
        a->type = (uint8_t)i;
        a->position.x = a->position.y = 10;
        a->destination.x = a->destination.y = -1;
        a->movement_points = (int8_t)(4 + i);
        strength[29 * 2 + i] = (int8_t)(6 - i);
    }
    selection.leader = &armies[1];
    w2c_openGroupPanel(&turn, &panel);
    CHECK(panel.count == 3 && panel.first_selected == 1 && panel.army[0] == &armies[0]);
    w2c_joinTileGroups(&turn, &panel);
    CHECK(world.group_count == 3 && selection.leader == &armies[0]);
    CHECK(armies[0].reserved == 2 && armies[1].reserved == 2 && armies[2].reserved == 2);
    w2c_splitTileGroups(&turn, &panel);
    CHECK(world.group_count == 1 && panel.selected[0]);
    CHECK(!armies[0].reserved && !armies[1].reserved && !armies[2].reserved);
    w2c_toggleGroupArmy(&turn, &panel, 0);
    CHECK(world.group_count == 1 && selection.leader == &armies[0]);
    w2c_toggleGroupArmy(&turn, &panel, 2);
    CHECK(world.group_count == 2 && selection.armies[1] == &armies[2]);
    CHECK(panel.border[0] == 1 && panel.border[1] == -1 && !panel.border[2]);
    w2c_selectGroupPortrait(&turn, &panel, 2);
    CHECK(world.group_count == 1 && selection.leader == &armies[1]);
    CHECK(w2c_freeArmyGroupId(&turn, 0) == 1 && w2c_freeArmyGroupId(&turn, 1) == 2);
    return 0;
}
