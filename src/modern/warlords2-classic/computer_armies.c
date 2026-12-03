#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>

static const W2cSearch *rules(const W2cTurn *t) { return t->world->selection->movement->search; }

static W2cAIPlayer *player(const W2cTurn *t) { return &t->computer->player[rules(t)->current_side]; }

static int map_class(const W2cTurn *t, W2cPoint p)
{
    return t->world->selection->movement->map
        .classes[(uint8_t)t->world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x]];
}

static int available_assault_supplier(const W2cTurn *t, int city)
{
    return rules(t)->cities[city].owner == rules(t)->current_side && w2c_canSupplyPlan(t, city, 1);
}

static int supplier_reserve(int count)
{
    return count < 4 ? count : count - 4;
}

void w2c_reviewAssaultSuppliers(W2cTurn *t)
{
    W2cAIPlayer *p = player(t);
    int active = 0;
    for (int i = 0; i < p->plan_count; ++i)
        active += p->plans[i].active != 0;
    int strengths[8] = {0}, previous_strength = 0;
    memset(p->settings + 0x3a / 2, 0, 4 * sizeof(int16_t));
    for (int city = rules(t)->city_count; city-- > 0;) {
        if (rules(t)->cities[city].owner != rules(t)->current_side)
            continue;
        p->flags[city] &= 0x37;
        int16_t slot;
        if (p->role[city] == 7 || !w2c_armySlotForPlan(t, city, &slot))
            continue;
        const W2cCityProduction *q = &t->production[city];
        int value = q->strength[slot] + (t->unit_traits[q->units[slot] * 6 + 5] == 1 ? 2 : 0);
        int replace = -1;
        for (int i = 8; i-- > 0;) {
            if (!strengths[i]) {
                replace = i;
                break;
            }
            if (strengths[i] < previous_strength) {
                previous_strength = strengths[i];
                replace = i;
            }
        }
        if (replace != -1)
            strengths[replace] = value;
        previous_strength = value;
    }
    int threshold = 4;
    for (int i = 0; i < 8; ++i)
        if (strengths[i] && strengths[i] < threshold)
            threshold = strengths[i];
    p->settings[0x3a / 2] = (int16_t)threshold;

    int flyers = 0, fast = 0, mobile = 0, mobile_slots = 0;
    if (active == 4) {
        for (int city = rules(t)->city_count; city-- > 0;) {
            if (!available_assault_supplier(t, city) || !(p->flags[city] & 2))
                continue;
            const W2cCityProduction *q = &t->production[city];
            for (int slot = 4; slot-- > 0;) {
                int unit = q->units[slot];
                if (unit >= 0 && t->unit_traits[unit * 6] && q->strength[slot] > 4) {
                    p->flags[city] |= 64;
                    ++flyers;
                    break;
                }
            }
        }
    }
    int excess = supplier_reserve(flyers);
    if (active > 2) {
        for (int city = rules(t)->city_count; city-- > 0;) {
            if (!available_assault_supplier(t, city))
                continue;
            if (p->flags[city] & 64) {
                if (!excess)
                    continue;
                p->flags[city] &= (uint8_t)~64;
                --excess;
            }
            const W2cCityProduction *q = &t->production[city];
            for (int slot = 4; slot-- > 0;) {
                int unit = q->units[slot];
                if (unit >= 0 && q->movement[slot] >= 16 &&
                    (q->strength[slot] >= threshold || t->unit_traits[unit * 6 + 5] == 1)) {
                    p->flags[city] |= 128;
                    ++fast;
                    break;
                }
            }
        }
    }
    excess = supplier_reserve(fast);
    if (active > 1) {
        for (int city = rules(t)->city_count; city-- > 0;) {
            if (!available_assault_supplier(t, city) || (p->flags[city] & 64))
                continue;
            if (p->flags[city] & 128) {
                if (!excess)
                    continue;
                p->flags[city] &= (uint8_t)~128;
                --excess;
            }
            const W2cCityProduction *q = &t->production[city];
            int qualifies = 0;
            for (int slot = 4; slot-- > 0;) {
                int unit = q->units[slot];
                if (unit >= 0 && q->movement[slot] >= 12 &&
                    (q->strength[slot] >= threshold || t->unit_traits[unit * 6 + 5] == 1)) {
                    ++mobile_slots;
                    qualifies |= fast <= 7 || q->movement[slot] >= 16;
                }
            }
            if (qualifies) {
                p->flags[city] |= 8;
                ++mobile;
            }
        }
    }
    excess = supplier_reserve(mobile);
    for (int city = rules(t)->city_count; city-- > 0 && excess;) {
        if (rules(t)->cities[city].owner == rules(t)->current_side && (p->flags[city] & 0xc8) == 8) {
            p->flags[city] &= (uint8_t)~8;
            --excess;
        }
    }
    p->settings[0x3c / 2] = (int16_t)flyers;
    p->settings[0x3e / 2] = (int16_t)fast;
    p->settings[0x40 / 2] = (int16_t)mobile;
    for (int i = p->plan_count; i-- > 0;) {
        W2cAIPlan *plan = &p->plans[i];
        if (!plan->active)
            continue;
        plan->minimum_move = 8;
        switch (i) {
        case 0:
            if (mobile_slots >= 8)
                plan->minimum_move = 12;
            break;
        case 1:
            plan->flags = (plan->flags & (int16_t)~16) | (mobile >= 4 ? 16 : 0);
            if (mobile >= 4)
                plan->minimum_move = 12;
            break;
        case 2:
            plan->flags = (plan->flags & (int16_t)~8) | (fast >= 4 ? 8 : 0);
            if (fast >= 4)
                plan->minimum_move = 16;
            break;
        case 3:
            plan->flags = (plan->flags & (int16_t)~32) | (flyers >= 4 ? 32 : 0);
            if (flyers >= 4)
                plan->minimum_move = 12;
            break;
        }
    }
}

