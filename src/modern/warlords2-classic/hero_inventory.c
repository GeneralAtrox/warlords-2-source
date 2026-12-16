#include "hero_inventory.h"
#include "new_world.h"
#include "quests.h"
#include <stddef.h>

static W2cSelectedArmy *owned_hero(W2cTurn *t, int index)
{
    W2cArmyWorld *world = t->world;
    if (!t->economy.items || index < 0 || index >= world->army_count)
        return NULL;
    W2cSelectedArmy *a = &world->armies[index];
    if (a->owner != world->selection->movement->search->current_side || a->type != 28 ||
        a->position.x < 0 || a->position.x >= W2C_MAP_WIDTH || a->position.y < 0 ||
        a->position.y >= W2C_MAP_HEIGHT)
        return NULL;
    return a;
}

static unsigned army_square(const W2cSelectedArmy *a)
{
    return (unsigned)a->position.y * W2C_MAP_WIDTH + a->position.x;
}

/* 1.02 7563:08c7: item `index` (none when negative) becomes carried (location 3) by the holder, whose army
   index (found scanning down from the army count) is the carrier; a holder outside the armies leaves the carrier.
   The eight standards (index below 8) clear the standard bit of the holder's tile. */
void w2c_pickUpHeroItem(W2cTurn *t, const W2cSelectedArmy *holder, int index)
{
    if (index < 0)
        return;
    W2cItem *item = &t->economy.items[index];
    item->location = 3;
    for (int i = t->world->army_count; i-- > 0;)
        if (&t->world->armies[i] == holder) {
            item->carrier = (int16_t)i;
            break;
        }
    if (index < 8)
        t->world_map->overlay[(uint16_t)(holder->position.y * W2C_MAP_WIDTH + holder->position.x)] &= (uint8_t)~0x40;
}

int w2c_takeHeroItem(W2cTurn *t, int hero, int index)
{
    W2cSelectedArmy *a = owned_hero(t, hero);
    if (!a || index < 0 || index >= 22)
        return 0;
    W2cItem *item = &t->economy.items[index];
    if (item->location != 1 || item->x != a->position.x || item->y != a->position.y)
        return 0;
    w2c_pickUpHeroItem(t, a, index);
    w2c_checkQuest(t, W2C_QUEST_TAKE_ITEM, hero, index);
    return 1;
}

int w2c_dropHeroItem(W2cTurn *t, int hero, int index)
{
    W2cSelectedArmy *a = owned_hero(t, hero);
    if (!a || index < 0 || index >= 22)
        return 0;
    W2cItem *item = &t->economy.items[index];
    if (item->location != 3 || item->carrier != hero)
        return 0;
    unsigned square = army_square(a);
    int terrain = t->world->selection->movement->map.classes[(uint8_t)t->world->tiles[square]];
    if (terrain == 2)
        item->location = 0;
    else {
        item->location = 1;
        item->carrier = 0;
        item->x = a->position.x;
        item->y = a->position.y;
    }
    return 1;
}

int w2c_plantStandard(W2cTurn *t, int hero)
{
    W2cSelectedArmy *a = owned_hero(t, hero);
    if (!a)
        return 0;
    unsigned square = army_square(a);
    int terrain = t->world->selection->movement->map.classes[(uint8_t)t->world->tiles[square]];
    uint8_t *overlay = &t->world_map->overlay[square];
    if (terrain == 2 || terrain == 3 || terrain == 10 || terrain == 11 || (*overlay & 0x40))
        return 0;
    w2c_listHeroItems(t, hero, 0);
    int side = a->owner;
    W2cItem *standard = &t->economy.items[side];
    if (standard->location != 3 || standard->carrier != hero)
        return 0;
    standard->x = a->position.x;
    standard->y = a->position.y;
    standard->location = 1;
    standard->carrier = 0;
    *overlay |= 0x40;
    return 1;
}

int w2c_heroBattleItems(W2cTurn *t, int hero)
{
    w2c_listHeroItems(t, hero, 0);
    int points = 0;
    for (int i = 0; i < t->economy.carried_count; ++i) {
        const W2cItem *item = &t->economy.items[t->economy.carried[i]];
        if (item->power == 1)
            points += item->amount;
    }
    return points;
}

int w2c_heroCommandItems(W2cTurn *t, int hero)
{
    w2c_listHeroItems(t, hero, 0);
    int points = 0;
    for (int i = 0; i < t->economy.carried_count; ++i) {
        const W2cItem *item = &t->economy.items[t->economy.carried[i]];
        if (item->power == 2)
            points += item->amount;
        if (item->power == 8)
            ++points;
    }
    return points;
}
