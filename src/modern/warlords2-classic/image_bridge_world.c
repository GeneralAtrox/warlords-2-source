/* Comparison library only: see image_bridge.h. The record layouts follow
 * game_world.c's w2c_gameConnect and game_files.c's w2c_gameReadSave. */
#include "image_bridge.h"
#include <string.h>

static W2cBridge bridge;
static const int16_t move_costs[12] = {1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2};

static int clamp_count(int16_t count, int limit)
{
    return count < 0 ? 0 : count > limit ? limit : count;
}

int16_t w2c_bridgeWord(const uint8_t *p, unsigned offset)
{
    return (int16_t)((uint16_t)p[offset] | (uint16_t)p[offset + 1] << 8);
}

void w2c_bridgePut(uint8_t *p, unsigned offset, int16_t value)
{
    p[offset] = (uint8_t)((uint16_t)value & 0xff);
    p[offset + 1] = (uint8_t)((uint16_t)value >> 8);
}

W2cPoint w2c_bridgePoint(const uint8_t *p, unsigned offset)
{
    W2cPoint result;
    result.x = w2c_bridgeWord(p, offset);
    result.y = w2c_bridgeWord(p, offset + 2);
    return result;
}

void w2c_bridgePutPoint(uint8_t *p, unsigned offset, W2cPoint value)
{
    w2c_bridgePut(p, offset, value.x);
    w2c_bridgePut(p, offset + 2, value.y);
}

W2cBridge *w2c_bridgeReset(void)
{
    W2cBridge *b = &bridge;
    memset(b, 0, sizeof(*b));
    b->turn.world = &b->world;
    b->world.selection = &b->selection;
    b->selection.movement = &b->movement;
    b->movement.search = &b->rules;
    b->movement.cache = &b->cache;
    b->movement.map.tiles = b->tiles;
    b->movement.map.classes = b->classes;
    b->movement.map.move_cost = move_costs;
    b->movement.terrain = b->terrain;
    b->movement.weights = b->weights;
    b->movement.memory_ready = 1;
    b->rules.cities = b->cities;
    b->world.tiles = b->tiles;
    b->world.armies = b->armies;
    b->world.army_capacity = 1000;
    b->world.sites = b->sites;
    b->world.diplomacy = b->diplomacy;
    b->world.can_fly = b->fly;
    b->turn.diplomacy = b->diplomacy;
    b->turn.production = b->production;
    b->turn.unit_traits = b->traits;
    b->turn.economy.items = b->items;
    return b;
}

void w2c_bridgeArmyIn(W2cSelectedArmy *a, const uint8_t *row)
{
    a->position = w2c_bridgePoint(row, 0);
    a->type = row[4];
    a->owner = row[5];
    a->base_movement = (int8_t)row[6];
    a->movement_points = (int8_t)row[7];
    a->strength = (int8_t)row[8];
    a->home_city = (int8_t)row[9];
    a->experience = (int8_t)row[10];
    a->upkeep = (int8_t)row[11];
    a->flags = (uint16_t)w2c_bridgeWord(row, 12);
    a->orders = row[14];
    a->vector = row[15];
    a->arrival = row[16];
    a->reserved = row[17];
    a->destination = w2c_bridgePoint(row, 18);
}

void w2c_bridgeArmyOut(const W2cSelectedArmy *a, uint8_t *row)
{
    w2c_bridgePutPoint(row, 0, a->position);
    row[4] = a->type;
    row[5] = a->owner;
    row[6] = (uint8_t)a->base_movement;
    row[7] = (uint8_t)a->movement_points;
    row[8] = (uint8_t)a->strength;
    row[9] = (uint8_t)a->home_city;
    row[10] = (uint8_t)a->experience;
    row[11] = (uint8_t)a->upkeep;
    w2c_bridgePut(row, 12, (int16_t)a->flags);
    row[14] = a->orders;
    row[15] = a->vector;
    row[16] = a->arrival;
    row[17] = a->reserved;
    w2c_bridgePutPoint(row, 18, a->destination);
}

void w2c_bridgeArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    int n = clamp_count(count, 1000);
    for (int i = 0; i < n; ++i) w2c_bridgeArmyIn(&b->armies[i], records + (size_t)i * W2C_BRIDGE_ARMY);
    b->world.army_count = count;
}

