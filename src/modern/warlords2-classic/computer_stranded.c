#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

int w2c_chooseRescueCity(W2cTurn *t, int party_size)
{
    W2cMovement *movement = t->world->selection->movement;
    const W2cSearch *map = movement->search;
    const W2cAIPlayer *strategy = player(t);
    int side = map->current_side, best = 1000, result = -1;
    for (int i = map->city_count; i-- > 0;) {
        const W2cCity *city = &map->cities[i];
        int owner = city->owner;
        if (map_class(t, city->position) != 10 || (strategy->flags[i] & 1) ||
            strategy->settings[0x46 / 2] == i ||
            (owner != side && owner != 15 && (t->diplomacy[side * 8 + owner] & 3) != 2))
            continue;
        W2cPoint approach;
        int cost = w2c_cityApproachCost(movement, (int16_t)i, &approach, 0);
        if (approach.x < 0)
            continue;
        if (owner == side) {
            cost += strategy->role[i] == 7 ? 10 : 30;
            cost += party_size > 3 ? 100 : 0;
        } else if (w2c_estimateComputerCityAttackAt(t, i, approach) < 75)
            continue;
        if (cost < best) {
            best = cost;
            result = i;
        }
    }
    return result;
}

void w2c_sendStrandedArmyHome(W2cTurn *t, int index)
{
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    const W2cSearch *map = rules(t);
    const W2cSelectedArmy *original = &world->armies[index];
    W2cPoint from = original->position;
    int weak = original->strength < 3 || original->base_movement < 8;
    if (weak && !t->unit_traits[6 * original->type]) {
        w2c_disbandComputerArmy(t, index);
        return;
    }

    int party_size = 0, count = 0, fliers = 0, heroes = 0, regular = 0;
    int roster[8];
    for (int i = world->army_count; i-- > 0 && party_size < 8;) {
        const W2cSelectedArmy *a = &world->armies[i];
        if (a->owner != map->current_side || a->position.x != from.x || a->position.y != from.y)
            continue;
        ++party_size;
        if (a->movement_points < 8)
            continue;
        roster[count++] = i;
        if (t->unit_traits[6 * a->type])
            ++fliers;
        else if (a->type == 28)
            ++heroes;
        else
            ++regular;
    }
    if (!party_size)
        return;
    if (party_size < 2 && weak) {
        w2c_disbandComputerArmy(t, index);
        return;
    }
    if (fliers && heroes && regular) {
        int kept = 0;
        for (int i = 0; i < count; ++i) {
            const W2cSelectedArmy *a = &world->armies[roster[i]];
            if (a->type == 28 || t->unit_traits[6 * a->type])
                roster[kept++] = roster[i];
        }
        count = kept;
    }
    if (!count)
        return;

    memset(s->armies, 0, sizeof(s->armies));
    for (int i = 0; i < count; ++i)
        s->armies[i] = &world->armies[roster[i]];
    s->leader = s->armies[0];
    w2c_stackMovementMode(t);

    int span = t->selected_hero ? 50 : original->strength / 2 * 10;
    for (int i = map->city_count; i-- > 0;) {
        W2cPoint point = map->cities[i].position;
        if (map->cities[i].owner != map->current_side || map_class(t, point) != 10)
            continue;
        int distance = w2c_lordsDistance(from.x, from.y, point.x, point.y) + 10;
        if (distance < span)
            span = distance;
    }
    w2c_scanThisArmyLoc(s->movement, (int16_t)span, from, s->status, s->bonus);
    int city = w2c_chooseRescueCity(t, party_size);
    if (city < 0) {
        for (int i = count; i-- > 0;)
            w2c_disbandComputerArmy(t, roster[i]);
        w2c_refreshMapOwners(world);
        return;
    }

    if (w2c_issueCityOrder(t, roster, count, city, 0))
        w2c_marchComputerStack(t, s->leader->destination, 0);
}

