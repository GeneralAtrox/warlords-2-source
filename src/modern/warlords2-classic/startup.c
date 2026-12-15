#include "startup.h"
#include <string.h>

static int16_t record_word(const uint8_t *row, unsigned offset)
{
    return (int16_t)((uint16_t)row[offset] | (uint16_t)row[offset + 1] << 8);
}

void w2c_armytypeLookup(const uint8_t *records, int16_t unit, uint8_t result[W2C_TYPE_BYTES])
{
    for (int i = 0; i < W2C_UNIT_TYPES; ++i) {
        const uint8_t *row = records + i * W2C_TYPE_BYTES;
        if (record_word(row, 0) == unit) {
            memcpy(result, row, W2C_TYPE_BYTES);
            return;
        }
    }
}

void w2c_buildArmyMoveFlags(const uint8_t *records, uint8_t traits[W2C_UNIT_TYPES * 6])
{
    uint8_t row[W2C_TYPE_BYTES] = {0};
    const uint8_t fields[6] = {54, 56, 58, 60, 48, 52};
    for (int i = 0; i < W2C_UNIT_TYPES; ++i) {
        w2c_armytypeLookup(records, (int16_t)i, row);
        for (int j = 0; j < 6; ++j)
            traits[6 * i + j] = row[fields[j]];
    }
}

void w2c_setCityTiles(W2cArmyWorld *world, W2cPoint tile, int side)
{
    if (side == 15)
        side = -1;
    uint8_t base = (uint8_t)(side < 6 ? 98 + 2 * side : 128 + 2 * (side - 6));
    unsigned at = (unsigned)tile.y * W2C_MAP_WIDTH + tile.x;
    for (unsigned y = 0; y < 2; ++y)
        for (unsigned x = 0; x < 2; ++x) {
            uint16_t *p = &world->tiles[at + y * W2C_MAP_WIDTH + x];
            *p = (*p & 0xff00U) | (uint16_t)(base + y * 16 + x);
        }
}

int16_t w2c_cityProductionCount(const W2cCityProduction *city)
{
    int16_t count = 0;
    for (int i = 0; i < 4; ++i)
        count += city->units[i] >= 0;
    return count;
}

int16_t w2c_cityComputeDefence(const W2cCityProduction *city)
{
    return w2c_cityProductionCount(city) < 3 ? 1 : 2;
}

void w2c_sortCityProduction(W2cCityProduction *city, const uint8_t *records)
{
    int16_t keys[4];
    uint8_t row[W2C_TYPE_BYTES] = {0};
    int count = 0;
    for (; count < 4 && city->units[count] >= 0; ++count) {
        w2c_armytypeLookup(records, city->units[count], row);
        int16_t key = record_word(row, 30);
        keys[count] = key < 0 ? (int16_t)(0U - (uint16_t)key) : key;
    }
    int8_t *columns[5];
    columns[0] = city->units;
    columns[1] = city->strength;
    columns[2] = city->cost;
    columns[3] = city->movement;
    columns[4] = city->time;
    for (int i = 1; i < count; ++i)
        for (int j = i; j > 0 && keys[j] < keys[j - 1]; --j) {
            int16_t tmp = keys[j];
            keys[j] = keys[j - 1];
            keys[j - 1] = tmp;
            for (int field = 0; field < 5; ++field) {
                int8_t *p = columns[field];
                int8_t saved = p[j];
                p[j] = p[j - 1];
                p[j - 1] = saved;
            }
        }
}

static int roll(W2cStartup *s, int sides, int adjustment)
{
    return s->die(s->context, (int16_t)sides, (int16_t)adjustment);
}