static int assault_city_owner(const W2cTurn *t, int city)
{
    return city >= 0 && city < rules(t)->city_count ? rules(t)->cities[city].owner : -1;
}

static int city_is_rally(const W2cAIPlayer *p, int city)
{
    for (int i = p->plan_count; i-- > 0;)
        if (p->plans[i].active && p->plans[i].target == city)
            return 1;
    return 0;
}

void w2c_clearAssaultPlan(W2cTurn *t, int index)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    plan->active = plan->minimum_move = plan->flags = 0;
    plan->opponent = plan->target = -1;
    for (int i = 0; i < 4; ++i)
        plan->donor[i] = plan->party_leader[i] = -1;
    for (int i = 0; i < 6; ++i)
        plan->objectives[i] = plan->objective_cost[i] = plan->objective_priority[i] = plan->staging_city[i] = -1;
}

static void cancel_assault(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    const W2cAIPlan *plan = &p->plans[index];
    if (assault_city_owner(t, plan->target) >= 0)
        p->role[plan->target] = 8;
    for (int i = 0; i < 4; ++i)
        if (assault_city_owner(t, plan->donor[i]) >= 0)
            p->role[plan->donor[i]] = 8;
    w2c_clearAssaultPlan(t, index);
}

static void abandon_oldest_assault(W2cTurn *t)
{
    const W2cAIPlayer *p = player(t);
    int longest = -1, chosen = -1;
    for (int i = p->plan_count; i-- > 0;) {
        if (p->plans[i].active && p->plans[i].active > longest) {
            longest = p->plans[i].active;
            chosen = i;
        }
    }
    if (chosen != -1)
        cancel_assault(t, chosen);
}

static int assault_objective_slot(const W2cAIPlan *plan, int city)
{
    for (int i = 0; i < 6; ++i)
        if (plan->objectives[i] == city)
            return i;
    return -1;
}

int w2c_revalidateAssault(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    int count = 0;
    for (int i = 0; i < 6; ++i) {
        int city = plan->objectives[i];
        if (city == -1)
            continue;
        if (city == p->settings[0x46 / 2] || assault_city_owner(t, city) != plan->opponent)
            plan->objectives[i] = -1;
        else
            ++count;
    }
    for (int j = 6; j-- > 0;) {
        int city = t->world_map->neighbour[plan->target][j];
        if (assault_city_owner(t, city) != plan->opponent || city == 255 || (p->flags[city] & 1) ||
            assault_objective_slot(plan, city) != -1)
            continue;
        ++count;
        int slot = -1, worst = 0;
        for (int i = 6; i-- > 0;) {
            if (plan->objectives[i] == -1) {
                slot = i;
                worst = -1;
                break;
            }
            if (plan->objective_cost[i] > worst) {
                slot = i;
                worst = plan->objective_cost[i];
            }
        }
        int cost = t->world_map->cost[plan->target][j];
        if (slot != -1 && (worst < 0 || cost < worst)) {
            plan->objectives[slot] = (int16_t)city;
            plan->objective_cost[slot] = (int16_t)cost;
        }
    }
    return count;
}

static void adjust_isolated_rally(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    int objective = -1;
    for (int i = 0; i < 6; ++i) {
        if (plan->objectives[i] == -1)
            continue;
        if (objective != -1)
            return;
        objective = plan->objectives[i];
    }
    if (objective == -1)
        return;
    int replacement = -1, old_rally_nearby = 0;
    for (int j = 0; j < 6; ++j) {
        int city = t->world_map->neighbour[objective][j];
        int owner = assault_city_owner(t, city);
        if (owner < 0 || (p->flags[city] & 1))
            continue;
        if (owner == plan->opponent) {
            int slot = assault_objective_slot(plan, -1);
            if (slot != -1)
                plan->objectives[slot] = (int16_t)city;
        } else if (owner == rules(t)->current_side) {
            old_rally_nearby |= city == plan->target;
            if (replacement == -1 && !city_is_rally(p, city))
                replacement = city;
        }
    }
    if (!old_rally_nearby && replacement != -1)
        plan->target = (int16_t)replacement;
}

static int replace_assault_rally(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    W2cPoint origin = rules(t)->cities[plan->target].position;
    int destination = -1, best = 1000;
    for (int i = 6; i-- > 0;) {
        int city = t->world_map->neighbour[plan->target][i];
        if (assault_city_owner(t, city) != rules(t)->current_side || city_is_rally(p, city))
            continue;
        W2cPoint candidate = rules(t)->cities[city].position;
        int distance = w2c_lordsDistance(origin.x, origin.y, candidate.x, candidate.y);
        if (distance < best) {
            destination = city;
            best = distance;
        }
    }
    if (destination == -1) {
        cancel_assault(t, index);
        return 0;
    }
    plan->target = (int16_t)destination;
    return 1;
}