void w2c_rescueStrandedArmies(W2cTurn *t)
{
    const W2cSearch *map = rules(t);
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner != map->current_side || a->position.x < 0 || a->movement_points < a->base_movement ||
            map_class(t, a->position) == 10)
            continue;
        int city = a->vector >> 1;
        int destroyed = city >= map->city_count || map_class(t, map->cities[city].position) != 10;
        if ((a->orders & 15) == 1 && destroyed &&
            (map->edition != W2C_CLASSIC_102 || a->movement_points == a->base_movement + 2)) {
            for (int j = t->world->army_count; j-- > 0;) {
                W2cSelectedArmy *unit = &t->world->armies[j];
                if (unit->owner == a->owner && unit->position.x == a->position.x && unit->position.y == a->position.y &&
                    (unit->orders & 15) == 1 && unit->vector >> 1 == city)
                    unit->orders &= 0x80;
            }
        }
        if (!(a->flags & 0x20) && !(a->orders & 15)) {
            w2c_sendStrandedArmyHome(t, i);
            if (t->computer->encounter_result)
                return;
        }
    }
}

void w2c_reviewStrandedArmies(W2cTurn *t)
{
    const W2cSearch *map = rules(t);
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        int extra = a->movement_points - a->base_movement;
        if (a->owner != map->current_side || a->position.x < 0 || extra < 2 ||
            (map->edition == W2C_CLASSIC_102 && extra != 2) || map_class(t, a->position) == 10)
            continue;
        a->flags &= (uint16_t)~0xa0;
        a->orders &= 0xf0;
        a->destination.x = a->destination.y = -1;
        w2c_sendStrandedArmyHome(t, i);
        if (t->computer->encounter_result)
            return;
    }
}

void w2c_tryQuickCityAttack(W2cTurn *t, int city)
{
    const W2cSearch *map = rules(t);
    const W2cAIPlayer *strategy = player(t);
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    int role = strategy->role[city], side = map->current_side;
    W2cPoint origin = map->cities[city].position;
    if (role == 7 && strategy->garrison[city] < 12)
        return;
    if (role != 7)
        ++origin.x;

    int roster[8], count = 0, available = 100;
    for (int i = world->army_count; i-- > 0 && count < 8;) {
        const W2cSelectedArmy *a = &world->armies[i];
        if (a->owner == side && a->position.x == origin.x && a->position.y == origin.y && a->movement_points >= 8) {
            roster[count++] = i;
            if (a->movement_points < available)
                available = a->movement_points;
        }
    }
    if (!count || (count < 4 && (role == 6 || role == 7)))
        return;

    memset(s->armies, 0, sizeof(s->armies));
    for (int i = 0; i < count; ++i)
        s->armies[i] = &world->armies[roster[i]];
    s->leader = s->armies[0];
    s->multiple = count > 1;
    s->group_movement_points = (int16_t)available;
    world->group_count = (int16_t)count;

    int minimum = t->gold[side] < 40 && t->economy.income[side] < t->economy.upkeep[side] ? 65 : 85;
    int best_turns = 100, best_odds = 0, target = -1, threatened = 0;
    for (int i = 6; i-- > 0;) {
        int next = t->world_map->neighbour[city][i];
        int cost = t->world_map->cost[city][i];
        if (next >= map->city_count || strategy->settings[0x46 / 2] == next || (strategy->flags[next] & 1))
            continue;
        const W2cCity *candidate = &map->cities[next];
        int owner = candidate->owner;
        if (map_class(t, candidate->position) != 10 || owner == side ||
            (owner != 15 && (t->diplomacy[side * 8 + owner] & 3) != 2))
            continue;
        int odds = w2c_estimateComputerCityAttack(t, next);
        if (!odds)
            threatened |= (count < 4 && cost < 25) || (count < 6 && cost < 15);
        if (odds >= minimum) {
            int turns = cost / (available - 2) + 1;
            if (turns < best_turns || (turns == best_turns && odds > best_odds)) {
                best_turns = turns;
                best_odds = odds;
                target = next;
            }
        }
    }
    if (!threatened && target >= 0 && w2c_issueCityOrder(t, roster, count, target, 0))
        w2c_marchComputerStack(t, s->leader->destination, 0);
}

void w2c_quickCityAttacks(W2cTurn *t)
{
    const W2cSearch *map = rules(t);
    const W2cAIPlayer *strategy = player(t);
    if (strategy->settings[0x48 / 2])
        return;
    for (int i = map->city_count; i-- > 0;) {
        int role = strategy->role[i];
        if (map->cities[i].owner == map->current_side && strategy->garrison[i] >= 4 &&
            ((role >= 4 && role <= 8) || role == 14)) {
            w2c_tryQuickCityAttack(t, i);
            if (t->computer->encounter_result)
                return;
        }
    }
}
