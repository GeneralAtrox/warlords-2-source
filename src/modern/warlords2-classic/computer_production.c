#include "computer.h"
#include <stddef.h>

static const W2cSearch *map_of(const W2cTurn *turn) { return turn->world->selection->movement->search; }

static W2cAIPlayer *player_for(const W2cTurn *turn)
{
    return &turn->computer->player[map_of(turn)->current_side];
}

int w2c_neutralNeighbours(const W2cTurn *turn, int city, uint8_t neighbours[6], uint8_t costs[6])
{
    const W2cMovement *movement = turn->world->selection->movement;
    const W2cAIPlayer *player = player_for(turn);
    int count = 0;
    for (int i = 0; i < 6; ++i) {
        int other = turn->world_map->neighbour[city][i];
        int cost = turn->world_map->cost[city][i];
        if (neighbours)
            neighbours[i] = 255;
        if (costs)
            costs[i] = 0;
        if (other == 255 || other == player->settings[0x46 / 2])
            continue;
        const W2cCity *target = &movement->search->cities[other];
        W2cPoint p = target->position;
        if (target->owner != 15 ||
            movement->map.classes[(uint8_t)turn->world->tiles[p.y * W2C_MAP_WIDTH + p.x]] != 10 ||
            (count && i >= 2 && cost >= 20))
            continue;
        if (neighbours)
            neighbours[i] = (uint8_t)other;
        if (costs)
            costs[i] = (uint8_t)cost;
        ++count;
    }
    return count;
}

void w2c_reviewHiddenProduction(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *p = player_for(turn);
    for (int city = map->city_count; city-- > 0;) {
        uint8_t neighbours[6];
        if (map->cities[city].owner != map->current_side || p->role[city] != 3 ||
            !w2c_neutralNeighbours(turn, city, neighbours, NULL))
            continue;
        int unmarked = 0;
        for (int i = 0; i < 6; ++i)
            if (neighbours[i] != 255 && !(p->flags[neighbours[i]] & 1))
                unmarked = 1;
        if (!unmarked)
            p->role[city] = 2;
    }
}

int w2c_canSupplyPlan(const W2cTurn *turn, int city, int allow_assigned)
{
    const W2cAIPlayer *p = player_for(turn);
    for (int i = p->plan_count; i-- > 0;)
        if (p->plans[i].active && p->plans[i].target == city)
            return 0;
    return p->role[city] == 8 || p->role[city] == 5 || (allow_assigned && p->role[city] == 6);
}

int w2c_armySlotForPlan(W2cTurn *turn, int city, int16_t *slot)
{
    int unit = w2c_bestProductionFor(turn, (int16_t)city, 3, -1, 1);
    if (unit < 0)
        return 0;
    W2cCityProduction *q = &turn->production[city];
    *slot = w2c_citySlotOfType(q, (int16_t)unit);
    int strength = q->strength[*slot] + (turn->unit_traits[q->units[*slot] * 6 + 5] == 1 ? 2 : 0);
    int size = player_for(turn)->settings[1];
    if (map_of(turn)->edition == W2C_CLASSIC_111)
        return (size < 9 || strength > 3) && (size < 5 || strength > 2);
    return (size < 12 || strength > 2) && (size < 8 || strength > 1);
}

void w2c_selectPlanSuppliers(W2cTurn *turn, int index)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *p = player_for(turn);
    W2cAIPlan *plan = &p->plans[index];
    int16_t strengths[4] = {0}; /* read only for a filled donor slot */
    int minimum = (plan->flags & 16) ? 12 : (plan->flags & 8) ? 16 : plan->minimum_move;
    for (int i = 0; i < 4; ++i)
        plan->donor[i] = -1;
    for (int city = map->city_count; city-- > 0;) {
        int flags = p->flags[city];
        int16_t slot;
        if (map->cities[city].owner != map->current_side || !w2c_canSupplyPlan(turn, city, 0) ||
            ((plan->flags & 16) && !(flags & 8)) || ((plan->flags & 8) && !(flags & 128)) ||
            ((plan->flags & 32) && !(flags & 64)) || (!(plan->flags & 56) && (flags & 200)) ||
            !w2c_armySlotForPlan(turn, city, &slot))
            continue;
        const W2cCityProduction *q = &turn->production[city];
        if (q->movement[slot] < minimum)
            continue;
        int lowest = 100, pick = -1;
        for (int i = 0; i < 4; ++i) {
            if (plan->donor[i] == -1) {
                pick = i;
                break;
            }
            if (strengths[i] < lowest) {
                lowest = strengths[i];
                pick = i;
            }
        }
        if (pick >= 0 && (plan->donor[pick] < 0 || q->strength[slot] >= lowest)) {
            plan->donor[pick] = (int16_t)city;
            strengths[pick] = q->strength[slot];
        }
    }
    for (int i = 0; i < 4; ++i)
        if (plan->donor[i] != -1)
            p->role[plan->donor[i]] = 6;
}