void w2c_prepareComputerAssaults(W2cTurn *t)
{
    W2cAIPlayer *p = player(t);
    if (!p->settings[0])
        return;
    w2c_reviewAssaultSuppliers(t);
    for (int city = rules(t)->city_count; city-- > 0;)
        if (rules(t)->cities[city].owner == rules(t)->current_side && p->role[city] == 7)
            p->role[city] = 8;
    for (int i = 0; i < p->plan_count; ++i) {
        const W2cAIPlan *plan = &p->plans[i];
        if (!plan->active || assault_city_owner(t, plan->target) < 0)
            continue;
        p->role[plan->target] = 7;
        if (w2c_runAssaultParty(t, i))
            ++p->plans[i].active;
        if (t->computer->encounter_result)
            return;
    }
}

int w2c_wantedGarrison(const W2cTurn *t, int city)
{
    const W2cSearch *map = rules(t);
    int enemies = 0;
    for (int j = 0; j < 6; ++j) {
        int other = t->world_map->neighbour[city][j];
        if (other == 255)
            continue;
        const W2cCity *nearby = &map->cities[other];
        if (nearby->owner == 15 || nearby->owner == map->current_side || map_class(t, nearby->position) != 10)
            continue;
        if ((t->diplomacy[map->current_side * 8 + nearby->owner] & 3) == 2)
            return 8;
        ++enemies;
    }
    return enemies > 1 ? 4 : (2 + enemies);
}

static int specialty(const uint8_t *traits, int hero)
{
    if (hero)
        return 1;
    return (traits[5] == 2 ? 2 : 0) | (traits[5] == 3 ? 4 : 0) | (traits[5] == 1 ? 8 : 0) |
           (traits[0] ? 16 : 0) | (traits[1] ? 32 : 0) | (traits[2] ? 64 : 0) | (traits[4] ? 128 : 0);
}

static int strength_bonus(int available, int air_only, int fast_enough)
{
    if (available & 1)
        return 1000;
    if (!fast_enough)
        return 0;
    if (available & 16)
        return 900;
    if (air_only)
        return 0;
    if (available & 2)
        return 800;
    if (available & 4)
        return 700;
    if (available & 128)
        return 600;
    if (available & 8)
        return 500;
    if (available & 32)
        return 400;
    if (available & 64)
        return 300;
    return 0;
}

int w2c_rankGarrison(W2cTurn *t, int city, int count, int16_t *input, int16_t *sorted)
{
    static const uint8_t front_count[] = {0, 0, 0, 0, 3, 3, 4, 5, 5, 6, 7, 7, 7};
    W2cAIPlayer *p = player(t);
    int front = count >= 13 ? 8 : front_count[count];
    int minimum_speed = 0, air_only = 0;
    if (p->role[city] == 7) {
        int fliers = 0, heroes = 0;
        for (int i = count; i-- > 0;) {
            if (input[i] < 0)
                continue;
            const W2cSelectedArmy *a = &t->world->armies[input[i]];
            if (a->type == 28)
                ++heroes;
            else if (t->unit_traits[a->type * 6] && (a->strength > 3 || !fliers))
                ++fliers;
        }
        if (fliers)
            fliers += heroes;
        air_only = (fliers > 3 && count < 17) || (fliers > 2 && count < 9);
        for (int i = 4; i-- > 0;) {
            W2cAIPlan *plan = &p->plans[i];
            if (!plan->active || plan->target != city)
                continue;
            minimum_speed = (plan->flags & 16) ? 12 : (plan->flags & 8) ? 16 : plan->minimum_move;
            if (plan->flags & 32)
                air_only = 1;
        }
    }
    int reserve = 3 - p->turns_held[city] / 3;
    if (reserve > 0 && reserve < count && count - front < reserve)
        front = count - reserve;
    int eligible = 0, used = 0;
    for (int placed = 0; placed < count; ++placed) {
        int best[2] = {-1, -1}, score[2] = {-1, -1};
        if (placed >= front)
            used = 0xfff;
        for (int j = count; j-- > 0;) {
            if (input[j] < 0)
                continue;
            const W2cSelectedArmy *a = &t->world->armies[input[j]];
            const uint8_t *traits = t->unit_traits + 6 * a->type;
            int value = a->strength;
            if (placed < front)
                value += strength_bonus(specialty(traits, a->type == 28) & ~used, air_only,
                                        a->base_movement >= minimum_speed);
            if ((used & 1) && a->type == 28)
                value = 1;
            if ((used & 128) && traits[4])
                value = 2;
            int fits = a->base_movement >= minimum_speed && (!air_only || traits[0] || a->type == 28);
            if (value > score[fits]) {
                score[fits] = value;
                best[fits] = j;
            }
        }
        int pick = best[1] >= 0 ? best[1] : best[0];
        if (pick < 0)
            break;
        eligible += best[1] >= 0;
        const W2cSelectedArmy *a = &t->world->armies[input[pick]];
        used |= specialty(t->unit_traits + a->type * 6, a->type == 28);
        sorted[placed] = input[pick];
        input[pick] = -1;
    }
    return eligible < front ? eligible : front;
}

static void w2c_disbandComputerArmy(W2cTurn *t, int index);

static int garrison_unit_word(const uint8_t *unit, unsigned offset)
{
    return (int16_t)((uint16_t)unit[offset] | (uint16_t)unit[offset + 1] << 8);
}

