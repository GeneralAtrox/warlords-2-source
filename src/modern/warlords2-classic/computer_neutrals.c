#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>
#include "computer_armies_local.h"

void w2c_sendToPassiveNeutral(W2cTurn *t, int city, int army, int8_t reservations[100], int *scout_instead)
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

static int w2c_musterNeutralCityExpedition(W2cTurn *t, int city, int8_t reservations[100])
{
    return muster_neutral_expeditions(t, city, 0, reservations);
}

static void w2c_musterNeutralSearchScouts(W2cTurn *t, int city, int8_t reservations[100])
{
    muster_neutral_expeditions(t, city, 1, reservations);
}

static int w2c_runNeutralCityPhase(W2cTurn *t, int pass, int8_t reservations[100])
{
    const W2cSearch *map = rules(t);
    W2cAIPlayer *p = player(t);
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
        int scout_instead = w2c_musterNeutralCityExpedition(t, city, reservations);
        if (t->computer->encounter_result)
            return 0;
        if (scout_instead) {
            w2c_musterNeutralSearchScouts(t, city, reservations);
            p->role[city] = 2;
        } else {
            p->role[city] = w2c_unreservedNeutral(t, city, reservations) == 255 ? 4 : 3;
        }
        if (t->computer->encounter_result)
            return 0;
    }
    return considered;
}

/* Passive neutral expeditions can only march to discovered objectives. */
void w2c_neutralCityScan(W2cTurn *t)
{
    const W2cSearch *map = rules(t);
    if (t->neutral_level != 0)
        return;
    int8_t reservations[100] = {0};
    for (int i = t->world->army_count; i-- > 0;) {
        W2cSelectedArmy *a = &t->world->armies[i];
        if (a->owner == map->current_side && (a->orders & 15) == 1 && (a->vector >> 1) < map->city_count)
            ++reservations[a->vector >> 1];
    }
    for (int pass = 0; pass < 10; ++pass) {
        if (!w2c_runNeutralCityPhase(t, pass, reservations))
            break;
    }
}
