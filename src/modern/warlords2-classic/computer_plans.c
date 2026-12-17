#include "computer.h"

#include <stdlib.h>
#include <string.h>

static const W2cSearch *map_of(const W2cTurn *turn)
{
    return turn->world->selection->movement->search;
}

/* The owner of `city`; for -1 the original reads the byte before the first city record, diplomacy byte 0x16. */
static int owner_of(const W2cTurn *turn, int city)
{
    return city >= 0 ? map_of(turn)->cities[city].owner : (int8_t)turn->diplomacy[0x16];
}

int w2c_avoidHumanConflict(const W2cTurn *turn, int opponent)
{
    int side = map_of(turn)->current_side;
    const W2cComputer *ai = turn->computer;
    if (!turn->world_map->diplomacy_enabled || !ai->player[side].settings[0x38 / 2] || !turn->levels[side])
        return 0;
    for (int i = 8; i-- > 0;)
        if (turn->active[i] && !turn->levels[i] && ai->side_policy[i] && (turn->diplomacy[opponent * 8 + i] & 3) == 2)
            return 1;
    return 0;
}

static int w2c_applyAssaultOpponentLimits(const W2cAIPlayer *player, int side, int occupier,
                                         const int plans[8], const int seen[8], int chosen)
{
    if ((unsigned)occupier < 8 && occupier != side) {
        /* The capital override checks the first plan-count entries of the
         * rival campaign counters against the occupier's side number. */
        int blocked = 0;
        for (int i = player->plan_count; i-- > 0;)
            blocked |= plans[i] == occupier;
        if (!blocked)
            chosen = occupier;
    }
    return chosen >= 0 && seen[chosen] ? chosen : -1;
}

int w2c_pickAssaultOpponent(const W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    const W2cComputer *ai = turn->computer;
    int side = map->current_side;
    const W2cAIPlayer *player = &ai->player[side];
    int owned[8] = {0}, seen[8] = {0}, plans[8] = {0}, region[8] = {0}, owns_capital[8] = {0};
    int human_war[8] = {0}, score[8];
    for (int i = 8; i-- > 0;)
        score[i] = w2c_dice(ai->random, 1, 10, 0);
    for (int city = map->city_count; city-- > 0;) {
        int owner = map->cities[city].owner;
        if (owner >= 8)
            continue;
        ++owned[owner];
        seen[owner] += (player->flags[city] & 1) == 0;
        int affiliation = turn->world_map->region[city];
        if (owner == side && affiliation < 8)
            ++region[affiliation];
    }
    int active = 0;
    for (int i = player->plan_count; i-- > 0;) {
        const W2cAIPlan *plan = &player->plans[i];
        if (plan->active) {
            if (plan->opponent >= 0 && plan->opponent < 8)
                ++plans[plan->opponent];
            ++active;
        }
    }
    int capital = w2c_getCityAt(turn, turn->capitol[side]);
    int occupier = owner_of(turn, capital);
    if ((unsigned)occupier < 8 && occupier != side)
        score[occupier] += 20;
    int rivals = 0, declared = 0;
    for (int i = 8; i-- > 0;) {
        if (owned[i]) {
            rivals += i != side;
            int rival_capital = w2c_getCityAt(turn, turn->capitol[i]);
            owns_capital[i] = owner_of(turn, rival_capital) == side;
        }
        if (turn->active[i] && i != side && (turn->diplomacy[side * 8 + i] & 12) == 8)
            declared = 1;
    }
    if (turn->world_map->human_advantage && turn->levels[side]) {
        for (int i = 8; i-- > 0;)
            if (turn->active[i] && turn->levels[i])
                for (int j = 8; j-- > 0;)
                    if (turn->active[j] && turn->levels[j] != 1 && (turn->diplomacy[i * 8 + j] & 3) == 2)
                        human_war[i] = 1;
    }
    static const int personality_offset[3] = {0x1c / 2, 0x1a / 2, 0x1e / 2};
    int personality = ai->personality[side];
    int preference = !turn->levels[side] ? player->settings[0x18 / 2] :
                     personality >= 0 && personality < 3 ? player->settings[personality_offset[personality]] : 0;
    int chosen = -1, high = 0;
    int opening = ai->distribute_cities ? 4 : 8;
    for (int i = 8; i-- > 0;) {
        const int16_t (*record)[8] = player->opponent;
        int difference = (int16_t)((uint16_t)turn->diplomacy_score[side] - (uint16_t)turn->diplomacy_score[i]);
        int resentment = (int16_t)(uint16_t)labs(difference);
        long value = score[i] + 15L * owns_capital[i] + 4L * region[i] + 4L * record[0][i] +
                     record[1][i] + record[2][i] + 2L * record[3][i] + 2L * record[4][i] + 2L * record[5][i] +
                     preference + resentment / 8 + abs(owned[side] - owned[i]) / 4;
        int rank = (int16_t)(uint16_t)value;
        if (!owned[i] || i == side || (turn->active[i] && turn->levels[i] && (human_war[side] || human_war[i])) ||
            w2c_avoidHumanConflict(turn, i) || (declared && !(turn->diplomacy[side * 8 + i] & 12)) ||
            (!active && !seen[i]) ||
            (w2c_gameTurn(turn) < opening && !(uint16_t)((uint16_t)record[2][i] + (uint16_t)record[4][i])) ||
            (rivals > 1 && owned[i] / 4 < plans[i]))
            continue;
        if (rank > high) {
            high = rank;
            chosen = i;
        }
    }
    return w2c_applyAssaultOpponentLimits(player, side, occupier, plans, seen, chosen);
}