static int garrison_disband_score(W2cTurn *t, const W2cSelectedArmy *army)
{
    uint8_t unit[W2C_TYPE_BYTES] = {0};
    w2c_armytypeLookup(t->computer->unit_records, army->type, unit);
    int price = garrison_unit_word(unit, 30), move = garrison_unit_word(unit, 28);
    int upkeep = garrison_unit_word(unit, 26);
    int score = army->strength + (price >= 400) + (price >= 800) + (move >= 12) + (move >= 16);
    score -= (upkeep > 5) + (upkeep > 10) + (upkeep > 15);
    score += garrison_unit_word(unit, 54) != 0;
    score += garrison_unit_word(unit, 56) != 0 || garrison_unit_word(unit, 58) != 0;
    score += garrison_unit_word(unit, 42) != 0 || garrison_unit_word(unit, 44) != 0 || garrison_unit_word(unit, 46) != 0;
    score += (garrison_unit_word(unit, 40) != 0) + (garrison_unit_word(unit, 32) != 0);
    score += 2 * (garrison_unit_word(unit, 50) != 0);
    return score + w2c_dice(t->computer->random, 1, 2, 0);
}

static void w2c_reduceCityGarrison(W2cTurn *t, int city, int16_t *sorted, int count, int specialists)
{
    const W2cSearch *map = rules(t);
    int side = map->current_side;
    int wanted = w2c_wantedGarrison(t, city);
    if (w2c_nearestArmyDistance(t, map->cities[city].position, -1) < 10)
        wanted += 4;
    int deficit = t->economy.income[side] < t->economy.upkeep[side];
    if (deficit)
        wanted = wanted < 6 ? 2 : wanted - 4;
    if (specialists && wanted < 4)
        wanted = 4;
    if (count <= wanted)
        return;
    int remaining = count;
    for (;;) {
        int weakest = -1, score = 10000;
        for (int j = count; j-- > 0;) {
            if (sorted[j] < 0)
                continue;
            const W2cSelectedArmy *army = &t->world->armies[sorted[j]];
            if (army->type == 28 || t->unit_traits[6 * army->type + 4] || (!deficit && army->strength >= 4))
                continue;
            int rank = garrison_disband_score(t, army);
            if (rank < score) {
                weakest = j;
                score = rank;
            }
        }
        /* DOS scores the remaining roster once more after reaching the reserve. */
        if (weakest < 0 || remaining <= wanted)
            break;
        w2c_disbandComputerArmy(t, sorted[weakest]);
        sorted[weakest] = -1;
        --remaining;
    }
}

/* Hero inventory and hostile units are handled separately. */
int w2c_positionCityGarrison(W2cTurn *t, int city, int force)
{
    static const int8_t dx[4] = {1, 0, 0, 1}, dy[4] = {0, 0, 1, 1};
    W2cAIPlayer *p = player(t);
    const W2cSearch *map = rules(t);
    W2cPoint pos = map->cities[city].position;
    int16_t input[32], sorted[32];
    int count = 0, orders = 0, specials = 0, fliers = 0;
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->position.x < pos.x || a->position.x > pos.x + 1 || a->position.y < pos.y ||
            a->position.y > pos.y + 1)
            continue;
        if (a->owner != map->current_side || a->type == 28 || count == 32)
            return 0;
        input[count] = (int16_t)i;
        sorted[count++] = -1;
        specials += t->unit_traits[6 * a->type + 4] != 0;
        fliers += t->unit_traits[6 * a->type] != 0;
    }
    int later = map->edition == W2C_CLASSIC_111;
    int old = p->garrison[city];
    p->flags[city] = (p->flags[city] & ~0x30) | 4 | (specials ? 16 : 0);
    p->garrison[city] = (uint8_t)count;
    for (int j = 0; j < count; ++j) {
        W2cSelectedArmy *a = &t->world->armies[input[j]];
        if ((a->orders & 15) == 1 && a->vector >> 1 == city) {
            a->orders &= 0xf0;
            a->vector &= 1;
        }
        orders += (a->orders & 15) != 0;
    }
    if (count > 16)
        old = orders = 0;
    if (orders >= 3 && p->role[city] != 7)
        return 1;
    unsigned tile = (unsigned)pos.y * W2C_MAP_WIDTH + pos.x;
    if (!force && old == count &&
        !(later && t->economy.income[map->current_side] <= t->economy.upkeep[map->current_side]) &&
        w2c_dice(t->computer->random, 1, 6, -1) != 0 && !(t->world->tiles[tile + W2C_MAP_WIDTH + 1] & 0x1000))
        return 1;
    p->reserve[city] = 0;
    int role = p->role[city];
    if (role == 4 || role == 5 || role == 8)
        p->role[city] = count < 2 ? 4 : count < w2c_wantedGarrison(t, city) ? 5 : 8;
    int front = w2c_rankGarrison(t, city, count, input, sorted);
    role = p->role[city];
    if (later && !force && p->turns_held[city] > 8 && (role == 4 || role == 5 || role == 6 || role == 8))
        w2c_reduceCityGarrison(t, city, sorted, count, specials);
    int limit = 24, side = map->current_side;
    if (!later && !force && role != 7 && p->turns_held[city] > 10 &&
        t->gold[side] < 300 && t->economy.income[side] < 2 * t->economy.upkeep[side] &&
        count > specials + 4 && w2c_nearestArmyDistance(t, pos, -1) > 10)
        limit = specials + 4 < limit ? specials + 4 : limit;
    for (int i = limit; i < count; ++i) {
        if (sorted[i] < 0)
            continue;
        w2c_disbandComputerArmy(t, sorted[i]);
        sorted[i] = -1;
    }
    if ((!t->computer->distribute_cities || w2c_gameTurn(t) > 2) && count < 2)
        p->role[city] = 4;
    for (int k = 0; k < 4; ++k)
        t->world->tiles[tile + dy[k] * W2C_MAP_WIDTH + dx[k]] &= (uint16_t)~0x1000;
    if (map->hidden_map && p->role[city] == 11 && p->settings[0x24 / 2] < 5) {
        int ground = count - fliers;
        int scouts = ground < 2 ? fliers - (2 - ground) : fliers;
        if (t->computer->distribute_cities && w2c_gameTurn(t) < 3)
            scouts = 1;
        for (int i = 0; i < count && scouts > 0; ++i) {
            int index = sorted[i];
            if (index < 0 || !t->unit_traits[6 * t->world->armies[index].type])
                continue;
            ++p->settings[0x24 / 2];
            w2c_scoutFromCity(t, index, -1);
            sorted[i] = -1;
            --scouts;
        }
    }
    int corner = 0, capacity = front;
    if (!front || p->role[city] == 2 || p->role[city] == 3) {
        corner = 1;
        capacity = 8;
    }
    for (int j = 0; j < count; ++j) {
        if (sorted[j] < 0)
            continue;
        W2cSelectedArmy *a = &t->world->armies[sorted[j]];
        if (!corner)
            ++p->reserve[city];
        a->position.x = pos.x + dx[corner];
        a->position.y = pos.y + dy[corner];
        a->destination.x = a->destination.y = -1;
        a->reserved = 0;
        a->orders &= 0x8f;
        a->arrival = (uint8_t)city;
        a->flags &= (uint16_t)~0x40;
        w2c_markArmyTile(t->world, a);
        if (!--capacity) {
            ++corner;
            capacity = 8;
        }
    }
    return 1;
}

