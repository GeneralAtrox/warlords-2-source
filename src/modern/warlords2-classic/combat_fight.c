#include "combat.h"
#include "sites.h"
#include "hero_inventory.h"
#include "quests.h"
#include <string.h>
#include "combat_local.h"

/* 67cc:20a8: the defender is the owner nibble of the encounter tile, as the original reads it; its caller has
   already found a city of another side that is not at war (67cc:124a). */
void w2c_declareCityWar(W2cTurn *t)
{
    W2cArmyWorld *w = t->world;
    int side = w->selection->movement->search->current_side;
    int defender = (w->tiles[(unsigned)w->encounter.y * W2C_MAP_WIDTH + w->encounter.x] >> 8) & 15;
    if (defender == 15)
        return;
    uint8_t *relation = &t->diplomacy[8 * side + defender];
    int previous = *relation & 3;
    if (previous < 2) {
        int penalty = previous ? 10 + w2c_dice(t->computer->random, 1, 15, 0)
                               : 100 + w2c_dice(t->computer->random, 1, 100, 0);
        add_counter(&t->diplomacy_score[side], penalty);
    }
    *relation = (*relation & 0xf0) | 10;
    relation = &t->diplomacy[8 * defender + side];
    *relation = (*relation & 0xf0) | 10;
    w2c_recordBattleHistory(t, side, 8, side, defender, "");
}

static int w2c_fightCityBattle(W2cTurn *t, int city, int human, int entry_cost)
{
    W2cBattle battle;
    if (!w2c_prepareLandBattle(t, &battle, city))
        return 0;
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    W2cCombat *combat = t->computer->combat;
    if (human)
        combat->entry_cost = (int16_t)entry_cost;
    int side = s->movement->search->current_side;
    combat->last_army = (int16_t)(s->leader - w->armies);
    combat->last_city = (int16_t)city;
    combat->contact = w->encounter;
    ++combat->battle_number;
    unsigned square = (unsigned)w->encounter.y * W2C_MAP_WIDTH + w->encounter.x;
    int defender = city >= 0 ? combat->cities[city].owner : (w->tiles[square] >> 8) & 15;
    if (city >= 0) {
        if (!human && t->world_map && t->world_map->diplomacy_enabled && defender != 15 &&
            (t->diplomacy[8 * side + defender] & 3) != 2)
            w2c_declareCityWar(t);
        t->production[city].active |= (uint8_t)(1u << side);
    }
    if (s->movement->search->edition == W2C_CLASSIC_111)
        s->multiple = battle.attacker_count > 1;
    if (w2c_enterLandBattle(t, &battle) && human)
        w2c_prepareLandBattle(t, &battle, city);
    /* Unoccupied roster entries retain the last battle's type bytes in DOS. */
    for (int i = 0; i < battle.attacker_count; ++i)
        combat->roster_types[i] = (uint8_t)battle.attackers[i].type;
    for (int i = 0; i < battle.defender_count; ++i)
        combat->roster_types[W2C_ATTACKERS+i] = (uint8_t)battle.defenders[i].type;
    W2cPoint site = city >= 0 ? combat->cities[city].position : combat->contact;
    int fortified = w->tiles[(unsigned)site.y * W2C_MAP_WIDTH + site.x] & 0x2000;
    combat->attacker_won =
        (int16_t)w2c_resolveBattle(&battle, t->computer->random, combat->alternate_dice, 0);
    w2c_recordDefenderBattle(t, &battle, side, defender, city);
    if (human)
        w2c_refreshMapOwners(w);
    w2c_applyBattleOutcome(t, &battle, city, defender, fortified);
    if (human && combat->attacker_won) {
        int16_t count;
        w->tiles[(unsigned)w->encounter.y * W2C_MAP_WIDTH + w->encounter.x] |= 0x1000;
        W2cSelectedArmy *leader = w2c_armiesAtTile(w, w->encounter, &count);
        if (leader)
            w2c_selectArmyGroup(t, leader);
    }
    if (combat->attacker_won)
        w2c_checkRegularMedals(t, &battle);
    w2c_checkBattleQuest(t, &battle, defender);
    if (!human) {
        w2c_refreshMapOwners(w);
        if (t->service)
            t->service(t, W2C_SHOW_COMPUTER_BATTLE, 0);
    }
    return 1;
}

int w2c_fightComputerFieldArmy(W2cTurn *t)
{
    if (!w2c_fightCityBattle(t, -1, 0, 0))
        return -1;
    int survivors = t->world->group_count;
    if (survivors)
        w2c_stackMovementMode(t);
    return survivors;
}

