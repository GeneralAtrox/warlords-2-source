#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

/* The original roster scan works backward through the army pool. Special
 * order bits identify a campaign party independently of its group ID. */
static int collect_assault_roster(W2cTurn *t, W2cPoint point, int order, int party, int minimum, int roster[8])
{
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    int count = 0, available = 100;
    for (int i = world->army_count; i-- > 0 && count < 8;) {
        const W2cSelectedArmy *army = &world->armies[i];
        if (army->owner != rules(t)->current_side || army->position.x != point.x || army->position.y != point.y ||
            (order >= 0 && ((army->orders & 15) != order || ((army->orders & 0x70) >> 4) != party)) ||
            (minimum && army->base_movement < minimum))
            continue;
        roster[count++] = i;
        if (army->movement_points < available)
            available = army->movement_points;
    }
    if (count) {
        memset(s->armies, 0, sizeof(s->armies));
        for (int i = 0; i < count; ++i)
            s->armies[i] = &world->armies[roster[i]];
        s->leader = s->armies[0];
        s->multiple = count > 1;
        s->group_movement_points = (int16_t)available;
        world->group_count = (int16_t)count;
    }
    return count;
}

void w2c_pruneAssaultLeaders(W2cTurn *t, int index)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    int side = rules(t)->current_side;
    for (int i = 0; i < 4; ++i) {
        int leader = plan->party_leader[i];
        if (leader < 0)
            continue;
        if (leader >= t->world->army_count || t->world->armies[leader].owner != side ||
            ((t->world->armies[leader].orders & 0x70) >> 4) != index + 1)
            plan->party_leader[i] = -1;
    }
}

void w2c_registerAssaultLeader(W2cTurn *t, int index, const int roster[8], int count)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    int slot = 4;
    while (slot > 0 && plan->party_leader[slot - 1] != -1)
        --slot;
    if (!slot)
        return;
    int leader = -1, strongest = -1;
    for (int i = count; i-- > 0;) {
        const W2cSelectedArmy *army = &t->world->armies[roster[i]];
        if (army->type == 28) {
            leader = roster[i];
            break;
        }
        if (army->strength > strongest) {
            strongest = army->strength;
            leader = roster[i];
        }
    }
    plan->party_leader[slot - 1] = (int16_t)leader;
}

void w2c_assaultSupport(W2cTurn *t, int index)
{
    const W2cAIPlan *plan = &player(t)->plans[index];
    for (int i = 0; i < 6; ++i) {
        int city = plan->staging_city[i];
        if (city == plan->target || w2c_assaultCityOwner(t, city) != rules(t)->current_side)
            continue;
        int danger = 0;
        for (int j = 6; j-- > 0;) {
            int owner = w2c_assaultCityOwner(t, t->world_map->neighbour[city][j]);
            if (owner >= 0 && owner != 15 && owner != rules(t)->current_side && t->world_map->cost[city][j] < 25)
                ++danger;
        }
        if (danger)
            continue;
        w2c_positionCityGarrison(t, city, 1);
        W2cPoint point = rules(t)->cities[city].position;
        ++point.x;
        int roster[8];
        int count = collect_assault_roster(t, point, 0, 0, plan->minimum_move, roster);
        if (count > 3 && w2c_issueCityOrder(t, roster, count, plan->target, 0))
            w2c_marchComputerStack(t, t->world->selection->leader->destination, 0);
        if (t->computer->encounter_result)
            return;
    }
}
static int rank_assault_city(const W2cTurn *t, int city, int opponent)
{
    int score = 0;
    for (int i = 0; i < 6; ++i) {
        int neighbor = t->world_map->neighbour[city][i];
        if (w2c_assaultCityOwner(t, neighbor) == opponent) {
            int cost = t->world_map->cost[city][i];
            score += (cost < 10) + (cost < 20) + (cost < 30) + (cost < 50);
        }
    }
    return score;
}

void w2c_trackAssaultCapture(W2cTurn *t, int index, int city)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    int old = plan->target;
    if (old == city)
        return;
    w2c_positionCityGarrison(t, city, 1);
    int objective = w2c_assaultObjectiveSlot(plan, city);
    if (objective >= 0)
        plan->objectives[objective] = -1;
    int new_score = rank_assault_city(t, city, plan->opponent);
    int old_score = rank_assault_city(t, old, plan->opponent);
    int destination = new_score > old_score ? city : old;
    for (int i = 0; i < 6; ++i)
        if (plan->staging_city[i] == destination)
            goto city_ranked;
    for (int i = 0; i < 6; ++i)
        if (plan->staging_city[i] == -1) {
            plan->staging_city[i] = (int16_t)destination;
            break;
        }
city_ranked:
    if (!new_score && !old_score) {
        w2c_cancelAssaultGroup(t, index);
    } else {
        plan->target = (int16_t)destination;
        p->role[city] = 7;
        w2c_assaultSupport(t, index);
    }
}