void w2c_reviewGarrisons(W2cTurn *t)
{
    const W2cSearch *map = rules(t);
    for (int city = map->city_count; city-- > 0;)
        if (map->cities[city].owner == map->current_side && !(player(t)->flags[city] & 4))
            w2c_positionCityGarrison(t, city, 0);
}

int w2c_visibleNearArmy(const W2cTurn *t, W2cPoint p)
{
    for (int x = p.x - 1; x <= p.x + 1; ++x)
        for (int y = p.y - 1; y <= p.y + 1; ++y)
            if (x >= 0 && y >= 0 && x < W2C_MAP_WIDTH && y < W2C_MAP_HEIGHT &&
                (rules(t)->visibility[(unsigned)y * W2C_MAP_WIDTH + x] & 32))
                return 1;
    return 0;
}

int w2c_nearestArmyDistance(const W2cTurn *t, W2cPoint from, int owner)
{
    int best = 1000;
    for (int i = t->world->army_count; i-- > 0;) {
        const W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner == 15 || (owner == -1 ? a->owner == rules(t)->current_side : a->owner != owner))
            continue;
        if (rules(t)->hidden_map && !w2c_visibleNearArmy(t, a->position))
            continue;
        int distance = w2c_lordsDistance(from.x, from.y, a->position.x, a->position.y);
        if (distance < best)
            best = distance;
    }
    return best;
}

int w2c_unreservedNeutral(const W2cTurn *t, int city, const int8_t reservations[100])
{
    uint8_t neighbours[6];
    w2c_neutralNeighbours(t, city, neighbours, NULL);
    for (int j = 6; j-- > 0;)
        if (neighbours[j] != 255 && reservations[neighbours[j]] < 3)
            return neighbours[j];
    return 255;
}

void w2c_setArmyOrderTarget(W2cTurn *t, W2cSelectedArmy *a, int order, int target)
{
    W2cPoint p = {-1, -1};
    if (order == 4)
        return;
    if (order == 1) {
        const W2cCity *city = &rules(t)->cities[target];
        p = city->position;
        if (city->owner == rules(t)->current_side) {
            ++p.x;
            ++p.y;
        } else {
            p.x += p.x < a->position.x;
            p.y += p.y < a->position.y;
        }
    } else if (order == 2) {
        const W2cItem *item = &t->economy.items[target];
        p.x = item->x;
        p.y = item->y;
    } else if (order == 3)
        p = t->world->sites[target].position;
    a->destination.x = p.x == -1 ? a->position.x : p.x;
    a->destination.y = p.y == -1 ? a->position.y : p.y;
}

static int grade(const W2cTurn *t, const W2cSelectedArmy *a)
{
    return t->world->strength[29 * rules(t)->current_side + a->type];
}

static int issue_roster_order(W2cTurn *t, const int *roster, int count, int order, int target, uint16_t flags)
{
    W2cSelection *s = t->world->selection;
    int best = -1;
    int group = count > 1 ? w2c_freeArmyGroupId(t, 0) : 0;
    memset(s->armies, 0, sizeof(s->armies));
    for (int i = 0; i < count; ++i) {
        W2cSelectedArmy *a = &t->world->armies[roster[i]];
        s->armies[i] = a;
        int score = grade(t, a);
        if (score > best) {
            best = score;
            s->leader = a;
        }
        a->orders = (uint8_t)((a->orders & 0xf0) | order);
        a->vector = (uint8_t)((a->vector & 1) | (target << 1));
        a->reserved = (uint8_t)group;
        w2c_setArmyOrderTarget(t, a, order, target);
        a->flags = (a->flags & (uint16_t)~0xa0) | flags;
    }
    if (!s->leader)
        return 0;
    w2c_stackMovementMode(t);
    return 1;
}