static int w2c_findEnemyStronghold(const W2cTurn *turn, int opponent)
{
    const W2cSearch *map = map_of(turn);
    int chosen = -1, largest = 0;
    for (int city = map->city_count; city-- > 0;) {
        if (map->cities[city].owner != opponent)
            continue;
        int links = 1;
        for (int i = 6; i-- > 0;) {
            int next = turn->world_map->neighbour[city][i];
            if (next != 0xff && map->cities[next].owner == opponent)
                ++links;
        }
        if (links > largest || (links == largest && w2c_dice(turn->computer->random, 1, 2, -1))) {
            chosen = city;
            largest = links;
        }
    }
    return chosen;
}

void w2c_traceAssaultRoutes(const W2cTurn *turn, int origin, W2cAssaultRoutes *routes)
{
    int cities = map_of(turn)->city_count;
    uint8_t expanded[100] = {0};
    for (int i = 0; i < cities; ++i)
        routes->reached[i] = 0;
    routes->reached[origin] = 1;
    routes->cost[origin] = 0;
    int changed;
    do {
        changed = 0;
        for (int city = cities; city-- > 0;) {
            if (!routes->reached[city] || expanded[city])
                continue;
            expanded[city] = 1;
            changed = 1;
            int cost = routes->cost[city];
            for (int i = 6; i-- > 0;) {
                int next = turn->world_map->neighbour[city][i];
                if (next == 0xff)
                    continue;
                int travel = cost + turn->world_map->cost[city][i];
                if (!routes->reached[next] || travel < routes->cost[next]) {
                    routes->reached[next] = 1;
                    routes->cost[next] = (int16_t)travel;
                }
            }
        }
    } while (changed);
}

int w2c_selectAssaultObjectives(const W2cTurn *turn, int stronghold, int opponent, W2cAIPlan *plan,
                                W2cAssaultRoutes *routes)
{
    const W2cSearch *map = map_of(turn);
    const W2cAIPlayer *player = &turn->computer->player[map->current_side];
    int count = 0;
    for (; count < 6; ++count) {
        int best = 10000, choice = -1;
        for (int city = map->city_count; city-- > 0;) {
            if (map->cities[city].owner == opponent && !(player->flags[city] & 1) &&
                routes->reached[city] && routes->cost[city] < best) {
                best = routes->cost[city];
                choice = city;
            }
        }
        if (choice < 0)
            break;
        plan->objectives[count] = (int16_t)choice;
        plan->objective_cost[count] = (int16_t)best;
        routes->reached[choice] = 0;
    }
    /* In the empty search the DOS scan leaves its city index at -1 and
     * reads the strategy byte preceding the exploration flags. */
    if (!count && !(player->turns_held[99] & 1)) {
        plan->objectives[0] = (int16_t)stronghold;
        plan->objective_cost[0] = 100;
        count = 1;
    }
    return count;
}

static int can_rally(const W2cAIPlayer *player, int city)
{
    int role = player->role[city];
    return role == 4 || role == 5 || role == 6 || role == 8 || role == 14;
}

