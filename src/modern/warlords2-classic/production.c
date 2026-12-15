#include "production.h"
#include "search.h"
#include "recruitment.h"

static const W2cSearch *map_state(const W2cTurn *turn)
{
    return turn->world->selection->movement->search;
}

int16_t w2c_citySlotOfType(const W2cCityProduction *city, int16_t unit)
{
    for (int16_t i = 0; i < 4; ++i)
        if (city->units[i] == unit)
            return i;
    return 0;
}

void w2c_applyCityProductionChoice(W2cCityProduction *city, int16_t selected_unit)
{
    int slot = w2c_citySlotOfType(city, selected_unit);
    city->current = (int8_t)selected_unit;
    city->remaining = city->time[slot];
}

void w2c_selectCityProductionSlot(W2cCityProduction *city, int16_t slot, int16_t *selected_unit)
{
    if (slot < 0 || slot >= 4)
        return;
    if (city->units[slot] >= 0)
        *selected_unit = city->units[slot];
    w2c_applyCityProductionChoice(city, *selected_unit);
}

void w2c_stopCityProduction(W2cCityProduction *city, int16_t *selected_unit)
{
    city->remaining = 0;
    city->vectoring = 0;
    city->vector_target.x = city->vector_target.y = -1;
    *selected_unit = city->current = -1;
}

int16_t w2c_cityIsBuilding(const W2cCityProduction *city)
{
    return city->remaining && city->remaining != city->time[w2c_citySlotOfType(city, city->current)];
}

int16_t w2c_gameTurn(const W2cTurn *turn)
{
    int16_t round = (int16_t)turn->round;
    return round < 2 ? 1 : round;
}

void w2c_vectorCityTo(W2cTurn *turn, int16_t index, int16_t destination)
{
    W2cCityProduction *city = &turn->production[index];
    if (!w2c_cityIsBuilding(city)) {
        city->vectoring = 0;
        city->vector_target.x = city->vector_target.y = -1;
        return;
    }
    city->vectoring = 1;
    if (index < 100)
        city->vector_target = map_state(turn)->cities[destination].position;
    else
        city->vector_target.x = city->vector_target.y = -2;
}

int16_t w2c_citiesVectoringTo(const W2cTurn *turn, int16_t destination, int16_t sources[100])
{
    const W2cSearch *map = map_state(turn);
    int standard = destination == -2 || destination >= 100;
    int16_t count = 0;
    for (int16_t i = 0; i < map->city_count; ++i) {
        const W2cCityProduction *q = &turn->production[i];
        if (!q->vectoring)
            continue;
        if (standard) {
            if (map->cities[i].owner != map->current_side || q->vector_target.x != -2)
                continue;
        } else {
            /* DOS reads the record even past the count; a negative index reads record 0. */
            W2cPoint p = map->cities[destination >= 0 ? destination : 0].position;
            if (q->vector_target.x != p.x || q->vector_target.y != p.y)
                continue;
        }
        sources[count++] = i;
    }
    return count;
}

int16_t w2c_deliveryDestinationAt(const W2cTurn *turn, W2cPoint tile)
{
    const W2cSearch *map = map_state(turn);
    int16_t city = w2c_getNearestCityAt(turn, tile, map->current_side, 0);
    W2cPoint standard;
    if (city < 0 || !w2c_standardPlantedAt(turn, map->current_side, &standard))
        return city;
    W2cPoint pos = map->cities[city].position;
    W2cMapDistance metric = turn->world->selection->movement->distance;
    if (!metric)
        metric = w2c_lordsDistance;
    if (metric(tile.x, tile.y, standard.x, standard.y) < metric(tile.x, tile.y, pos.x, pos.y))
        return 100 + map->current_side;
    return city;
}

void w2c_handleCityDeliveryClick(W2cTurn *turn, int16_t source, W2cPoint tile)
{
    const W2cSearch *map = map_state(turn);
    if (source < 0 || source >= map->city_count || map->cities[source].owner != map->current_side)
        return;
    W2cCityProduction *queue = &turn->production[source];
    if (queue->remaining <= 0)
        return;
    int16_t destination = w2c_deliveryDestinationAt(turn, tile);
    if (destination < 0)
        return;
    if (destination == source) {
        queue->vectoring = 0;
        queue->vector_target.x = queue->vector_target.y = -1;
        return;
    }
    int16_t sources[100];
    if (w2c_citiesVectoringTo(turn, destination, sources) < 4) {
        queue->vectoring = 1;
        if (destination < 100)
            queue->vector_target = map->cities[destination].position;
        else
            queue->vector_target.x = queue->vector_target.y = -2;
    }
}

int16_t w2c_setCityProduction(W2cTurn *turn, int16_t index, int16_t unit, int16_t vectoring, int16_t target)
{
    W2cCityProduction *city = &turn->production[index];
    int slot = w2c_citySlotOfType(city, unit);
    if (turn->gold[map_state(turn)->current_side] < city->cost[slot] + 30 && w2c_gameTurn(turn) > 5)
        return 0;
    city->current = (int8_t)unit;
    city->remaining = city->time[slot];
    if (vectoring)
        w2c_vectorCityTo(turn, index, target);
    else
        city->vectoring = 0;
    return 1;
}