static int issue_city_order(W2cTurn *t, const int *roster, int count, int city, uint16_t flags)
{
    return issue_roster_order(t, roster, count, 1, city, flags);
}

int w2c_issueSoloExpeditionOrder(W2cTurn *t, int army, int city)
{
    return issue_city_order(t, &army, 1, city, 0x80);
}

int w2c_issueSoloScoutOrder(W2cTurn *t, int army)
{
    return issue_roster_order(t, &army, 1, 4, 0, 0x20);
}

static int chooseAlternateCity(W2cTurn *t, int war, int16_t scan_distance)
{
    W2cSelection *s = t->world->selection;
    W2cMovement *movement = s->movement;
    const W2cSearch *map = movement->search;
    const W2cAIPlayer *strategy = player(t);
    int side = map->current_side;
    int preferred = strategy->settings[0x46 / 2];
    w2c_scanThisArmyLoc(movement, scan_distance, s->leader->position, s->status, s->bonus);
    int best = -1, destination = -1;
    for (int i = map->city_count; i-- > 0;) {
        W2cPoint point = map->cities[i].position;
        int owner = map->cities[i].owner;
        if ((war && owner == side) || map_class(t, point) != 10 || i == preferred ||
            (strategy->flags[i] & 1) ||
            (owner != 15 && owner != side && (t->diplomacy[owner * 8 + side] & 3) != 2))
            continue;
        W2cPoint approach;
        int cost = w2c_cityApproachCost(movement, (int16_t)i, &approach, 0);
        if (approach.x < 0)
            continue;
        int chance = 15;
        if (owner == side)
            cost += 20;
        else
            chance = w2c_estimateComputerCityAttack(t, i);
        int score = -2;
        if (chance >= 51 && cost < s->group_movement_points)
            score = 400 + 10 * chance - cost;
        else if (chance > 10)
            score = 100 + 5 * chance - cost;
        if (score > best) {
            best = score;
            destination = i;
        }
    }
    return destination;
}

static int rerouteCityAssault(W2cTurn *t, int city, W2cPoint target)
{
    const W2cSearch *map = rules(t);
    int side = map->current_side, defender = map->cities[city].owner;
    if (defender >= 8 || (city == player(t)->settings[0x46 / 2] && t->selected_hero))
        return city;
    int estimate = w2c_estimateComputerCityAttackAt(t, city, target);
    int war = (t->diplomacy[defender * 8 + side] & 3) == 2;
    if (!t->levels[defender] && w2c_dice(t->computer->random, 1, 4, -1) == 0)
        war = 1;
    if (war && estimate >= 51)
        return city;
    int alternate = chooseAlternateCity(t, war, 15);
    return alternate < 0 ? city : alternate;
}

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
            int destination = rerouteCityAssault(t, city, t->world->encounter);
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
            chooseAlternateCity(t, 1, s->group_movement_points);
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
    t->selected_hero = NULL;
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

static void w2c_disbandComputerArmy(W2cTurn *t, int index)
{
    W2cSelectedArmy *a = &t->world->armies[index];
    if (a->type == 28)
        w2c_dropDeadHeroItems(t, index, a->position);
    w2c_releaseArmy(a);
}

static int w2c_chooseRescueCity(W2cTurn *t, int party_size)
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

static void w2c_sendStrandedArmyHome(W2cTurn *t, int index)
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

    if (issue_city_order(t, roster, count, city, 0))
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

static void w2c_tryQuickCityAttack(W2cTurn *t, int city)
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
    if (!threatened && target >= 0 && issue_city_order(t, roster, count, target, 0))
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

static void prune_assault_leaders(W2cTurn *t, int index)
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

static void register_assault_leader(W2cTurn *t, int index, const int roster[8], int count)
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

static void assault_support(W2cTurn *t, int index)
{
    const W2cAIPlan *plan = &player(t)->plans[index];
    for (int i = 0; i < 6; ++i) {
        int city = plan->staging_city[i];
        if (city == plan->target || assault_city_owner(t, city) != rules(t)->current_side)
            continue;
        int danger = 0;
        for (int j = 6; j-- > 0;) {
            int owner = assault_city_owner(t, t->world_map->neighbour[city][j]);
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
        if (count > 3 && issue_city_order(t, roster, count, plan->target, 0))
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
        if (assault_city_owner(t, neighbor) == opponent) {
            int cost = t->world_map->cost[city][i];
            score += (cost < 10) + (cost < 20) + (cost < 30) + (cost < 50);
        }
    }
    return score;
}

static void track_assault_capture(W2cTurn *t, int index, int city)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    int old = plan->target;
    if (old == city)
        return;
    w2c_positionCityGarrison(t, city, 1);
    int objective = assault_objective_slot(plan, city);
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
        cancel_assault(t, index);
    } else {
        plan->target = (int16_t)destination;
        p->role[city] = 7;
        assault_support(t, index);
    }
}

