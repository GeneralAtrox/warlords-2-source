#include "new_world.h"
#include "combat.h"
#include "turn.h"
#include "search.h"
#include <stdlib.h>
#include <string.h>

void w2c_stackMovementMode(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *s = world->selection;
    int all_fly = 1, all_nonheroes_fly = 1, has_flyer = 0, hero_flight = 0, embarked = 0, terrain_free = 0,
        bonus = 0;
    world->group_count = 0;
    s->group_movement_points = 100;
    turn->selected_hero = s->leader->type == 28 ? s->leader : 0;
    for (int i = 0; i < 8; ++i) {
        W2cSelectedArmy *a = s->armies[i];
        if (!a)
            continue;
        ++world->group_count;
        if (a->movement_points < s->group_movement_points)
            s->group_movement_points = a->movement_points;
        const uint8_t *traits = turn->unit_traits + 6 * a->type;
        if (a->type == 28) {
            if (w2c_heroFlightItems(turn, (int16_t)(a - world->armies)))
                hero_flight = 1;
            if (!turn->selected_hero)
                turn->selected_hero = a;
        } else if (!traits[0])
            all_nonheroes_fly = 0;
        if (a->flags & 0x1000)
            embarked = 1;
        if (traits[0] && !(a->flags & 0x1000))
            has_flyer = 1;
        else
            all_fly = 0;
        if (traits[3])
            terrain_free = 1;
        if (traits[2])
            bonus |= 1;
        if (traits[1])
            bonus |= 2;
    }
    s->multiple = world->group_count > 1;
    s->status = 1;
    s->bonus = 0;
    if (embarked)
        s->bonus = 8;
    else if (terrain_free)
        s->status = 0;
    else if (hero_flight || all_fly || (all_nonheroes_fly && has_flyer))
        s->status = 2;
    else
        s->bonus = (int16_t)bonus;
    for (int i = 0; i < 8; ++i)
        if (s->armies[i])
            s->armies[i]->destination = s->leader->destination;
    if (!turn->levels[s->movement->search->current_side] && s->leader->destination.x >= 0 &&
        s->leader->destination.y >= 0) {
        W2cMove move;
        w2c_setMoveData(s, &move);
        w2c_testMovement(s->movement, &move);
        s->preview.affordable = w2c_generateCosting(&move, s->movement->terrain, s->group_movement_points, 0);
        w2c_projectRoute(&s->preview, s->leader->position, move.path);
    } else
        s->preview.affordable = s->preview.count = s->preview.cursor = 0;
}


/* Human route command. A spent group is marked done and deselected. The tutorial
 * also records the first adjacent foreign city and the first hero on a site. */
int w2c_moveHumanSelection(W2cTurn *t, W2cPoint destination)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    if (!s->leader || destination.x < 0 || destination.y < 0 ||
        destination.x >= W2C_MAP_WIDTH || destination.y >= W2C_MAP_HEIGHT)
        return 0;
    if (!destination.x && !destination.y && s->mouse_position) {
        W2cPoint mouse;
        s->mouse_position(s, &mouse);
        destination.x = s->viewport.x + (mouse.x - 16) / 40;
        destination.y = s->viewport.y + (mouse.y - 30) / 40;
    }
    int result = w2c_moveStack(w, destination, 0);
    W2cSelectedArmy *a = s->leader;
    if (a->destination.x == a->position.x && a->destination.y == a->position.y)
        a->destination.x = a->destination.y = -1;
    if (result == 2) {
        w2c_markSelectedArmiesDone(s);
        s->leader = NULL;
    } else if (t->tutorial) {
        if (!(t->tutorial_flags & 16))
            for (uint8_t i = 0; i < 8; ++i) {
                W2cPoint adjacent = a->position;
                if (!w2c_lordsCurmv0(&adjacent, i))
                    continue;
                int city = w2c_getCityAt(t, adjacent);
                if (city >= 0 && s->movement->search->cities[city].owner != s->movement->search->current_side) {
                    t->tutorial_flags |= 16;
                    break;
                }
            }
        if (a->type == 28) {
            unsigned square = (unsigned)a->position.y * W2C_MAP_WIDTH + a->position.x;
            if (s->movement->map.classes[(uint8_t)w->tiles[square]] == 11)
                t->tutorial_flags |= 128;
        }
    }
    return result;
}

int w2c_stepSelectedGroup(W2cTurn *t, uint8_t direction)
{
    W2cSelection *s = t->world->selection;
    if (!s->leader || direction >= 8)
        return 0;
    W2cPoint destination = s->leader->position;
    w2c_lordsCurmv0(&destination, direction);
    int result = w2c_moveHumanSelection(t, destination);
    if (result == 3)
        w2c_attackHostileArmy(t);
    else if (result == 5)
        w2c_attackCity(t);
    if (s->multiple)
        for (int i = 0; i < 8; ++i)
            if (s->armies[i])
                s->armies[i]->destination.x = s->armies[i]->destination.y = -1;
    if (s->leader)
        s->leader->destination.x = s->leader->destination.y = -1;
    return result;
}