void w2c_bridgeArmiesOut(const W2cBridge *b, int16_t count, uint8_t *records)
{
    int n = clamp_count(count, 1000);
    for (int i = 0; i < n; ++i) w2c_bridgeArmyOut(&b->armies[i], records + (size_t)i * W2C_BRIDGE_ARMY);
}

void w2c_bridgeCitiesIn(W2cBridge *b, const uint8_t *table)
{
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(table, 0), table + 2);
}

void w2c_bridgeCitiesRawIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    int n = clamp_count(count, W2C_GAME_CITIES);
    b->rules.city_count = count;
    for (int i = 0; i < n; ++i) {
        const uint8_t *row = records + W2C_BRIDGE_CITY * i;
        W2cCityProduction *q = &b->production[i];
        b->cities[i].position = w2c_bridgePoint(row, 0);
        b->cities[i].owner = row[21];
        b->defence[i] = row[20];
        b->region[i] = row[47];
        memcpy(q->units, row + 22, 4);
        memcpy(q->time, row + 26, 4);
        memcpy(q->strength, row + 30, 4);
        memcpy(q->movement, row + 34, 4);
        memcpy(q->cost, row + 38, 4);
        q->income = w2c_bridgeWord(row, 42);
        q->current = (int8_t)row[44];
        q->remaining = (int8_t)row[45];
        q->active = (int8_t)row[48];
        q->vectoring = w2c_bridgeWord(row, 49);
        q->vector_target = w2c_bridgePoint(row, 51);
    }
}

void w2c_bridgeCitiesOut(const W2cBridge *b, uint8_t *table)
{
    w2c_bridgeCitiesRawOut(b, b->rules.city_count, table + 2);
}

void w2c_bridgeCitiesRawOut(const W2cBridge *b, int16_t count, uint8_t *records)
{
    int n = clamp_count(count, W2C_GAME_CITIES);
    for (int i = 0; i < n; ++i) {
        uint8_t *row = records + W2C_BRIDGE_CITY * i;
        const W2cCityProduction *q = &b->production[i];
        w2c_bridgePutPoint(row, 0, b->cities[i].position);
        row[21] = b->cities[i].owner;
        row[20] = b->defence[i];
        row[47] = b->region[i];
        memcpy(row + 22, q->units, 4);
        memcpy(row + 26, q->time, 4);
        memcpy(row + 30, q->strength, 4);
        memcpy(row + 34, q->movement, 4);
        memcpy(row + 38, q->cost, 4);
        w2c_bridgePut(row, 42, q->income);
        row[44] = (uint8_t)q->current;
        row[45] = (uint8_t)q->remaining;
        row[48] = (uint8_t)q->active;
        w2c_bridgePut(row, 49, q->vectoring);
        w2c_bridgePutPoint(row, 51, q->vector_target);
    }
}

void w2c_bridgeSitesIn(W2cBridge *b, const uint8_t *table)
{
    w2c_bridgeSitesRawIn(b, w2c_bridgeWord(table, 0), table + 2);
}

void w2c_bridgeSitesRawIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    int n = clamp_count(count, W2C_GAME_SITES);
    b->world.site_count = count;
    for (int i = 0; i < n; ++i) {
        const uint8_t *row = records + W2C_BRIDGE_SITE * i;
        b->sites[i].position = w2c_bridgePoint(row, 0);
        b->sites[i].type = row[24];
        b->site_contents[i] = row[25];
        b->site_guards[i] = row[26];
        b->sites[i].rich = (uint16_t)w2c_bridgeWord(row, 27);
        b->sites[i].revealed_to = (uint16_t)w2c_bridgeWord(row, 29);
    }
}

void w2c_bridgeSitesOut(const W2cBridge *b, uint8_t *table)
{
    int n = clamp_count(b->world.site_count, W2C_GAME_SITES);
    for (int i = 0; i < n; ++i) {
        uint8_t *row = table + 2 + W2C_BRIDGE_SITE * i;
        w2c_bridgePutPoint(row, 0, b->sites[i].position);
        row[24] = b->sites[i].type;
        row[25] = b->site_contents[i];
        row[26] = b->site_guards[i];
        w2c_bridgePut(row, 27, (int16_t)b->sites[i].rich);
        w2c_bridgePut(row, 29, (int16_t)b->sites[i].revealed_to);
    }
}