int w2c_marchAssaultRoster(W2cTurn *t, int index, const int roster[8], int count, int city)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    W2cArmyWorld *world = t->world;
    int side = rules(t)->current_side;
    if (map_class(t, rules(t)->cities[city].position) != 10) {
        W2cPoint from = world->armies[roster[0]].position;
        int nearest = 1000;
        for (int i = 0; i < 6; ++i) {
            int objective = plan->objectives[i];
            if (w2c_assaultCityOwner(t, objective) < 0)
                continue;
            W2cPoint candidate = rules(t)->cities[objective].position;
            int distance = w2c_lordsDistance(from.x, from.y, candidate.x, candidate.y);
            if (distance < nearest && map_class(t, candidate) == 10) {
                nearest = distance;
                city = objective;
            }
        }
    }
    W2cSelection *s = world->selection;
    int party[8];
    memcpy(party, roster, count * sizeof(*roster));
    for (;;) {
        int former = w2c_assaultCityOwner(t, city), objectives = 0;
        for (int i = 0; i < 6; ++i)
            objectives += plan->objectives[i] != -1;
        if (!w2c_issueCityOrder(t, party, count, city, 0))
            return 0;
        W2cSelectedArmy *leader = s->leader;
        int result = w2c_marchComputerStack(t, leader->destination, rules(t)->edition == W2C_CLASSIC_111);
        s->leader = NULL;
        if (result == 1) {
            for (int i = 0; i < count; ++i)
                w2c_disbandComputerArmy(t, party[i]);
            w2c_refreshMapOwners(world);
        }
        w2c_pruneAssaultLeaders(t, index);
        if (former == side || w2c_assaultCityOwner(t, city) != side || t->computer->encounter_result)
            return 3;
        W2cAssaultConquest decision = w2c_assaultConquest(t, city, plan->flags, objectives);
        if (decision == W2C_ASSAULT_OCCUPIED)
            w2c_trackAssaultCapture(t, index, city);
        if (decision != W2C_ASSAULT_RAZED)
            return 1;
        int survivors = 0;
        for (int i = 0; i < count; ++i)
            if (world->armies[party[i]].owner == side)
                party[survivors++] = party[i];
        count = survivors;
        if (!count)
            return 1;
        s->leader = leader->owner == side ? leader : &world->armies[party[0]];
        city = w2c_chooseAlternateCity(t, 1, 15);
        if (city == -1)
            return 1;
    }
}
enum { ASSAULT_KEEP_ORDER = -2, ASSAULT_RESCAN = -1 };
static int w2c_findAssaultCityDetour(W2cTurn *t, int opponent)
{
    W2cSelection *s = t->world->selection;
    W2cPoint from = s->leader->position;
    int moves = s->group_movement_points;
    w2c_scanThisArmyLoc(s->movement, 15, from, s->status, s->bonus);
    int chosen = ASSAULT_RESCAN, best_cost = 1000;
    for (int city = rules(t)->city_count; city-- > 0;) {
        if (w2c_assaultCityOwner(t, city) != opponent)
            continue;
        W2cPoint approach;
        int cost = w2c_cityApproachCost(s->movement, (int16_t)city, &approach, 0);
        if (cost >= 50 || cost >= moves)
            continue;
        int odds = w2c_estimateComputerCityAttack(t, city);
        if (odds > 75 && cost < best_cost) {
            best_cost = cost;
            chosen = city;
        }
    }
    return chosen;
}
static int w2c_findAssaultFieldDetour(W2cTurn *t, int opponent, int roster[8], int *count, int chosen)
{
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    W2cPoint from = s->leader->position;
    int moves = s->group_movement_points;
    if (s->leader->flags & 0x1000)
        return ASSAULT_KEEP_ORDER;
    int best_odds = 0;
    W2cPoint field = {-1, -1};
    for (int x = from.x - 15; x < from.x + 15; ++x) {
        for (int y = from.y - 15; y < from.y + 15; ++y) {
            if (x < 0 || y < 0 || x >= W2C_MAP_WIDTH || y >= W2C_MAP_HEIGHT)
                continue;
            W2cPoint point;
            point.x = (int16_t)x;
            point.y = (int16_t)y;
            unsigned i = (unsigned)y * W2C_MAP_WIDTH + x;
            uint16_t tile = world->tiles[i];
            int terrain = map_class(t, point);
            int cost = abs(s->movement->weights[(unsigned)x * W2C_MAP_HEIGHT + y]);
            if (!(tile & 0x1000) || ((tile >> 8) & 15) != opponent || terrain == 10 || terrain == 2 ||
                terrain == 3 || cost >= moves || !(rules(t)->visibility[i] & 0x20))
                continue;
            int defenders = 0, strength = 0, hero = 0;
            for (int j = world->army_count; j-- > 0;) {
                const W2cSelectedArmy *a = &world->armies[j];
                if (a->position.x == x && a->position.y == y) {
                    ++defenders;
                    strength += a->strength;
                    hero |= a->type == 28;
                }
            }
            int odds = w2c_estimateComputerCityAttackAt(t, -1, point);
            if (odds > 75 && odds > best_odds && ((defenders > 2 && strength > 10) || hero)) {
                best_odds = odds;
                field = point;
            }
        }
    }
    if (field.x == -1)
        return ASSAULT_KEEP_ORDER;
    int city_order = (s->leader->orders & 15) == 1 ? s->leader->vector >> 1 : -1;
    if (!w2c_issueRosterOrder(t, roster, *count, 4, 0, 0x20))
        return ASSAULT_RESCAN;
    w2c_marchComputerStack(t, field, 0);
    int still_owned = 0;
    for (int i = 0; i < *count; ++i) {
        W2cSelectedArmy *army = &world->armies[roster[i]];
        if (army->owner != rules(t)->current_side)
            continue;
        roster[still_owned++] = roster[i];
        if (city_order != -1) {
            army->orders = (army->orders & 0xf0) | 1;
            army->vector = (uint8_t)((army->vector & 1) | (city_order << 1));
        }
    }
    *count = still_owned;
    return chosen;
}
void w2c_gatherAssaultParties(W2cTurn *t, int index)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    for (int i = 4; i-- > 0 && plan->active;) {
        for (;;) {
            w2c_pruneAssaultLeaders(t, index);
            if (plan->party_leader[i] == -1)
                break;
            const W2cSelectedArmy *army = &t->world->armies[plan->party_leader[i]];
            int roster[8];
            int count = collect_assault_roster(t, army->position, army->orders & 15, index + 1, 0, roster);
            if (!count)
                break;
            w2c_stackMovementMode(t);
            int city = w2c_findAssaultCityDetour(t, plan->opponent);
            int destination = w2c_findAssaultFieldDetour(t, plan->opponent, roster, &count, city);
            if (t->computer->encounter_result)
                return;
            if (!count)
                break;
            if (destination == ASSAULT_RESCAN)
                continue;
            if (destination == ASSAULT_KEEP_ORDER) {
                army = &t->world->armies[roster[count - 1]];
                destination = (army->orders & 15) == 1 ? army->vector >> 1 : -1;
            }
            if (w2c_assaultCityOwner(t, destination) >= 0)
                w2c_marchAssaultRoster(t, index, roster, count, destination);
            if (t->computer->encounter_result)
                return;
            break;
        }
    }
}

