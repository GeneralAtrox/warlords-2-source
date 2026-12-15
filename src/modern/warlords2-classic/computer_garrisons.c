#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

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

void w2c_disbandComputerArmy(W2cTurn *t, int index)
{
    W2cSelectedArmy *a = &t->world->armies[index];
    if (a->type == 28)
        w2c_dropDeadHeroItems(t, index, a->position);
    w2c_releaseArmy(a);
}
