#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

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


/* 1.02 623c:0ae7: a roster entry of -1 leaves its selection slot empty and an empty roster changes nothing; order -1
 * keeps each army's order. The leader is the first army of the highest grade. */
int w2c_issueRosterOrder(W2cTurn *t, const int *roster, int count, int order, int target, uint16_t flags)
{
    W2cSelection *s = t->world->selection;
    int best = -1, members = 0;
    for (int i = 0; i < count; ++i)
        members += roster[i] >= 0;
    if (!members)
        return 0;
    /* 1b62:0cde never clears its word for group 1; called from here (623c:0b3e) it reads what deeper calls
       left on the stack. The seed-22 lockstep match saw 0x8000 (round 11, sp fd18) and then 0 (round 12,
       sp fd1c): it depends on stack history. Taken (1) matches the first and more common case. */
    int group = members > 1 ? w2c_freeArmyGroupId(t, 1) : 0;
    memset(s->armies, 0, sizeof(s->armies));
    for (int i = 0; i < count; ++i) {
        if (roster[i] < 0)
            continue;
        W2cSelectedArmy *a = &t->world->armies[roster[i]];
        s->armies[i] = a;
        int score = grade(t, a);
        if (score > best) {
            best = score;
            s->leader = a;
        }
        if (order != -1) {
            a->orders = (uint8_t)((a->orders & 0xf0) | (order & 15));
            a->vector = (uint8_t)((a->vector & 1) | ((target & 0x7f) << 1));
            a->reserved = (uint8_t)group;
            w2c_setArmyOrderTarget(t, a, order, target);
        }
        a->flags = (a->flags & (uint16_t)~0xa0) | flags;
    }
    if (!s->leader)
        return 0;
    w2c_stackMovementMode(t);
    return 1;
}

int w2c_issueCityOrder(W2cTurn *t, const int *roster, int count, int city, uint16_t flags)
{
    return w2c_issueRosterOrder(t, roster, count, 1, city, flags);
}

int w2c_issueSoloExpeditionOrder(W2cTurn *t, int army, int city)
{
    return w2c_issueCityOrder(t, &army, 1, city, 0x80);
}

int w2c_issueSoloScoutOrder(W2cTurn *t, int army)
{
    return w2c_issueRosterOrder(t, &army, 1, 4, 0, 0x20);
}

int w2c_chooseAlternateCity(W2cTurn *t, int war, int16_t scan_distance)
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

int w2c_rerouteCityAssault(W2cTurn *t, int city, W2cPoint target)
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
    int alternate = w2c_chooseAlternateCity(t, war, 15);
    return alternate < 0 ? city : alternate;
}
