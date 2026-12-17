#include "pilot_db2.h"

#include <string.h>

#include "computer_assault.h"
#include "computer_cities.h"
#include "computer_hero.h"
#include "first_turn.h"
#include "saved_player.h"
#include "victory.h"

enum { MAX_CITIES = 256, CITY_RECORD = 65, NEUTRAL_CITIES = 30 };

static W2DSavedCitySession session;
static W2DSavedPlayer player;
static W2DPathfinder finder;
static W2DCityRecord records[MAX_CITIES];
static W2DCity places[MAX_CITIES];

static int16_t rw(const uint8_t *block)
{
    return (int16_t)(block[0] | block[1] << 8);
}

/* Builds the session the rebuilt functions read from the original's city table: `block` holds the 65-byte
   records (4a4b:0x157d) and count their number. */
static W2DSavedCitySession *open_session(int count, const uint8_t *block, int side)
{
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memset(&finder, 0, sizeof finder);
    if (count < 0)
        count = 0;
    if (count > MAX_CITIES)
        count = MAX_CITIES;
    for (int i = 0; i < count; ++i) {
        memcpy(records[i].bytes, block + CITY_RECORD * i, CITY_RECORD);
        places[i].position.x = rw(block + CITY_RECORD * i);
        places[i].position.y = rw(block + CITY_RECORD * i + 2);
        places[i].owner = (int8_t)block[CITY_RECORD * i + 21];
    }
    session.game.cities = records;
    session.game.movement_cities = places;
    session.game.city_count = (int16_t)count;
    session.world.side = (int16_t)side;
    session.player = &player;
    session.map.finder = &finder;
    return &session;
}

/* 2.2.4 6634:046a (2.2.6 665d:046a): up to six cities of `rival` (owner byte at +0x15 of the city table, count word 4ba8:0x157b
   in front of it) not flagged in the plan (far pointer ds:0xb22, flags at +0x11e) whose cost is lowest. The
   original keeps its reachability words (ds:0x7f9a points at 100 markers, then 100 costs) and zeroes a marker
   once its city is chosen; out_cities and out_costs are the two output word arrays. With no city chosen and the
   flag of plan byte 0x11d clear it stores `fallback` with cost 100, which the rebuilt C leaves to its caller. */
int16_t w2d_rankAssaultTargetsBlocks(const uint8_t *cities, uint8_t *plan, uint8_t *distance, int16_t fallback,
                                     int16_t rival, uint8_t *out_cities, uint8_t *out_costs)
{
    W2DSavedCitySession *s = open_session(rw(cities), cities + 2, 0);
    int reach[100];
    uint8_t record[0x40];
    player.plans = (W2DComputerPlan *)plan;
    for (int i = 0; i < 100; ++i)
        reach[i] = rw(distance + 2 * i) ? rw(distance + 200 + 2 * i) : 10000;
    memset(record, 0, sizeof record);
    memcpy(record + 0x0e, out_cities, 12);
    memcpy(record + 0x26, out_costs, 12);
    int16_t goals = (int16_t)rank_assault_targets(s, rival, reach, record);
    for (int i = 0; i < goals; ++i) {
        int16_t city = rw(record + 0x0e + 2 * i);
        distance[2 * city] = distance[2 * city + 1] = 0;
    }
    memcpy(out_cities, record + 0x0e, 12);
    memcpy(out_costs, record + 0x26, 12);
    if (goals == 0 && !(plan[0x11d] & 1)) {
        out_cities[0] = (uint8_t)fallback;
        out_cities[1] = (uint8_t)((uint16_t)fallback >> 8);
        out_costs[0] = 100;
        out_costs[1] = 0;
        goals = 1;
    }
    return goals;
}

/* 2.2.4 6634:0793 (2.2.6 665d:0793): sets option word +0x2a6 of the plan's slot to the first of bits 1, 2 and 4 whose roll
   succeeds. modes and humans are the word tables at 4ba8:0xc0 and 0xd0, gold the words from 4ba8:0x185 (20 bytes
   a side), side the word 4ba8:0x110. */