static void follow_attacking_army(W2cTurn *t, W2cPoint from, W2cPoint to)
{
    W2cPoint *center = &t->world_map->viewport;
    W2cPoint *origin = &t->world->selection->viewport;
    int right = center->x + 4, bottom = center->y + 4;
    if (right > W2C_MAP_WIDTH)
        right = W2C_MAP_WIDTH;
    if (bottom > W2C_MAP_HEIGHT)
        bottom = W2C_MAP_HEIGHT;
    if (from.x > origin->x && from.x < right && from.y > origin->y && from.y < bottom) {
        int dx = to.x > from.x && center->x + 1 < to.x && right < W2C_MAP_WIDTH - 1 ? 1
                 : to.x < from.x && to.x < center->x && origin->x > 0               ? -1
                                                                                    : 0;
        int dy = to.y > from.y && center->y + 1 < to.y && bottom < W2C_MAP_HEIGHT - 1 ? 1
                 : to.y < from.y && to.y < center->y && origin->y > 0                 ? -1
                                                                                      : 0;
        center->x = (int16_t)(center->x + dx);
        center->y = (int16_t)(center->y + dy);
        origin->x = (int16_t)(origin->x + dx);
        origin->y = (int16_t)(origin->y + dy);
    } else {
        *center = from;
        origin->x = from.x < 4 ? 0 : from.x - 4;
        origin->y = from.y < 4 ? 0 : from.y - 4;
    }
}

static int w2c_attackHumanLand(W2cTurn *t, int field)
{
    W2cSelection *s = t->world->selection;
    if (!s->leader || !t->computer || !t->computer->combat)
        return 0;
    W2cPoint encounter = t->world->encounter;
    int city = w2c_getCityAt(t, encounter);
    if (field ? city >= 0 : city < 0)
        return 0;
    unsigned index = (unsigned)encounter.y * W2C_MAP_WIDTH + encounter.x;
    int ground = s->movement->map.classes[(uint8_t)t->world->tiles[index]];
    int cost = s->movement->map.move_cost[ground];
    int points = s->multiple ? s->group_movement_points : s->leader->movement_points;
    int owner = (t->world->tiles[index] >> 8) & 15;
    int side = s->movement->search->current_side;
    if (owner == side)
        return 0;
    if (owner < 8 && t->world_map->diplomacy_enabled) {
        int relation = t->diplomacy[side * 8 + owner] & 3;
        if (!relation || (city > 0 && relation == 1))
            return 0;
    }
    if (field) {
        if (owner >= 8 || !(t->world->tiles[index] & 0x1000) || ground == 10)
            return 0;
    }
    if ((!field && ground != 10) || points < 1 ||
        (s->status != 2 && cost < 1 && !(s->movement->search->visibility[index] & 31)))
        return 0;
    W2cPoint from = s->leader->position;
    if (!w2c_fightCityBattle(t, city, 1, cost < 2 ? 2 : cost))
        return 0;
    t->computer->combat->capture_pending = !field && t->computer->combat->attacker_won;
    t->stop_after_computer = t->computer->combat->capture_pending;
    follow_attacking_army(t, from, encounter);
    return 1;
}

int w2c_attackNeutralCity(W2cTurn *t)
{
    int city = w2c_getCityAt(t, t->world->encounter);
    return city >= 0 && t->world->selection->movement->search->cities[city].owner == 15 && w2c_attackCity(t);
}

int w2c_attackCity(W2cTurn *t)
{
    return w2c_attackHumanLand(t, 0);
}

int w2c_attackHostileArmy(W2cTurn *t)
{
    return w2c_attackHumanLand(t, 1);
}

int w2c_fightComputerCity(W2cTurn *t, int city)
{
    W2cArmyWorld *w = t->world;
    W2cSelection *s = w->selection;
    const W2cSearch *map = s->movement->search;
    int side = map->current_side;
    if (city < 0 || city >= map->city_count || w2c_getCityAt(t, w->encounter) != city)
        return 0;
    int previous = map->cities[city].owner;
    if (!w2c_fightCityBattle(t, city, 0, 0))
        return 0;
    if (previous == 15 && map->cities[city].owner == side)
        t->computer->player[side].role[city] = 1;
    for (int i = 0; i < w->group_count; ++i) {
        s->armies[i]->orders &= 0xf0;
        s->armies[i]->vector &= 1;
    }
    return 1;
}