int w2c_chooseAssaultRally(const W2cTurn *turn, int opponent, W2cAIPlan *plan)
{
    const W2cSearch *map = map_of(turn);
    const W2cAIPlayer *player = &turn->computer->player[map->current_side];
    memset(plan->objective_cost, 0xff, sizeof(plan->objective_cost));
    memset(plan->objectives, 0xff, sizeof(plan->objectives));
    int stronghold = w2c_findEnemyStronghold(turn, opponent);
    if (stronghold < 0)
        return -1;
    W2cAssaultRoutes routes;
    w2c_traceAssaultRoutes(turn, stronghold, &routes);
    int best = 10000, chosen = -1;
    for (int city = map->city_count; city-- > 0;) {
        if (map->cities[city].owner == map->current_side && can_rally(player, city) &&
            routes.reached[city] && routes.cost[city] < best) {
            chosen = city;
            best = routes.cost[city];
        }
    }
    if (chosen != -1) {
        w2c_traceAssaultRoutes(turn, chosen, &routes);
        return w2c_selectAssaultObjectives(turn, stronghold, opponent, plan, &routes) ? chosen : -1;
    }
    if (player->flags[stronghold] & 1)
        return -1;
    W2cPoint target = map->cities[stronghold].position;
    for (int city = map->city_count; city-- > 0;) {
        if (map->cities[city].owner != map->current_side || !can_rally(player, city))
            continue;
        W2cPoint origin = map->cities[city].position;
        int distance = w2c_lordsDistance(origin.x, origin.y, target.x, target.y);
        if (distance < best) {
            chosen = city;
            best = distance;
        }
    }
    if (chosen != -1) {
        plan->objectives[0] = (int16_t)stronghold;
        plan->objective_cost[0] = 100;
    }
    return chosen;
}

void w2c_rollAssaultPolicy(W2cTurn *turn, int slot)
{
    int side = map_of(turn)->current_side;
    W2cAIPlayer *player = &turn->computer->player[side];
    int personality = turn->computer->personality[side];
    int base = (int16_t)(uint16_t)((long)player->settings[1] * player->settings[0x2c / 2]);
    if (!turn->levels[side])
        base += player->settings[0x2e / 2];
    else if (personality >= 0 && personality < 3)
        base += player->settings[0x34 / 2 - personality];
    for (int i = 0; i < 3; ++i) {
        if (i == 1 && turn->gold[side] < 100)
            base += player->settings[0x36 / 2];
        int chance = player->settings[0x26 / 2 + i];
        if (chance && w2c_dice(turn->computer->random, 1, 1000, 0) < (int16_t)(uint16_t)(chance + base)) {
            player->plans[slot].flags = (int16_t)(1 << i);
            return;
        }
    }
    player->plans[slot].flags = 0;
}

/* Releases `city` from the donor lists of the active plans and stops the vector that fed them. */
void w2c_releaseRallyDonors(W2cTurn *turn, int city)
{
    W2cAIPlayer *player = &turn->computer->player[map_of(turn)->current_side];
    for (int i = player->plan_count; i-- > 0;)
        if (player->plans[i].active)
            for (int j = 4; j-- > 0;)
                if (player->plans[i].donor[j] == city) {
                    player->plans[i].donor[j] = -1;
                    turn->production[city].vectoring = 0;
                }
}

/* Each objective's priority: how many of its neighbours the plan's opponent holds. */
void w2c_planAssaultMarch(W2cTurn *turn, int slot)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlan *plan = &turn->computer->player[map->current_side].plans[slot];
    for (int i = 0; i < 6; ++i) {
        int city = plan->objectives[i];
        if (city == -1)
            continue;
        int priority = 0;
        for (int j = 6; j-- > 0;) {
            int neighbor = turn->world_map->neighbour[city][j];
            if (neighbor != 0xff && map->cities[neighbor].owner == plan->opponent)
                ++priority;
        }
        plan->objective_priority[i] = (int16_t)priority;
    }
}

void w2c_createAssaultPlan(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    int side = map->current_side;
    W2cAIPlayer *player = &turn->computer->player[side];
    if (!player->settings[0])
        return;
    int suppliers = 0, active = 0;
    for (int i = map->city_count; i-- > 0;)
        if (map->cities[i].owner == side && (player->role[i] == 5 || player->role[i] == 8))
            ++suppliers;
    for (int i = 0; i < 4; ++i)
        active += player->plans[i].active != 0;
    if (!suppliers || active >= player->plan_count || (active && suppliers < 3))
        return;
    int slot = 0;
    while (player->plans[slot].active)
        ++slot;
    W2cAIPlan *plan = &player->plans[slot];
    w2c_clearAssaultPlan(turn, slot);
    int opponent = w2c_pickAssaultOpponent(turn);
    if (opponent == -1)
        return;
    int rally = w2c_chooseAssaultRally(turn, opponent, plan);
    if (rally == -1) {
        w2c_clearAssaultPlan(turn, slot);
        return;
    }
    plan->active = 1;
    plan->opponent = (int16_t)opponent;
    plan->target = (int16_t)rally;
    player->role[rally] = 7;
    w2c_rollAssaultPolicy(turn, slot);
    turn->diplomacy[side * 8 + opponent] = (turn->diplomacy[side * 8 + opponent] & 0xf3) | 8;
    w2c_releaseRallyDonors(turn, rally);
    w2c_planAssaultMarch(turn, slot);
    w2c_reviewAssaultSuppliers(turn);
}