int w2c_attackFromRally(W2cTurn *t, int index)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    W2cPoint point = rules(t)->cities[plan->target].position;
    ++point.x;
    int roster[8];
    int count = collect_assault_roster(t, point, -1, 0, 0, roster);
    if (!count)
        return 0;
    int moves = t->world->selection->group_movement_points - 2;
    if (moves < 1)
        moves = 1;
    int target = -1, best = -1;
    for (int i = 0; i < 6; ++i) {
        int objective = plan->objectives[i];
        if (w2c_assaultCityOwner(t, objective) < 0)
            continue;
        int turns = plan->objective_cost[i] / moves + 1;
        int odds = w2c_estimateComputerCityAttack(t, objective);
        int score = odds + plan->objective_priority[i] + w2c_dice(t->computer->random, 1, 4, 0);
        if (turns < 11)
            score += 10 - turns;
        if (turns == 1)
            score += 100;
        if ((odds > 75 || count > 7) && score > best) {
            target = objective;
            best = score;
        }
    }
    if (target == -1)
        return 0;
    w2c_registerAssaultLeader(t, index, roster, count);
    for (int i = 0; i < count; ++i) {
        W2cSelectedArmy *army = &t->world->armies[roster[i]];
        army->orders = (uint8_t)((army->orders & 0x8f) | ((index + 1) << 4));
    }
    w2c_marchAssaultRoster(t, index, roster, count, target);
    return 1;
}

int w2c_runAssaultParty(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    int side = rules(t)->current_side;
    int capital = w2c_getCityAt(t, t->capitol[side]);
    int owner = w2c_assaultCityOwner(t, capital);
    if (owner >= 0 && owner != 15 && owner != side) {
        int rival = 0;
        for (int i = p->plan_count; i-- > 0;)
            rival |= p->plans[i].active && p->plans[i].opponent == owner;
        if (!rival) {
            w2c_abandonOldestAssault(t);
            return 0;
        }
    }
    if (!w2c_revalidateAssault(t, index)) {
        w2c_cancelAssaultGroup(t, index);
        return 0;
    }
    w2c_adjustIsolatedRally(t, index);
    int shared = 0;
    for (int i = p->plan_count; i-- > 0;)
        shared |= i != index && p->plans[i].active && p->plans[i].target == plan->target;
    if ((shared || w2c_assaultCityOwner(t, plan->target) != side) && !w2c_replaceAssaultRally(t, index))
        return 0;
    w2c_gatherAssaultParties(t, index);
    if (!plan->active || t->computer->encounter_result)
        return 0;
    w2c_positionCityGarrison(t, plan->target, 1);
    if (w2c_attackFromRally(t, index) && plan->target >= 0 && !t->computer->encounter_result)
        w2c_positionCityGarrison(t, plan->target, 1);
    if (!plan->active || t->computer->encounter_result)
        return 0;
    w2c_assaultSupport(t, index);
    return 1;
}