static int march_assault_roster(W2cTurn *t, int index, const int roster[8], int count, int city)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    W2cArmyWorld *world = t->world;
    int side = rules(t)->current_side;
    if (map_class(t, rules(t)->cities[city].position) != 10) {
        W2cPoint from = world->armies[roster[0]].position;
        int nearest = 1000;
        for (int i = 0; i < 6; ++i) {
            int objective = plan->objectives[i];
            if (assault_city_owner(t, objective) < 0)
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
        int former = assault_city_owner(t, city), objectives = 0;
        for (int i = 0; i < 6; ++i)
            objectives += plan->objectives[i] != -1;
        if (!issue_city_order(t, party, count, city, 0))
            return 0;
        W2cSelectedArmy *leader = s->leader;
        int result = w2c_marchComputerStack(t, leader->destination, rules(t)->edition == W2C_CLASSIC_111);
        s->leader = NULL;
        if (result == 1) {
            for (int i = 0; i < count; ++i)
                w2c_disbandComputerArmy(t, party[i]);
            w2c_refreshMapOwners(world);
        }
        prune_assault_leaders(t, index);
        if (former == side || assault_city_owner(t, city) != side || t->computer->encounter_result)
            return 3;
        W2cAssaultConquest decision = w2c_assaultConquest(t, city, plan->flags, objectives);
        if (decision == W2C_ASSAULT_OCCUPIED)
            track_assault_capture(t, index, city);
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
        city = chooseAlternateCity(t, 1, 15);
        if (city == -1)
            return 1;
    }
}

enum { ASSAULT_KEEP_ORDER = -2, ASSAULT_RESCAN = -1 };

static int find_assault_detour(W2cTurn *t, int opponent, int roster[8], int *count)
{
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    W2cPoint from = s->leader->position;
    int moves = s->group_movement_points;
    w2c_scanThisArmyLoc(s->movement, 15, from, s->status, s->bonus);
    int chosen = ASSAULT_RESCAN, best_cost = 1000;
    for (int city = rules(t)->city_count; city-- > 0;) {
        if (assault_city_owner(t, city) != opponent)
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
    if (!issue_roster_order(t, roster, *count, 4, 0, 0x20))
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

static void gather_assault_parties(W2cTurn *t, int index)
{
    W2cAIPlan *plan = &player(t)->plans[index];
    for (int i = 4; i-- > 0 && plan->active;) {
        for (;;) {
            prune_assault_leaders(t, index);
            if (plan->party_leader[i] == -1)
                break;
            const W2cSelectedArmy *army = &t->world->armies[plan->party_leader[i]];
            int roster[8];
            int count = collect_assault_roster(t, army->position, army->orders & 15, index + 1, 0, roster);
            if (!count)
                break;
            w2c_stackMovementMode(t);
            int destination = find_assault_detour(t, plan->opponent, roster, &count);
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
            if (assault_city_owner(t, destination) >= 0)
                march_assault_roster(t, index, roster, count, destination);
            if (t->computer->encounter_result)
                return;
            break;
        }
    }
}

static int attack_from_rally(W2cTurn *t, int index)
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
        if (assault_city_owner(t, objective) < 0)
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
    register_assault_leader(t, index, roster, count);
    for (int i = 0; i < count; ++i) {
        W2cSelectedArmy *army = &t->world->armies[roster[i]];
        army->orders = (uint8_t)((army->orders & 0x8f) | ((index + 1) << 4));
    }
    march_assault_roster(t, index, roster, count, target);
    return 1;
}

int w2c_runAssaultParty(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    int side = rules(t)->current_side;
    int capital = w2c_getCityAt(t, t->capitol[side]);
    int owner = assault_city_owner(t, capital);
    if (owner >= 0 && owner != 15 && owner != side) {
        int rival = 0;
        for (int i = p->plan_count; i-- > 0;)
            rival |= p->plans[i].active && p->plans[i].opponent == owner;
        if (!rival) {
            abandon_oldest_assault(t);
            return 0;
        }
    }
    if (!w2c_revalidateAssault(t, index)) {
        cancel_assault(t, index);
        return 0;
    }
    adjust_isolated_rally(t, index);
    int shared = 0;
    for (int i = p->plan_count; i-- > 0;)
        shared |= i != index && p->plans[i].active && p->plans[i].target == plan->target;
    if ((shared || assault_city_owner(t, plan->target) != side) && !replace_assault_rally(t, index))
        return 0;
    gather_assault_parties(t, index);
    if (!plan->active || t->computer->encounter_result)
        return 0;
    w2c_positionCityGarrison(t, plan->target, 1);
    if (attack_from_rally(t, index) && plan->target >= 0 && !t->computer->encounter_result)
        w2c_positionCityGarrison(t, plan->target, 1);
    if (!plan->active || t->computer->encounter_result)
        return 0;
    assault_support(t, index);
    return 1;
}

static void w2c_sendToPassiveNeutral(W2cTurn *t, int city, int army, int8_t reservations[100], int *scout_instead)
{
    const W2cSearch *map = rules(t);
    W2cComputer *ai = t->computer;
    int from = city;
    while (t->world->armies[army].owner == map->current_side) {
        uint8_t next[6], cost[6];
        if (!w2c_neutralNeighbours(t, from, next, cost))
            return;
        int best = -1, best_score = 1000;
        for (int i = 6; i-- > 0;) {
            int other = next[i];
            if (other == 255 || (player(t)->flags[other] & 1))
                continue;
            /* A known target rules out scouting even when its incoming quota is full. */
            *scout_instead = 0;
            if (reservations[other] >= 3)
                continue;
            int score = w2c_dice(ai->random, 1, 10, 0) + cost[i] + 10 * reservations[other];
            if (cost[i] >= 41)
                score += 10;
            if (cost[i] >= 51)
                score += 30;
            if (score < best_score) {
                best_score = score;
                best = other;
            }
        }
        if (best < 0) {
            if (map->hidden_map && ai->last_neutral_origin == city && ai->last_neutral_target >= 0)
                w2c_issueSoloExpeditionOrder(t, army, ai->last_neutral_target);
            return;
        }
        ++reservations[best];
        ai->last_neutral_origin = (int16_t)city;
        ai->last_neutral_target = (int16_t)best;
        if (!w2c_issueSoloExpeditionOrder(t, army, best))
            return;
        w2c_marchComputerStack(t, t->world->selection->leader->destination, 0);
        if (ai->encounter_result || map->cities[best].owner != map->current_side ||
            player(t)->settings[0x48 / 2] || w2c_nearestArmyDistance(t, map->cities[best].position, -1) < 10)
            return;
        from = best;
    }
}

static int collect_neutral_expeditions(W2cTurn *t, int city, int scouts, int roster[8], int *reserves)
{
    W2cPoint origin = rules(t)->cities[city].position;
    int distance = w2c_nearestArmyDistance(t, origin, -1);
    int keep = (distance < 5 ? 2 : 0) + (distance < 15);
    if (player(t)->settings[0x48 / 2])
        keep += rules(t)->edition == W2C_CLASSIC_111 ? 2 : 1;
    int threats = 0;
    int active = 0;
    const W2cAIPlayer *strategy = player(t);
    for (int i = 0; i < 8; ++i)
        threats += strategy->opponent[5][i];
    for (int i = 0; i < 4; ++i)
        active |= strategy->plans[i].active != 0;
    keep += threats < 2 ? threats : 2;
    *reserves = keep;
    int n = 0, flight_only = scouts && w2c_gameTurn(t) > 10;
    for (int i = t->world->army_count; i-- > 0 && n < 8;) {
        const W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner != rules(t)->current_side || (a->orders & 0x7f) || (a->flags & 0x40) ||
            a->position.x != origin.x || a->position.y != origin.y ||
            (scouts && active && a->type == 28) || (flight_only && !t->unit_traits[6 * a->type]))
            continue;
        if (keep)
            --keep;
        else
            roster[n++] = i;
    }
    return n;
}

