#include "hero_inventory.h"
#include "new_world.h"
#include <stdio.h>

static W2cTurn turn;
static W2cArmyWorld world;
static W2cNewWorld map;
static W2cSelection selection;
static W2cMovement movement;
static W2cSearch rules;
static W2cSelectedArmy armies[2];
static W2cItem items[22];
static uint16_t tiles[2];
static uint8_t classes[1], overlay[2];

static int check_inventory(void)
{
    turn.world = &world;
    turn.world_map = &map;
    turn.economy.items = items;
    world.army_count = 2;
    world.armies = armies;
    world.tiles = tiles;
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &rules;
    movement.map.classes = classes;
    map.overlay = overlay;
    rules.current_side = armies[0].owner = 2;
    armies[0].type = 28;
    armies[1].type = 28;
    items[2].power = items[3].power = 8;
    items[2].location = items[3].location = 3;
    items[15].location = 1;
    items[15].power = 2;
    items[15].amount = 3;
    items[16].location = 3;
    items[16].power = 1;
    items[16].amount = 2;
    items[18].location = 1;
    items[18].x = 1;
    w2c_listHeroInventory(&turn, 0, 1);
    if (turn.economy.carried_count != 4 || turn.economy.carried[0] != 2 ||
        turn.economy.carried[1] != 3 || turn.economy.carried[2] != 16 || turn.economy.carried[3] != 15)
        return 0;
    if (w2c_pickUpHeroItem(&turn, 1, 15) || w2c_pickUpHeroItem(&turn, 0, 18) ||
        !w2c_pickUpHeroItem(&turn, 0, 15) || w2c_heroCommandItems(&turn, 0) != 5 ||
        w2c_heroBattleItems(&turn, 0) != 2)
        return 0;
    for (int i = 0; i < 4; ++i) {
        static const uint8_t forbidden[] = {2, 3, 10, 11};
        classes[0] = forbidden[i];
        if (w2c_plantStandard(&turn, 0) || overlay[0] || items[2].location != 3)
            return 0;
    }
    classes[0] = 0;
    overlay[0] = 0x21;
    if (!w2c_plantStandard(&turn, 0) || overlay[0] != 0x61 || items[2].location != 1 ||
        w2c_plantStandard(&turn, 0) || w2c_heroCommandItems(&turn, 0) != 4 ||
        !w2c_pickUpHeroItem(&turn, 0, 2) || overlay[0] != 0x21)
        return 0;
    /* A deep-water drop removes only the item's location byte. */
    classes[0] = 2;
    items[16].x = 17;
    items[16].y = 9;
    return w2c_dropHeroItem(&turn, 0, 16) && items[16].location == 0 && items[16].x == 17 &&
           items[16].y == 9 && !w2c_dropHeroItem(&turn, 0, 16) && w2c_heroBattleItems(&turn, 0) == 0;
}

int main(void)
{
    if (!check_inventory()) {
        puts("Hero inventory comparison failed.");
        return 1;
    }
    return 0;
}