void w2c_bridgeItemsIn(W2cBridge *b, const uint8_t *records)
{
    for (int i = 0; i < 22; ++i) {
        const uint8_t *row = records + W2C_BRIDGE_ITEM * i;
        W2cItem *item = &b->items[i];
        memcpy(item->name, row, 20);
        item->power = (int8_t)row[20];
        item->amount = (int8_t)row[21];
        item->location = (int8_t)row[22];
        item->carrier = w2c_bridgeWord(row, 23);
        item->x = w2c_bridgeWord(row, 25);
        item->y = w2c_bridgeWord(row, 27);
    }
}

void w2c_bridgeItemsOut(const W2cBridge *b, uint8_t *records)
{
    for (int i = 0; i < 22; ++i) {
        uint8_t *row = records + W2C_BRIDGE_ITEM * i;
        const W2cItem *item = &b->items[i];
        memcpy(row, item->name, 20);
        row[20] = (uint8_t)item->power;
        row[21] = (uint8_t)item->amount;
        row[22] = (uint8_t)item->location;
        w2c_bridgePut(row, 23, item->carrier);
        w2c_bridgePut(row, 25, item->x);
        w2c_bridgePut(row, 27, item->y);
    }
}

void w2c_bridgeSidesIn(W2cBridge *b, const uint8_t *sides)
{
    for (int i = 0; i < 8; ++i) {
        const uint8_t *row = sides + W2C_BRIDGE_SIDE * i;
        b->turn.gold[i] = w2c_bridgeWord(row, 0);
        b->turn.home[i] = w2c_bridgePoint(row, 4);
        b->turn.capitol[i] = w2c_bridgePoint(row, 0xe);
    }
}

void w2c_bridgeSidesOut(const W2cBridge *b, uint8_t *sides)
{
    for (int i = 0; i < 8; ++i) {
        uint8_t *row = sides + W2C_BRIDGE_SIDE * i;
        w2c_bridgePut(row, 0, b->turn.gold[i]);
        w2c_bridgePutPoint(row, 4, b->turn.home[i]);
        w2c_bridgePutPoint(row, 0xe, b->turn.capitol[i]);
    }
}

void w2c_bridgeClassesIn(W2cBridge *b, const uint8_t *classes)
{
    memcpy(b->classes, classes, sizeof(b->classes));
}

void w2c_bridgeWords8(int16_t *out, const uint8_t *words)
{
    w2c_bridgeWordsIn(out, words, 8);
}

void w2c_bridgePutWords8(uint8_t *words, const int16_t *in)
{
    w2c_bridgeWordsOut(words, in, 8);
}

void w2c_bridgeTilesIn(W2cBridge *b, const uint8_t *map, unsigned words)
{
    if (words > W2C_GAME_CELLS) words = W2C_GAME_CELLS;
    for (unsigned i = 0; i < words; ++i) b->tiles[i] = (uint16_t)w2c_bridgeWord(map, 2 * i);
}

void w2c_bridgeTilesOut(const W2cBridge *b, uint8_t *map, unsigned words)
{
    if (words > W2C_GAME_CELLS) words = W2C_GAME_CELLS;
    for (unsigned i = 0; i < words; ++i) w2c_bridgePut(map, 2 * i, (int16_t)b->tiles[i]);
}

void w2c_bridgeCarriedIn(W2cBridge *b, const uint8_t *count, const uint8_t *ids, const uint8_t *names)
{
    W2cEconomy *e = &b->turn.economy;
    e->carried_count = w2c_bridgeWord(count, 0);
    for (int i = 0; i < W2C_BRIDGE_CARRIED; ++i)
        e->carried[i] = w2c_bridgeWord(ids, 2u * (unsigned)i);
    memcpy(e->carried_names, names, sizeof(e->carried_names));
}

void w2c_bridgeCarriedOut(const W2cBridge *b, uint8_t *count, uint8_t *ids, uint8_t *names)
{
    const W2cEconomy *e = &b->turn.economy;
    w2c_bridgePut(count, 0, e->carried_count);
    for (int i = 0; i < W2C_BRIDGE_CARRIED; ++i)
        w2c_bridgePut(ids, 2u * (unsigned)i, e->carried[i]);
    memcpy(names, e->carried_names, sizeof(e->carried_names));
}