static int muster_neutral_expeditions(W2cTurn *t, int city, int scouts, int8_t reservations[100])
{
    int roster[8], reserves;
    int n = collect_neutral_expeditions(t, city, scouts, roster, &reserves);
    int scout_instead = n && rules(t)->hidden_map;
    for (int dispatched = 0; dispatched < n; ++dispatched) {
        int best = -1, speed = 0;
        for (int j = n; j-- > 0;) {
            if (roster[j] < 0)
                continue;
            int candidate = t->world->armies[roster[j]].base_movement;
            if (candidate > speed) {
                speed = candidate;
                best = j;
            }
        }
        if (best < 0)
            break;
        if (!reserves && rules(t)->hidden_map &&
            w2c_nearestArmyDistance(t, rules(t)->cities[city].position, -1) < 15)
            break;
        if (scouts)
            w2c_scoutFromCity(t, roster[best], city);
        else
            w2c_sendToPassiveNeutral(t, city, roster[best], reservations, &scout_instead);
        if (t->computer->encounter_result)
            break;
        roster[best] = -1;
    }
    return scout_instead;
}

/* Passive neutral expeditions can only march to discovered objectives. */
void w2c_dispatchNeutralExpeditions(W2cTurn *t)
{
    const W2cSearch *map = rules(t);
    if (t->neutral_level != 0)
        return;
    int8_t reservations[100] = {0};
    W2cAIPlayer *p = player(t);
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner == map->current_side && (a->orders & 15) == 1 && (a->vector >> 1) < map->city_count)
            ++reservations[a->vector >> 1];
    }
    for (int pass = 0; pass < 10; ++pass) {
        int considered = 0;
        for (int city = map->city_count; city-- > 0;) {
            if (map->cities[city].owner != map->current_side || (pass && p->role[city] != 1))
                continue;
            if (p->role[city] == 1) {
                w2c_positionCityGarrison(t, city, 1);
                p->role[city] = 3;
            }
            if (!w2c_neutralNeighbours(t, city, NULL, NULL)) {
                if (p->role[city] == 3 || p->role[city] == 2)
                    p->role[city] = 4;
                if (t->computer->distribute_cities || p->role[city] != 5 || w2c_gameTurn(t) >= 6)
                    continue;
            }
            ++considered;
            int scout_instead = muster_neutral_expeditions(t, city, 0, reservations);
            if (t->computer->encounter_result)
                return;
            if (scout_instead) {
                muster_neutral_expeditions(t, city, 1, reservations);
                p->role[city] = 2;
            } else {
                p->role[city] = w2c_unreservedNeutral(t, city, reservations) == 255 ? 4 : 3;
            }
            if (t->computer->encounter_result)
                return;
        }
        if (!considered)
            break;
    }
}
