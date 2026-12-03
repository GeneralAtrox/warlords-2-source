#include "new_world.h"
#include "combat.h"
#include "turn.h"
#include "search.h"
#include <stdlib.h>
#include <string.h>

void w2c_clearSingleArmyGroups(W2cTurn *t)
{
    W2cArmyWorld *world = t->world;
    int side = world->selection->movement->search->current_side;
    int16_t members[255] = {0};
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &world->armies[i];
        if (a->owner == side && a->position.x >= 0 && a->reserved > 1 && a->reserved < 255)
            ++members[a->reserved];
    }
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &world->armies[i];
        if (a->owner == side && a->position.x >= 0 && a->reserved > 1 && a->reserved < 255 &&
            members[a->reserved] == 1)
            a->reserved = 0;
    }
}

static W2cSelectedArmy *w2c_findNextAvailableArmy(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    int side = world->selection->movement->search->current_side;
    W2cPoint origin = turn->computer->last_army;
    W2cSelectedArmy *nearest[2] = {NULL, NULL};
    int best[2] = {10000, 10000};
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &world->armies[i];
        if (a->owner != side || a->position.x < 0 || !(a->flags & 1) || (a->flags & 0x40))
            continue;
        int visited = !!(a->flags & 0x200);
        int distance = abs(a->position.x - origin.x) + abs(a->position.y - origin.y);
        if (!distance)
            distance = 9000;
        if (distance < best[visited]) {
            best[visited] = distance;
            nearest[visited] = a;
        }
    }
    W2cSelectedArmy *next = nearest[0] ? nearest[0] : nearest[1];
    if (next) {
        turn->computer->last_army = next->position;
        if (!nearest[0])
            for (int i = world->army_count; i-- > 0;)
                if (world->armies[i].owner == side)
                    world->armies[i].flags &= (uint16_t)~0x200u;
    }
    return next;
}

int w2c_selectNextArmy(W2cTurn *turn)
{
    W2cSelection *selection = turn->world->selection;
    W2cSelectedArmy *next = w2c_findNextAvailableArmy(turn);
    if (next)
        w2c_selectArmyGroup(turn,next);
    else
        selection->leader = NULL;
    if (turn->tutorial && (selection->leader || selection->movement->search->edition != W2C_CLASSIC_111)) {
        turn->tutorial_flags |= 8;
        if (selection->leader) {
            W2cPoint origin = selection->leader->position;
            for (uint8_t i = 0; !(turn->tutorial_flags & 0x10) && i < 8; ++i) {
                W2cPoint p = origin;
                if (!w2c_lordsCurmv0(&p,i))
                    continue;
                int city = w2c_getCityAt(turn,p);
                if (city >= 0 && selection->movement->search->cities[city].owner !=
                                 selection->movement->search->current_side)
                    turn->tutorial_flags |= 0x10;
            }
            uint16_t tile = turn->world->tiles[(unsigned)origin.y * W2C_MAP_WIDTH + origin.x];
            if (selection->leader->type == 28 && selection->movement->map.classes[(uint8_t)tile] == 11)
                turn->tutorial_flags |= 0x80;
        }
    }
    return 1;
}

int w2c_defendSelectedArmies(W2cTurn *turn)
{
    W2cSelection *selection = turn->world->selection;
    if (!selection->leader)
        return 0;
    for (int i = 0; i < (selection->multiple ? 8 : 1); ++i) {
        W2cSelectedArmy *a = selection->multiple ? selection->armies[i] : selection->leader;
        if (a) {
            a->flags &= (uint16_t)~1u;
            a->reserved = 1;
        }
    }
    return w2c_selectNextArmy(turn);
}

int w2c_markSelectedArmiesDone(W2cSelection *selection)
{
    if (!selection->leader)
        return 0;
    for (int i = 0; i < (selection->multiple ? 8 : 1); ++i) {
        W2cSelectedArmy *a = selection->multiple ? selection->armies[i] : selection->leader;
        if (a)
            a->flags |= 0x40;
    }
    if (selection->multiple) {
        selection->preview.count = 0;
        if (selection->notify)
            selection->notify(selection, W2C_REDRAW_ORDERS);
    }
    return 1;
}

void w2c_skipArmyGroup(W2cTurn *turn)
{
    w2c_markSelectedArmiesDone(turn->world->selection);
    w2c_selectNextArmy(turn);
}