void w2d_rollAssaultPolicyBlocks(uint8_t *plan, int16_t slot, const uint8_t *side, const uint8_t *modes,
                                 const uint8_t *humans, const uint8_t *gold, uint32_t *seed)
{
    static uint8_t state[0x100];
    int16_t who = rw(side);
    W2DSavedCitySession *s = open_session(0, state, who);
    memset(state, 0, sizeof state);
    memcpy(state + 0xc0, modes, 16);
    memcpy(state + 0xd0, humans, 16);
    for (int i = 0; i < 8; ++i)
        s->game.gold[i] = rw(gold + 20 * i);
    player.state = state;
    player.seed = *seed;
    int mask = roll_assault_policy(s, plan);
    *seed = player.seed;
    uint8_t *option = plan + 0x2a6 + 0x5c * slot;
    option[0] = (uint8_t)mask;
    option[1] = (uint8_t)((unsigned)mask >> 8);
}

/* 2.2.4 6fc5:024a (2.2.6 6fee:024a): the six cities of route row `origin` (ds:0x7dbe: six bytes a city, then six distances at
   +600) that are neutral (owner 15), on city terrain (class 10), not the plan's word at +0x46 and, once one is
   taken, within 20 for entries 2 to 5. cities are the records, tiles the tile map (224 bytes a row), classes the
   terrain class table (4a4b:0x710). */
int16_t w2d_findNearbyNeutralCitiesBlocks(const uint8_t *cities, const uint8_t *tiles, const uint8_t *classes,
                                          const uint8_t *routes, const uint8_t *plan, int16_t origin,
                                          uint8_t *nearby, uint8_t *distances)
{
    W2DSavedCitySession *s = open_session(NEUTRAL_CITIES, cities, 0);
    player.plans = (W2DComputerPlan *)plan;
    memcpy(player.city_routes, routes, sizeof player.city_routes);
    s->map.tiles = (uint8_t *)tiles;
    finder.table.tile_classes = (const int8_t *)classes;
    return w2d_findNearbyNeutralCities(s, origin, nearby, distances);
}

/* 2.2.4 6c6e:1cbd (2.2.6 6c97:1cbd): item `item` of the ground-item table (4a4b:0xce9, 29-byte records) is a planted standard
   (+22 is 1) near a visible tile (roads, segment 3820) on a square the player may use: a city of its own side
   (city table with count word, from 4a4b:0x157b), or a square with no army or one of its own side (tile byte 1). */
int w2d_isComputerHeroItemEligibleBlocks(const uint8_t *items, const uint8_t *roads, const uint8_t *tiles,
                                         const uint8_t *classes, const uint8_t *cities, const uint8_t *side,
                                         int16_t item)
{
    static uint8_t state[0x1000];
    W2DSavedCitySession *s = open_session(rw(cities), cities + 2, rw(side));
    memset(state, 0, sizeof state);
    memcpy(state + 0xce9, items, 29 * 22);
    player.state = state;
    player.roads = (uint8_t *)roads;
    s->map.tiles = (uint8_t *)tiles;
    finder.table.tile_classes = (const int8_t *)classes;
    return w2d_isComputerHeroItemEligible(s, item);
}

/* 2.2.4 a3fc:00e9 (2.2.6 a427:00e9): cities are the count word and 65-byte records (4a4b:0x157b), tiles the tile map (3c64). */
int16_t w2d_razeCityMapBlocks(uint8_t *cities, uint8_t *tiles, int16_t x, int16_t y)
{
    static W2DVictory world;
    static W2DArmyMap map;
    static W2DAssaultState game;
    int count = rw(cities);
    open_session(count, cities + 2, 0);
    memset(&world, 0, sizeof world);
    memset(&map, 0, sizeof map);
    memset(&game, 0, sizeof game);
    game.cities = records;
    game.movement_cities = places;
    game.city_count = (int16_t)(count > MAX_CITIES ? MAX_CITIES : count);
    map.tiles = tiles;
    world.game = &game;
    world.map = &map;
    int16_t index = w2d_razeCityMap(&world, x, y);
    for (int i = 0; i < game.city_count; ++i)
        memcpy(cities + 2 + CITY_RECORD * i, records[i].bytes, CITY_RECORD);
    return index;
}

/* 2.2.4 89e7:11f6 (2.2.6 8a12:11f6): attributes are the 29 six-byte unit records at ds:0x8160 (2.2.6 0x81f0) (byte 4 marks a unit a hero can
   recruit). The original picks the roll helper by selector; the rebuilt C has the Borland-seed one only. */
int16_t w2d_chooseHeroAllyTypeBlocks(const uint8_t *attributes, int8_t selector, uint32_t *seed)
{
    (void)selector;
    memset(&player, 0, sizeof player);
    memcpy(player.attributes, attributes, sizeof player.attributes);
    return (int16_t)choose_hero_ally_type(&player, seed);
}
