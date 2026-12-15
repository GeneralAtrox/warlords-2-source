#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

int w2c_marchComputerStack(W2cTurn *t, W2cPoint to, int silent)
{
    W2cSelection *s = t->world->selection;
    if (!s->leader || to.x < 0 || to.y < 0 || to.x >= W2C_MAP_WIDTH || to.y >= W2C_MAP_HEIGHT)
        return 0;
    int order = s->leader->orders & 15;
    int result;
    for (;;) {
        result = w2c_moveStack(t->world, to, (int16_t)silent);
        W2cSelectedArmy *a = s->leader;
        if (a->destination.x == a->position.x && a->destination.y == a->position.y) {
            result = 4;
            a->destination.x = a->destination.y = -1;
        }
        int city_battle = 0;
        int city = -1;
        if (result == 5) {
            int later = rules(t)->edition == W2C_CLASSIC_111;
            W2cPoint tile = later ? t->world->encounter : to;
            city = later ? w2c_getCityAt(t, tile) : a->vector >> 1;
            city_battle = map_class(t, tile) == 10 && city >= 0 && city < rules(t)->city_count &&
                          rules(t)->cities[city].owner != rules(t)->current_side;
        }
        int survivors = result == 3 ? w2c_fightComputerFieldArmy(t) : 0;
        if (survivors > 0)
            continue;
        if (city_battle) {
            int destination = w2c_rerouteCityAssault(t, city, t->world->encounter);
            if (destination != city) {
                for (int i = 0; i < 8; ++i) {
                    W2cSelectedArmy *unit = s->armies[i];
                    if (unit) {
                        unit->orders = (unit->orders & 0xf0) | 1;
                        unit->vector = (uint8_t)((unit->vector & 1) | (destination << 1));
                    }
                }
                to = rules(t)->cities[destination].position;
                continue;
            }
        }
        int former = city_battle ? rules(t)->cities[city].owner : -1;
        if ((city_battle && !w2c_fightComputerCity(t, city)) || survivors < 0) {
            /* The combat controller takes over at the encountered tile. Preserve the
             * army and pending city/field order until a combat outcome is available. */
            t->computer->encounter_result = (int16_t)result;
            t->computer->encounter_army = (int16_t)(a - t->world->armies);
            t->computer->encounter_target = t->world->encounter;
            return result;
        }
        if (city_battle && rules(t)->cities[city].owner == rules(t)->current_side &&
            w2c_computerConquest(t, city, former))
            w2c_chooseAlternateCity(t, 1, s->group_movement_points);
        break;
    }
    if (result == 4 && order == 3 && t->selected_hero) {
        int site = w2c_siteAt(t->world, t->selected_hero->position);
        if (site >= 0 && t->world->sites[site].type != 1 && t->world->sites[site].type != 3) {
            int16_t reward;
            w2c_visitRuinAfterMarch(t, &reward);
            if (t->computer->encounter_result)
                return result;
            for (int i = 0; i < 8; ++i)
                if (s->armies[i])
                    s->armies[i]->orders &= 0x80;
        }
    }
    if (!silent || result == 2)
        for (int i = 0; i < 8; ++i)
            if (s->armies[i] && (s->multiple || s->armies[i] == s->leader))
                s->armies[i]->flags |= 64;
    if (!silent)
        s->leader = NULL;
    return result;
}

W2cSelectedArmy *w2c_nextComputerArmy(W2cTurn *t)
{
    int best = 10000;
    W2cSelectedArmy *found = NULL;
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner != rules(t)->current_side || a->position.x < 0 || !(a->flags & 1) || (a->flags & 0x240))
            continue;
        int distance =
            abs(a->position.x - t->computer->last_army.x) + abs(a->position.y - t->computer->last_army.y);
        if (!distance)
            distance = 9000;
        if (distance < best) {
            best = distance;
            found = a;
        }
    }
    if (found)
        t->computer->last_army = found->position;
    return found;
}

int w2c_selectArmyGroup(W2cTurn *t, W2cSelectedArmy *leader)
{
    W2cSelection *s = t->world->selection;
    if (!rules(t)->computer_turn && w2c_sinkUnsupportedArmies(t, leader->position))
        return 0;
    memset(s->armies, 0, sizeof(s->armies));
    s->leader = &t->world->armies[0];
    int n = 0, highest = -1;
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner != rules(t)->current_side || a->position.x != leader->position.x ||
            a->position.y != leader->position.y ||
            (a != leader && (!leader->reserved || a->reserved != leader->reserved)))
            continue;
        a->flags |= 512;
        if (n == 8)
            continue;
        s->armies[n++] = a;
        if (grade(t, a) > highest) {
            highest = grade(t, a);
            s->leader = a;
        }
    }
    w2c_stackMovementMode(t);
    if (s->multiple) {
        for (int i = 1; i < n; ++i) {
            W2cSelectedArmy *a = s->armies[i];
            int j = i;
            while (j && grade(t, s->armies[j - 1]) < grade(t, a)) {
                s->armies[j] = s->armies[j - 1];
                --j;
            }
            s->armies[j] = a;
        }
    }
    w2c_activateSelectedArmies(t, 1);
    return 1;
}