void w2c_moveAssignedGroups(W2cTurn *turn)
{
    W2cSelection *selection = turn->world->selection;
    if (selection->leader && selection->leader->destination.x >= 0)
        w2c_moveHumanSelection(turn, selection->leader->destination);
    W2cSelectedArmy *a;
    while ((a = w2c_nextComputerArmy(turn)) != NULL) {
        a->flags |= 0x200;
        if (a->destination.x >= 0) {
            if (w2c_selectArmyGroup(turn, a))
                w2c_moveHumanSelection(turn, selection->leader->destination);
        }
    }
}

int w2c_armyGroupCanFly(W2cTurn *turn, W2cSelectedArmy *const *armies, const int16_t *included,
                        int16_t count)
{
    int all_fly = 1, all_nonheroes_fly = 1, has_flyer = 0, hero_flight = 0;
    for (int i = 0; i < count; ++i) {
        W2cSelectedArmy *army = armies[i];
        if (!army || !included[i])
            continue;
        int flyer = turn->unit_traits[6 * army->type];
        if (army->type == 28 && w2c_heroFlightItems(turn, (int16_t)(army - turn->world->armies)))
            hero_flight = 1;
        if (flyer && !(army->flags & 0x1000))
            has_flyer = 1;
        else
            all_fly = 0;
        if (army->type != 28 && !flyer)
            all_nonheroes_fly = 0;
    }
    return hero_flight || all_fly || (all_nonheroes_fly && has_flyer);
}

static int can_sink_at(const W2cArmyWorld *world, W2cPoint tile)
{
    uint16_t value = world->tiles[(unsigned)tile.y * W2C_MAP_WIDTH + tile.x];
    return world->selection->movement->map.classes[(uint8_t)value] == 2 || (value & 0x8000);
}

static int sink_at(W2cTurn *turn, W2cPoint tile, int first)
{
    const int16_t included[8] = {1,1,1,1,1,1,1,1};
    W2cSelectedArmy *armies[8];
    W2cArmyWorld *world = turn->world;
    int count = 0, sunk = 0;
    for (int i = world->army_count; i-- > first;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->owner == world->selection->movement->search->current_side &&
            army->position.x == tile.x && army->position.y == tile.y && count < 8)
            armies[count++] = army;
    }
    if (!w2c_armyGroupCanFly(turn, armies, included, (int16_t)count)) {
        for (int i = 0; i < count; ++i) {
            W2cSelectedArmy *army = armies[i];
            if (!(army->flags & 0x1000) && army->type != 28 && !turn->unit_traits[6 * army->type]) {
                w2c_releaseArmy(army);
                ++sunk;
            }
        }
    }
    return sunk;
}

int w2c_sinkUnsupportedArmies(W2cTurn *turn, W2cPoint tile)
{
    W2cArmyWorld *world = turn->world;
    int sunk = 0;
    if (tile.x < 0 || tile.y < 0) {
        /* The original whole-map loops both stop before pool slot zero. */
        for (int i = world->army_count; i-- > 1;) {
            W2cSelectedArmy *army = &world->armies[i];
            if (army->owner == world->selection->movement->search->current_side &&
                army->position.x >= 0 && army->position.y >= 0 && can_sink_at(world, army->position))
                sunk += sink_at(turn, army->position, 1);
        }
    } else if (can_sink_at(world, tile))
        sunk = sink_at(turn, tile, 0);
    if (sunk) {
        W2cSelection *selection = world->selection;
        turn->selected_hero = selection->leader = NULL;
        memset(selection->armies, 0, sizeof(selection->armies));
        selection->multiple = world->group_count = 0;
        w2c_refreshMapOwners(world);
        if (selection->notify)
            selection->notify(selection, W2C_REDRAW_ORDERS);
        if (turn->service)
            turn->service(turn, W2C_SHOW_ARMIES_SUNK, (int16_t)sunk);
    }
    return sunk != 0;
}