void w2c_setupCityProduction(W2cStartup *s)
{
    int n = s->turn->world->selection->movement->search->city_count;
    W2cCityProduction *cities = s->turn->production;
    for (int i = 0; i < n; ++i) {
        int8_t *units = cities[i].units;
        for (int j = 0; j < 4; ++j)
            if (units[j] == 5)
                units[j] = -1;
        for (int j = 0; j < 4; ++j)
            if (units[j] == -1) {
                for (int k = j; k < 3; ++k)
                    units[k] = units[k + 1];
                units[3] = -1;
            }
    }
    for (int id = 0; id < W2C_UNIT_TYPES; ++id) {
        uint8_t row[W2C_TYPE_BYTES] = {0};
        w2c_armytypeLookup(s->unit_records, (int16_t)id, row);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < 4; ++j)
                if (cities[i].units[j] == id) {
                    cities[i].strength[j] = (int8_t)row[22];
                    cities[i].time[j] = (int8_t)row[24];
                    cities[i].cost[j] = (int8_t)row[26];
                    cities[i].movement[j] = (int8_t)row[28];
                }
    }
    for (int i = 0; i < n; ++i)
        w2c_sortCityProduction(&cities[i], s->unit_records);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < 4 && cities[i].units[j] >= 0; ++j) {
            W2cCityProduction *c = &cities[i];
            if (roll(s, 100, 0) < 10) {
                if (roll(s, 100, 0) < 60)
                    c->strength[j] = c->strength[j] < 8 ? c->strength[j] + 1 : 9;
                else
                    c->strength[j] = c->strength[j] > 2 ? c->strength[j] - 1 : 1;
            }
            if (roll(s, 100, 0) < 20) {
                int r = roll(s, 100, 0);
                int change = r < 10 ? 4 : r < 60 ? 2 : r < 95 ? -2 : -4;
                int value = c->movement[j] + change;
                c->movement[j] = (int8_t)(value < 2 ? 2 : value);
            }
            if (c->movement[j] < 6)
                c->movement[j] = 6;
            if (roll(s, 100, 0) < 10) {
                int change = c->cost[j] / 4;
                c->cost[j] += (int8_t)(roll(s, 100, 0) < 60 ? -change : change);
            }
            if (roll(s, 100, 0) < 10) {
                if (roll(s, 100, 0) < 60)
                    c->time[j] = c->time[j] > 2 ? c->time[j] - 1 : 1;
                else
                    ++c->time[j];
            }
        }
}

void w2c_setupCapitals(W2cStartup *s)
{
    W2cTurn *turn = s->turn;
    W2cArmyWorld *world = turn->world;
    W2cPoint origins[8];
    int first = -1;
    for (int side = 8; side-- > 0;) {
        W2cPoint home = turn->home[side];
        origins[side] = home;
        turn->capitol[side] = home;
        if (!turn->active[side])
            turn->capitol[side].x = turn->capitol[side].y = -1;
        int city = w2c_getCityAt(turn, home);
        if (city >= 0) {
            int owner = turn->active[side] ? side : 15;
            w2c_setCityTiles(world, s->cities[city].position, owner);
            s->cities[city].owner = (uint8_t)owner;
            if (owner != 15)
                first = side;
        }
    }
    if (first != -1 && s->distribute_cities) {
        int side = first, city;
        while ((city = w2c_getNearestCityAt(turn, origins[side], 15, 0)) >= 0) {
            W2cCity *c = &s->cities[city];
            w2c_setCityTiles(world, c->position, side);
            c->owner = (uint8_t)side;
            origins[side] = roll(s, 10, -1) < 5 ? turn->home[side] : c->position;
            do {
                side = (side + 1) % 8;
            } while (!turn->active[side]);
        }
    }
    w2c_setupCityProduction(s);
    for (int i = 0; i < world->selection->movement->search->city_count; ++i)
        s->defence[i] = (uint8_t)w2c_cityComputeDefence(&turn->production[i]);
}

void w2c_setupGarrisons(W2cStartup *s)
{
    W2cTurn *turn = s->turn;
    W2cArmyWorld *world = turn->world;
    W2cMovement *movement = world->selection->movement;
    const int16_t modes[4] = {1, 6, 2, 3};
    for (int i = movement->search->city_count; i-- > 0;) {
        W2cCity *c = &s->cities[i];
        unsigned tile = (unsigned)c->position.y * W2C_MAP_WIDTH + c->position.x;
        if (movement->map.classes[(uint8_t)world->tiles[tile]] != 10)
            continue;
        int fallback = c->owner == 15 && turn->neutral_level == 0;
        if (!fallback) {
            int rank = c->owner == 15 ? roll(s, 4, turn->neutral_level - 2) : 3;
            if (rank > 3)
                rank = 3;
            int count =
                (movement->search->edition == W2C_CLASSIC_111 && s->distribute_cities) ? roll(s, 4, 0) : 1;
            while (count-- > 0) {
                if (!w2c_bestProductionFor(turn, (int16_t)i, modes[rank], -1, 0)) {
                    fallback = 1;
                    break;
                }
                W2cCityProduction *queue = &turn->production[i];
                queue->current = queue->units[w2c_citySlotOfType(queue, queue->current)];
                w2c_produceGarrison(turn, (int16_t)i);
            }
        }
        if (fallback) {
            W2cSelectedArmy *a = w2c_allocateArmy(turn);
            if (a) {
                a->owner = 15;
                a->type = 11;
                a->position = c->position;
                a->strength = 1;
            }
        }
    }
}

void w2c_diplomacyInit(W2cTurn *turn, int16_t enabled)
{
    for (int i = 0; i < 64; ++i)
        turn->diplomacy[i] = (turn->diplomacy[i] & 0xc0U) | (enabled ? 0 : 10);
}