/* 1.02 8c07:0955: the selection mode word is mode with two or more armies selected, else 0. Mode 0 marks the
 * leader alone; any other mode marks every selected army, last first, and the earliest hero is the selected hero. */
int w2c_activateSelectedArmies(W2cTurn *t, int mode)
{
    W2cSelection *s = t->world->selection;
    s->multiple = (int16_t)(s->armies[1] ? mode : 0);
    t->selected_hero = NULL;
    if (!mode) {
        s->leader->flags |= 1;
        if (s->leader->type == 28)
            t->selected_hero = s->leader;
        return 1;
    }
    for (int i = 8; i-- > 0;) {
        W2cSelectedArmy *a = s->armies[i];
        if (a) {
            a->flags |= 1;
            if (a->type == 28)
                t->selected_hero = a;
        }
    }
    return 1;
}

int w2c_mayAttackCity(const W2cTurn *t, int city)
{
    int side = rules(t)->current_side, owner = rules(t)->cities[city].owner;
    if (owner == 15)
        return 1;
    int war = t->diplomacy[8 * side + owner] & 3;
    if (war == 2)
        return 1;
    if (war == 3 || !(player(t)->settings[6] & 1))
        return 0;
    if (war == 0)
        for (int i = 0; i < 8; ++i)
            if (i != owner && t->active[i] && (t->diplomacy[8 * side + i] & 3) == 2)
                return 0;
    return 1;
}

int w2c_retargetCapturedCity(W2cTurn *t)
{
    W2cSelection *s = t->world->selection;
    const W2cSearch *map = rules(t);
    const W2cAIPlayer *strategy = player(t);
    int city = s->leader->vector >> 1;
    if (map->cities[city].owner != map->current_side) {
        if (w2c_mayAttackCity(t, city))
            return 1;
        for (int i = 0; i < 8; ++i) {
            W2cSelectedArmy *a = s->armies[i];
            if (a) {
                a->orders &= 0xf0;
                a->vector &= 1;
                a->destination.x = a->destination.y = -1;
            }
        }
        return 0;
    }

    W2cPoint from = s->leader->position;
    int origin = w2c_getCityAt(t, from);
    uint8_t neighbours[6];
    if (origin < 0 || !w2c_neutralNeighbours(t, origin, neighbours, NULL))
        w2c_neutralNeighbours(t, city, neighbours, NULL);
    int alternate = -1, closest = 1000;
    for (int i = 6; i-- > 0;) {
        int candidate = neighbours[i];
        if (candidate == 255 || (strategy->flags[candidate] & 1))
            continue;
        if (t->neutral_level && w2c_estimateComputerCityAttack(t, candidate) < 75)
            continue;
        W2cPoint target = map->cities[candidate].position;
        int distance = w2c_lordsDistance(from.x, from.y, target.x, target.y);
        if (distance < closest) {
            alternate = candidate;
            closest = distance;
        }
    }
    if (alternate >= 0) {
        for (int i = 0; i < 8; ++i) {
            W2cSelectedArmy *a = s->armies[i];
            if (a) {
                a->orders = (a->orders & 0xf0) | 1;
                a->vector = (uint8_t)((a->vector & 1) | (alternate << 1));
                w2c_setArmyOrderTarget(t, a, 1, alternate);
            }
        }
    } else if (map->hidden_map && w2c_gameTurn(t) < 10) {
        for (int i = 0; i < 8; ++i)
            if (s->armies[i]) {
                w2c_scoutWithArmy(t, (int)(s->armies[i] - t->world->armies));
                if (t->computer->encounter_result)
                    break;
            }
        return 0;
    }
    return 1;
}

void w2c_marchComputerArmies(W2cTurn *t)
{
    W2cSelection *s = t->world->selection;
    const W2cSearch *map = rules(t);
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner == map->current_side && a->position.x != -1) {
            a->flags &= (uint16_t)~512;
            if (a->movement_points < 2)
                a->flags |= 512;
        }
    }
    W2cSelectedArmy *a;
    while ((a = w2c_nextComputerArmy(t)) != NULL) {
        a->flags |= 512;
        if (a->destination.x < 0 || a->movement_points < 2)
            continue;
        w2c_selectArmyGroup(t, a);
        int order = a->orders & 15, city = a->vector >> 1;
        int invalid =
            !order || (order == 1 && (city >= map->city_count || city == player(t)->settings[0x46 / 2] ||
                                      map_class(t, map->cities[city].position) != 10));
        if (invalid) {
            for (int i = 0; i < 8; ++i)
                if (s->armies[i]) {
                    s->armies[i]->orders &= 0xf0;
                    s->armies[i]->vector &= 1;
                    s->armies[i]->destination.x = s->armies[i]->destination.y = -1;
                    s->armies[i]->flags |= 64;
                }
            continue;
        }
        if (order == 1 && (a->flags & 128)) {
            int march = w2c_retargetCapturedCity(t);
            if (t->computer->encounter_result)
                return;
            if (!march)
                continue;
        }
        int next_city = a->vector >> 1;
        if ((a->orders & 15) == 1 && map->cities[next_city].owner == map->current_side) {
            s->leader->destination = map->cities[next_city].position;
            ++s->leader->destination.x;
            ++s->leader->destination.y;
        }
        w2c_marchComputerStack(t, s->leader->destination, 0);
        if (t->computer->encounter_result)
            return;
    }
}