void w2c_refreshPlanSuppliers(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *p = player_for(turn);
    for (int city = map->city_count; city-- > 0;)
        if (map->cities[city].owner == map->current_side && p->role[city] == 6) {
            p->role[city] = 8;
            turn->production[city].vectoring = 0;
        }
    for (int i = 4; i-- > 0;)
        if (p->plans[i].active)
            w2c_selectPlanSuppliers(turn, i);
}

int w2c_replacementProductionSlot(const W2cTurn *turn, int city)
{
    const W2cCityProduction *q = &turn->production[city];
    int result = -1, lowest = 10;
    for (int i = 0; i < 4; ++i) {
        int type = q->units[i];
        if (type == -1)
            return i;
        int strength = q->strength[i] + (turn->unit_traits[type * 6 + 5] == 1 ? 2 : 0);
        if (strength < lowest) {
            lowest = strength;
            result = i;
        }
    }
    return result;
}

static int16_t read_word(const uint8_t *p) { return (int16_t)((uint16_t)p[0] | (uint16_t)p[1] << 8); }

void w2c_buyProductionType(W2cTurn *turn, int city, int slot, int row)
{
    const uint8_t *unit = turn->computer->unit_records + W2C_TYPE_BYTES * row;
    W2cCityProduction *q = &turn->production[city];
    q->units[slot] = unit[0];
    q->time[slot] = unit[24];
    q->strength[slot] = unit[22];
    q->cost[slot] = unit[26];
    q->movement[slot] = unit[28];
    turn->computer->city_defence[city] = (uint8_t)w2c_cityComputeDefence(q);
    turn->gold[map_of(turn)->current_side] -= read_word(unit + 30);
}

void w2c_buyFlyingProduction(W2cTurn *turn, int city)
{
    W2cAIPlayer *p = player_for(turn);
    int slot = w2c_replacementProductionSlot(turn, city);
    if (slot < 0)
        return;
    for (int unit = 0; unit < W2C_UNIT_TYPES; ++unit) {
        if (!turn->unit_traits[unit * 6] || turn->unit_traits[unit * 6 + 4])
            continue;
        for (int row = 0; row < W2C_UNIT_TYPES; ++row) {
            const uint8_t *record = turn->computer->unit_records + W2C_TYPE_BYTES * row;
            if (read_word(record) != unit)
                continue;
            if (turn->gold[map_of(turn)->current_side] >= read_word(record + 30) + 30) {
                w2c_buyProductionType(turn, city, slot, row);
                if (map_of(turn)->edition != W2C_CLASSIC_102)
                    w2c_sortCityProduction(&turn->production[city], turn->computer->unit_records);
                p->flags[city] |= 2;
                turn->production[city].remaining = 0;
                turn->production[city].vectoring = 0;
                return;
            }
            break;
        }
    }
}

void w2c_computerProduction(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    int side = map->current_side;
    W2cAIPlayer *p = player_for(turn);
    w2c_refreshPlanSuppliers(turn);
    if (map->hidden_map)
        w2c_reviewHiddenProduction(turn);
    for (int i = map->city_count; i-- > 0;) {
        if (map->cities[i].owner != side)
            continue;
        W2cCityProduction *q = &turn->production[i];
        q->vectoring = 0;
        q->vector_target.x = q->vector_target.y = -1;
        if (w2c_cityIsBuilding(q))
            continue;
        if (turn->gold[side] < 40 && turn->economy.income[side] < turn->economy.upkeep[side])
            return;
        int mode = 3;
        switch (p->role[i]) {
        case 2:
        case 13:
            if (!(p->flags[i] & 2))
                w2c_buyFlyingProduction(turn, i);
            mode = 4;
            break;
        case 3:
            mode = turn->neutral_level ? 2 : 1;
            break;
        case 4:
            mode = 2;
            break;
        case 8:
            q->remaining = 0;
            continue;
        case 11:
            mode = 4;
            break;
        }
        w2c_bestProductionFor(turn, (int16_t)i, (int16_t)mode, -1, 0);
    }
}

void w2c_vectorPlanProduction(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *p = player_for(turn);
    for (int i = p->plan_count; i-- > 0;) {
        W2cAIPlan *plan = &p->plans[i];
        if (!plan->active || plan->target == -1 || map->cities[plan->target].owner != map->current_side)
            continue;
        p->role[plan->target] = 7;
        for (int j = 4; j-- > 0;) {
            int donor = plan->donor[j];
            if (donor != -1 && p->role[donor] == 6)
                w2c_vectorCityTo(turn, (int16_t)donor, plan->target);
        }
    }
}
