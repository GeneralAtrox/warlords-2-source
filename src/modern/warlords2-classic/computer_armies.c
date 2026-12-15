#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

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

int w2c_assaultCityOwner(const W2cTurn *t, int city)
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

void w2c_cancelAssaultGroup(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    const W2cAIPlan *plan = &p->plans[index];
    if (w2c_assaultCityOwner(t, plan->target) >= 0)
        p->role[plan->target] = 8;
    for (int i = 0; i < 4; ++i)
        if (w2c_assaultCityOwner(t, plan->donor[i]) >= 0)
            p->role[plan->donor[i]] = 8;
    w2c_clearAssaultPlan(t, index);
}

void w2c_abandonOldestAssault(W2cTurn *t)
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
        w2c_cancelAssaultGroup(t, chosen);
}

int w2c_assaultObjectiveSlot(const W2cAIPlan *plan, int city)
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
        if (city == p->settings[0x46 / 2] || w2c_assaultCityOwner(t, city) != plan->opponent)
            plan->objectives[i] = -1;
        else
            ++count;
    }
    for (int j = 6; j-- > 0;) {
        int city = t->world_map->neighbour[plan->target][j];
        if (w2c_assaultCityOwner(t, city) != plan->opponent || city == 255 || (p->flags[city] & 1) ||
            w2c_assaultObjectiveSlot(plan, city) != -1)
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

void w2c_adjustIsolatedRally(W2cTurn *t, int index)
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
        int owner = w2c_assaultCityOwner(t, city);
        if (owner < 0 || (p->flags[city] & 1))
            continue;
        if (owner == plan->opponent) {
            int slot = w2c_assaultObjectiveSlot(plan, -1);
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

int w2c_replaceAssaultRally(W2cTurn *t, int index)
{
    W2cAIPlayer *p = player(t);
    W2cAIPlan *plan = &p->plans[index];
    W2cPoint origin = rules(t)->cities[plan->target].position;
    int destination = -1, best = 1000;
    for (int i = 6; i-- > 0;) {
        int city = t->world_map->neighbour[plan->target][i];
        if (w2c_assaultCityOwner(t, city) != rules(t)->current_side || city_is_rally(p, city))
            continue;
        W2cPoint candidate = rules(t)->cities[city].position;
        int distance = w2c_lordsDistance(origin.x, origin.y, candidate.x, candidate.y);
        if (distance < best) {
            destination = city;
            best = distance;
        }
    }
    if (destination == -1) {
        w2c_cancelAssaultGroup(t, index);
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
        if (!plan->active || w2c_assaultCityOwner(t, plan->target) < 0)
            continue;
        p->role[plan->target] = 7;
        if (w2c_runAssaultParty(t, i))
            ++p->plans[i].active;
        if (t->computer->encounter_result)
            return;
    }
}