void w2c_fortifyStationaryArmies(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    const W2cMovement *movement = world->selection->movement;
    const W2cSearch *rules = movement->search;
    for (int i = world->army_count; i-- > 0;) {
        const W2cSelectedArmy *army = &world->armies[i];
        if (army->owner != rules->current_side || (army->flags & 1) ||
            army->movement_points < army->base_movement ||
            (unsigned)army->position.x >= W2C_MAP_WIDTH || (unsigned)army->position.y >= W2C_MAP_HEIGHT)
            continue;
        unsigned index = (unsigned)army->position.y * W2C_MAP_WIDTH + army->position.x;
        unsigned terrain = movement->map.classes[(uint8_t)world->tiles[index]];
        if (terrain == 1 || terrain == 4 || terrain == 5 || terrain == 7 || terrain == 8 || terrain == 9 ||
            (rules->visibility[index] & 31))
            world->tiles[index] |= 0x2000;
    }
}

void w2c_resetMovement(W2cTurn *t)
{
    W2cArmyWorld *w = t->world;
    W2cSearch *rules = w->selection->movement->search;
    int side = rules->current_side;
    for (int i = w->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &w->armies[i];
        if (a->owner != side || a->position.x < 0)
            continue;
        int carry = a->movement_points < 3 ? a->movement_points : 2;
        a->movement_points = (int8_t)(carry + (a->flags & 0x1000 ? 20 : a->base_movement));
        if (a->destination.x == a->position.x && a->destination.y == a->position.y)
            a->destination.x = a->destination.y = -1;
    }
    for (int i = w->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &w->armies[i];
        if (a->owner != side || a->type != 28 || !w2c_heroDoubleMoveItems(t, i))
            continue;
        int16_t count;
        w2c_armiesAtTile(w, a->position, &count);
        for (int j = 0; j < count && j < 8; ++j) {
            W2cSelectedArmy *member = w->tile_armies[j];
            int new_points = member->movement_points + member->base_movement;
            if (rules->edition != W2C_CLASSIC_102 && new_points > 99)
                new_points = 99;
            member->movement_points = (int8_t)new_points;
        }
    }
    for (int i = w->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &w->armies[i];
        if (a->owner == side &&
            (a->movement_points > 99 || (rules->edition != W2C_CLASSIC_102 && a->movement_points < 0)))
            a->movement_points = 99;
    }
}

void w2c_scoreDiplomacy(W2cTurn *t)
{
    int side = t->world->selection->movement->search->current_side;
    for (int i = 0; i < 8; ++i) {
        unsigned own = t->diplomacy[8 * side + i], other = t->diplomacy[8 * i + side];
        unsigned current = own & 3, offered = (own >> 2) & 3;
        if (i == side || offered >= current || offered >= ((other >> 2) & 3))
            continue;
        int faces;
        if (current == 2 && offered == 0)
            faces = 10;
        else if ((current == 1 && offered == 0) || (current == 2 && offered == 1))
            faces = 2;
        else
            continue;
        int gain = t->service(t, W2C_ROLL_DIPLOMACY, faces) + (faces == 10 ? 10 : 1);
        t->diplomacy_score[side] = (int16_t)((uint16_t)t->diplomacy_score[side] + (uint16_t)gain);
    }
}

void w2c_resetArmyOrderFlags(W2cTurn *t)
{
    int side = t->world->selection->movement->search->current_side;
    for (int i = t->world->army_count; i-- > 0;)
        if (t->world->armies[i].owner == side)
            t->world->armies[i].flags &= (uint16_t)~0x240u;
    if (t->computer)
        t->computer->last_army = t->home[side];
}

void w2c_endTurn(W2cTurn *t)
{
    if (t->game_over || (t->computer && (t->computer->encounter_result ||
                      (t->computer->combat && t->computer->combat->capture_pending))))
        return;
    W2cSelection *s = t->world->selection;
    w2c_scoreDiplomacy(t);
    t->service(t, W2C_END_TURN_DISPLAY, 0);
    if (t->world_map)
        w2c_saveSideExploration(t);
    s->leader = 0;
    t->selected_hero = 0;
    memset(s->armies, 0, sizeof(s->armies));
    t->service(t, W2C_END_TURN_REDRAW, 0);
    int humans = 0;
    for (int i = 0; i < 8; ++i)
        if (t->active[i] && !t->levels[i])
            ++humans;
    if (humans > 1 && s->movement->search->hidden_map)
        t->service(t, W2C_END_HOTSEAT_DISPLAY, 0);
    w2c_nextSide(t);
    w2c_turnLoop(t);
}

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