int16_t w2c_bestProductionFor(W2cTurn *turn, int16_t index, int16_t mode, int16_t target, int16_t inspect)
{
    static const int8_t time_weight[7] = {0, 10, 10, 5, 5, 5, 10};
    static const int8_t strength_weight[7] = {0, 4, 10, 10, 10, 10, 1};
    static const int8_t movement_weight[7] = {0, 1, 1, 1, 1, 1, 10};
    const W2cCityProduction *city = &turn->production[index];
    int best = -1, highest = 0;
    for (int i = 4; i-- > 0;) {
        int unit = city->units[i];
        if (unit < 0)
            continue;
        const uint8_t *traits = &turn->unit_traits[6 * unit];
        int strength = city->strength[i] + (turn->enhanced[map_state(turn)->current_side] ? 2 : 0);
        if (strength > 9)
            strength = 9;
        if (traits[5] == 1)
            strength += 2;
        int time = city->time[i] + (mode != 6 && strength < 3);
        if (time > 10)
            time = 10;
        if (mode == 4 && !traits[0])
            continue;
        int score = (10 - time) * time_weight[mode] + strength * strength_weight[mode] +
                    city->movement[i] * movement_weight[mode] / 2;
        if (score > highest) {
            highest = score;
            best = unit;
        }
    }
    if (inspect)
        return (int16_t)best;
    if (best < 0)
        return 0;
    w2c_setCityProduction(turn, index, (int16_t)best, target != -1, target);
    return 1; /* Reports a candidate even if the treasury prevented the order. */
}

W2cSelectedArmy *w2c_allocateArmy(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    for (int16_t i = 0; i < world->army_capacity && i < 1000; ++i) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->owner != 255)
            continue;
        if (world->army_count <= i)
            world->army_count = i + 1;
        army->owner = (uint8_t)map_state(turn)->current_side;
        army->flags = 1;
        army->vector &= 1;
        army->orders &= 0xf0;
        army->arrival = 255;
        army->reserved = 0;
        army->destination.x = army->destination.y = -1;
        return army;
    }
    return 0;
}

void w2c_markArmyTile(W2cArmyWorld *world, const W2cSelectedArmy *army)
{
    world->tiles[(unsigned)army->position.y * W2C_MAP_WIDTH + army->position.x] |= 0x1000;
}

W2cSelectedArmy *w2c_cityProduceArmy(W2cTurn *turn, int16_t index, W2cPoint tile, int16_t vector)
{
    W2cCityProduction *city = &turn->production[index];
    int slot = w2c_citySlotOfType(city, city->current);
    W2cSelectedArmy *army = w2c_allocateArmy(turn);
    if (!army)
        return 0;
    army->type = (uint8_t)city->current;
    army->owner = map_state(turn)->cities[index].owner;
    army->base_movement = army->movement_points = city->movement[slot];
    army->strength = city->strength[slot];
    if (turn->enhanced[map_state(turn)->current_side])
        army->strength = army->strength + 2 < 10 ? army->strength + 2 : 9;
    army->home_city = (int8_t)index;
    army->experience = 0;
    army->upkeep = city->cost[slot] / 2;
    city->remaining = 0;
    if (vector == -1) {
        army->position = tile;
        w2c_markArmyTile(turn->world, army);
    } else {
        army->position.x = vector < 100 ? -1 : -2;
        army->position.y = -1;
        army->vector |= (uint8_t)((uint16_t)vector << 1);
        army->arrival = 101;
    }
    return army;
}

void w2c_produceGarrison(W2cTurn *turn, int16_t index)
{
    W2cPoint tile = map_state(turn)->cities[index].position;
    W2cSelectedArmy *army = w2c_cityProduceArmy(turn, index, tile, -1);
    if (army)
        army->movement_points = 0;
    turn->production[index].current = -1;
    turn->production[index].remaining = 0;
    turn->world->tiles[(unsigned)tile.y * W2C_MAP_WIDTH + tile.x] |= 0x1000;
}

void w2c_doNeutralProduction(W2cTurn *turn)
{
    if (turn->neutral_level <= 1)
        return;
    const W2cSearch *map = map_state(turn);
    W2cArmyWorld *world = turn->world;
    for (int i = map->city_count; i-- > 0;) {
        W2cPoint tile = map->cities[i].position;
        W2cCityProduction *city = &turn->production[i];
        uint8_t id = (uint8_t)world->tiles[(unsigned)tile.y * W2C_MAP_WIDTH + tile.x];
        if (map->cities[i].owner != 15 || world->selection->movement->map.classes[id] != 10 || !city->active)
            continue;
        if (city->remaining && --city->remaining == 0)
            w2c_produceGarrison(turn, (int16_t)i);
        if (!w2c_cityIsBuilding(city)) {
            int16_t count;
            w2c_armiesAtTile(world, tile, &count);
            if (count < 4)
                w2c_bestProductionFor(turn, (int16_t)i, 2, -1, 0);
        }
    }
}