uint16_t w2c_bridgeArmyOffset(const W2cBridge *b, const W2cSelectedArmy *army)
{
    return (uint16_t)(0x8880 + (army - b->armies) * W2C_BRIDGE_ARMY);
}

void w2c_bridgeArmyListOut(const W2cBridge *b, uint8_t *list)
{
    for (int i = 0; i < 8; ++i) {
        const W2cSelectedArmy *a = b->world.tile_armies[i];
        w2c_bridgePut(list, 4u * (unsigned)i, (int16_t)(a ? w2c_bridgeArmyOffset(b, a) : 0));
        w2c_bridgePut(list, 4u * (unsigned)i + 2, (int16_t)(a ? 0x1e1d : 0));
    }
}

static const uint8_t *visibility_flags;

static int tile_visible(W2cSelection *selection, W2cPoint tile)
{
    (void)selection;
    return (visibility_flags[(unsigned)tile.y * W2C_MAP_WIDTH + (unsigned)tile.x] & 0x20) != 0;
}

void w2c_bridgeVisibilityIn(W2cBridge *b, const uint8_t *flags)
{
    visibility_flags = flags;
    b->rules.visibility = flags;
    b->selection.tile_visible = tile_visible;
}

void w2c_bridgeTraitsIn(W2cBridge *b, const uint8_t *traits)
{
    memcpy(b->traits, traits, sizeof(b->traits));
}

void w2c_bridgeFullArmiesIn(W2cBridge *b, int16_t count, const uint8_t *records)
{
    /* The nine owner rows of unit strengths the stack lookup reads; the picked army is not used here. */
    static const int8_t strengths[9 * W2C_UNIT_TYPES] = {0};
    b->world.strength = strengths;
    w2c_bridgeArmiesIn(b, 1000, records);
    b->world.army_count = count;
}

W2cNewWorld *w2c_bridgeNewWorld(W2cBridge *b, uint8_t *explored, uint8_t *overlay, uint8_t *fogCache)
{
    static W2cNewWorld world;
    memset(&world, 0, sizeof(world));
    world.explored = explored;
    world.overlay = overlay;
    if (fogCache != NULL)
        memcpy(world.viewport_dirty, fogCache, sizeof(world.viewport_dirty));
    b->turn.world_map = &world;
    return &world;
}

void w2c_bridgeWordsIn(int16_t *out, const uint8_t *p, int count)
{
    for (int i = 0; i < count; ++i) out[i] = w2c_bridgeWord(p, 2u * (unsigned)i);
}

void w2c_bridgeWordsOut(uint8_t *p, const int16_t *in, int count)
{
    for (int i = 0; i < count; ++i) w2c_bridgePut(p, 2u * (unsigned)i, in[i]);
}


/* Five standard producers follow the ordinary city records. */
enum { WIDE = W2C_GAME_CITIES + 5 };
static W2cCityProduction wide[WIDE];

void w2c_bridgeWideCitiesIn(W2cBridge *b, const uint8_t *records)
{
    w2c_bridgeCitiesRawIn(b, WIDE - W2C_GAME_CITIES, records + (size_t)W2C_GAME_CITIES * W2C_BRIDGE_CITY);
    memcpy(wide + W2C_GAME_CITIES, b->production, (WIDE - W2C_GAME_CITIES) * sizeof(wide[0]));
    w2c_bridgeCitiesRawIn(b, W2C_GAME_CITIES, records);
    memcpy(wide, b->production, W2C_GAME_CITIES * sizeof(wide[0]));
    b->turn.production = wide;
}

void w2c_bridgeWideCitiesOut(W2cBridge *b, uint8_t *records)
{
    uint8_t *tail = records + (size_t)W2C_GAME_CITIES * W2C_BRIDGE_CITY;
    int16_t saved = b->rules.city_count;
    memcpy(b->production, wide, W2C_GAME_CITIES * sizeof(wide[0]));
    w2c_bridgeCitiesRawOut(b, W2C_GAME_CITIES, records);
    w2c_bridgeCitiesRawIn(b, WIDE - W2C_GAME_CITIES, tail);
    memcpy(b->production, wide + W2C_GAME_CITIES, (WIDE - W2C_GAME_CITIES) * sizeof(wide[0]));
    w2c_bridgeCitiesRawOut(b, WIDE - W2C_GAME_CITIES, tail);
    b->rules.city_count = saved;
}
