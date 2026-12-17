#include "pilot_da.h"

#include <string.h>

#include "army.h"
#include "assault.h"
#include "computer_hero.h"
#include "computer_neutral.h"
#include "deluxe.h"
#include "first_turn.h"
#include "map_display.h"
#include "palette_cycle.h"
#include "production.h"
#include "saved_player.h"

enum { CITY_RECORD = 65, ARMY_RECORD = 22, ARMY_BANK = 0x8880, ARMIES = 1000, TABLES = 0x710 };

static uint16_t word16(const uint8_t *block, uint32_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void put_word16(uint8_t *block, uint32_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* 2.2.6 23e2:0af9 (FUN_23e2_0af9): the 8 palette-cycle slots (60 bytes each, ds:0x3662) are followed by the
   master flag (ds:0x3842), so cycles is those 481 bytes; W2DPaletteCycles has the same slot layout. */
void w2d_xStopColorCycleBlocks(uint8_t *cycles, int16_t first)
{
    static W2DPaletteCycles c;
    memcpy(c.slots, cycles, sizeof c.slots);
    c.enabled = cycles[sizeof c.slots];
    w2d_xStopColorCycle(&c, first);
    memcpy(cycles, c.slots, sizeof c.slots);
    cycles[sizeof c.slots] = c.enabled;
}

/* 2.2.6 91cd:1f66 (FUN_91cd_1f66): the cycle slots and flag as above, and the three map cycle starts (ds:0x2360). */
void w2d_stopMapColorCyclesBlocks(uint8_t *cycles, uint8_t *map_first)
{
    static W2DPaletteCycles c;
    memcpy(c.slots, cycles, sizeof c.slots);
    c.enabled = cycles[sizeof c.slots];
    for (int i = 0; i < 3; ++i)
        c.map_first[i] = (int16_t)word16(map_first, 2 * i);
    w2d_stopMapColorCycles(&c);
    memcpy(cycles, c.slots, sizeof c.slots);
    cycles[sizeof c.slots] = c.enabled;
    for (int i = 0; i < 3; ++i)
        put_word16(map_first, 2 * i, (uint16_t)c.map_first[i]);
}

/* 2.2.6 bb69:2262 (FUN_bb69_2262): clears bit 0 of the display snapshot's flag byte (ds:0x2ac6, layers[0]). */
void w2d_invalidateMapDisplayBlocks(uint8_t *flag)
{
    W2DMapDisplay display;
    memset(&display, 0, sizeof display);
    display.layers[0] = flag[0];
    w2d_invalidateMapDisplay(&display);
    flag[0] = display.layers[0];
}

/* 2.2.6 8a12:0eef (FUN_8a12_0eef): copies the name (a far pointer) into the hero name buffer (ds:0x8644, 20 bytes
   in the rebuilt session); the original has no length check, so names are kept under 20 bytes. */
void w2d_setOfferedHeroNameBlocks(uint8_t *hero_name, const uint8_t *name)
{
    static W2DSavedCitySession session;
    static W2DSavedPlayer player;
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    session.player = &player;
    player.turn_dialog = 2;
    memcpy(player.hero_name, hero_name, sizeof player.hero_name);
    w2d_setOfferedHeroName(&session, (const char *)name);
    memcpy(hero_name, player.hero_name, sizeof player.hero_name);
}

static int8_t side_of(const uint8_t *state)
{
    return (int8_t)state[0x110];
}

/* 2.2.4 6e89:0ec3 (2.2.6 6eb2:0ec3): state is the game-state segment (4a4b: side 0x110, class table 0x710, ruin
   count 0x80f then 31-byte records with the kind at +24), tiles and roads the map segments, selected the selected
   army record (the far pointer ds:0x804c, 2.2.6 0x80dc, here the 22 bytes it points at). */
int16_t w2d_canUseLastArmyMoveBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *roads,
                                     const uint8_t *selected, int16_t points)
{
    static W2DArmyMap map;
    static W2DPathfinder finder;
    static W2DRuin ruins[40];
    W2DArmy army;
    int16_t count = (int16_t)word16(state, 0x80f);
    if (count > 40)
        count = 40;
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *record = state + 0x811 + 31u * (uint32_t)i;
        ruins[i].position.x = (int16_t)word16(record, 0);
        ruins[i].position.y = (int16_t)word16(record, 2);
        ruins[i].kind = (int8_t)record[24];
    }
    memset(&map, 0, sizeof map);
    memset(&finder, 0, sizeof finder);
    memset(&army, 0, sizeof army);
    army.position.x = (int16_t)word16(selected, 0);
    army.position.y = (int16_t)word16(selected, 2);
    finder.table.tile_classes = (const int8_t *)(state + TABLES);
    finder.world.map_flags = roads;
    finder.world.side = side_of(state);
    map.finder = &finder;
    map.tiles = (uint8_t *)tiles;
    map.selected = &army;
    map.ruins = ruins;
    map.ruin_count = count;
    return w2d_canUseLastArmyMove(&map, points);
}

/* 2.2.4 76ab:01b8 (2.2.6 76d4:01b8): the tile segment holds the tile rows then the 22-byte army records at 0x8880;
   the count is the word at 4a4b:0x181. Returns the army's offset in the segment, or 0 for none. */
int16_t w2d_clearVacatedArmyTileBlocks(uint8_t *tiles, const uint8_t *state, int16_t x, int16_t y)
{
    static W2DArmyMap map;
    int16_t count = (int16_t)word16(state, 0x181);
    if (count < 0 || count > ARMIES)
        count = 0;
    memset(&map, 0, sizeof map);
    map.tiles = tiles;
    map.armies = (W2DArmy *)(tiles + ARMY_BANK);
    map.army_count = count;
    W2DArmy *found = w2d_clearVacatedArmyTile(&map, x, y);
    return found ? (int16_t)(ARMY_BANK + ARMY_RECORD * (found - map.armies)) : 0;
}

/* 2.2.4 81e1:0000 (2.2.6 820d:0000): the tile segment and army bank as above, the city table of 4a4b (count 0x157b,
   65-byte records from 0x157d, owner at +0x15) and the army count (0x181). */
void w2d_rebuildOccupancyBlocks(uint8_t *tiles, const uint8_t *state)
{
    static W2DProduction production;
    static W2DVictory world;
    static W2DAssaultState game;
    static W2DArmyMap map;
    int16_t armies = (int16_t)word16(state, 0x181);
    memset(&production, 0, sizeof production);
    memset(&world, 0, sizeof world);
    memset(&game, 0, sizeof game);
    memset(&map, 0, sizeof map);
    map.tiles = tiles;
    map.armies = (W2DArmy *)(tiles + ARMY_BANK);
    map.army_count = armies < 0 || armies > ARMIES ? 0 : armies;
    game.cities = (W2DCityRecord *)(state + 0x157d);
    game.city_count = (int16_t)word16(state, 0x157b);
    world.map = &map;
    world.game = &game;
    production.world = &world;
    w2d_rebuildOccupancy(&production);
}

/* 2.2.4 9eb8:0c56 (2.2.6 9ee3:0c56): can a unit of `type` be vectored to (x, y)? The original first refuses a city
   (found through the city table, owner byte at +0x15) not held by the current side (4a4b:0x110); the rebuilt
   helper holds the rest (the live caller, standard_has_space in production.c, makes the same city-owner test).
   attributes is the 6-byte-per-type table (ds:0x8160, byte 0 the transport flag) and costs the movement cost words
   per terrain class (ds:0x123a). The original returns in AL. */
extern int can_vector_army_land(const W2DArmyMap *map, const W2DArmy *army, W2DPoint at);

uint8_t w2d_canVectorArmyLandBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *attributes,
                                    const uint8_t *costs, int16_t type, int16_t x, int16_t y)
{
    static W2DArmyMap map;
    static W2DPathfinder finder;
    static int16_t class_costs[16];
    uint8_t transport[29];
    W2DArmy army;
    W2DCity cities[100];
    int16_t count = (int16_t)word16(state, 0x157b);
    if (count > 100)
        count = 100;
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *record = state + 0x157d + (uint32_t)CITY_RECORD * (uint32_t)i;
        cities[i].position.x = (int16_t)word16(record, 0);
        cities[i].position.y = (int16_t)word16(record, 2);
        cities[i].owner = (int8_t)record[0x15];
    }
    int16_t city = w2d_getCityAt(cities, count, x, y);
    if (city >= 0 && (int)(uint8_t)cities[city].owner != (int)(uint8_t)state[0x110])
        return 0;
    for (int i = 0; i < 29; ++i)
        transport[i] = attributes[6 * i];
    for (int i = 0; i < 16; ++i)
        class_costs[i] = (int16_t)word16(costs, 2 * i);
    memset(&map, 0, sizeof map);
    memset(&finder, 0, sizeof finder);
    memset(&army, 0, sizeof army);
    army.type = (int8_t)type;
    finder.table.tile_classes = (const int8_t *)(state + TABLES);
    finder.table.class_costs = class_costs;
    map.finder = &finder;
    map.tiles = (uint8_t *)tiles;
    map.type_transport = transport;
    W2DPoint at = {x, y};
    return (uint8_t)can_vector_army_land(&map, &army, at);
}

/* 2.2.4 9095:00cf mode 2 (2.2.6 90c0:00cf; the item query the functions below and countHeroFlightItems call): sets
   ds:0x87c4 (2.2.6 0x8854) to the number of the 22 item records (state+0xce9, 29 bytes each) that are carried
   (byte 22 == 3) by the army (word at +23), lists their slots from ds:0x8b92 (0x8c22) and copies each record as a
   C string to ds:0x87d2 + 32 * k (0x8862). The army is found by its far pointer in the army bank (highest index
   first), else -1. The rebuilt functions scan the items themselves, so the block form reproduces the query's
   scratch writes. */
void w2d_itemQueryScratch(const uint8_t *state, int16_t army, uint8_t *count, uint8_t *list, uint8_t *names)
{
    int16_t n = 0;
    put_word16(count, 0, 0);
    for (int i = 0; i < 22; ++i) {
        const uint8_t *item = state + 0xce9 + 29u * (uint32_t)i;
        if (item[22] != 3 || (int16_t)word16(item, 23) != army)
            continue;
        put_word16(list, 2u * (uint32_t)n, (uint16_t)i);
        for (int k = 0; k < 300; ++k) {
            names[32u * (uint32_t)n + k] = item[k];
            if (!item[k])
                break;
        }
        put_word16(count, 0, (uint16_t)++n);
    }
}

/* army_segment is the tile segment of the edition (2.2.4 0x2dc1, 2.2.6 0x2c64), passed by the caller. */
int16_t w2d_armyIndexFromFar(const uint8_t *state, uint16_t offset, uint16_t segment, uint16_t army_segment)
{
    for (int16_t i = (int16_t)word16(state, 0x181); i-- > 0;)
        if (segment == army_segment && offset == (uint16_t)(ARMY_BANK + ARMY_RECORD * i))
            return i;
    return -1;
}

/* 2.2.4 8618:1081 (2.2.6 8643:1081): the argument is a far pointer to the army record (offset, segment). */
int16_t w2d_heroItemStrengthBlocks(const uint8_t *state, int16_t offset, int16_t segment, uint8_t *count,
                                   uint8_t *list, uint8_t *names, uint16_t army_segment)
{
    int16_t army = w2d_armyIndexFromFar(state, (uint16_t)offset, (uint16_t)segment, army_segment);
    w2d_itemQueryScratch(state, army, count, list, names);
    return w2d_heroItemStrength(state, army);
}

/* 2.2.4 6c6e:08db (2.2.6 6c97:08db): out is the 48 bytes (army, city, ruin, flight words) of the hero list, plan
   the AI plan the far pointer ds:0xb22 (2.2.6 0xbac) points at (its count word at +0xe), tiles the tile segment with the army
   bank, state the game-state segment (cities 0x157b, ruins 0x80f, items 0xce9, army count 0x181). The original
   calls the item query (8f1a:0999) for each hero it collects, so the scratch it writes is reproduced. */
void w2d_collectComputerHeroesBlocks(uint8_t *out, uint8_t *plan, const uint8_t *state, const uint8_t *tiles,
                                     uint8_t *count, uint8_t *list, uint8_t *names)
{
    static W2DSavedCitySession session;
    static W2DSavedPlayer player;
    static W2DComputerPlan strategy;
    static W2DComputerHeroes heroes;
    static W2DCity cities[100];
    static W2DRuin ruins[40];
    memset(&session, 0, sizeof session);
    memset(&player, 0, sizeof player);
    memset(&strategy, 0, sizeof strategy);
    memset(&heroes, 0, sizeof heroes);
    int16_t city_count = (int16_t)word16(state, 0x157b);
    int16_t ruin_count = (int16_t)word16(state, 0x80f);
    int16_t armies = (int16_t)word16(state, 0x181);
    if (city_count > 100)
        city_count = 100;
    if (ruin_count > 40)
        ruin_count = 40;
    for (int16_t i = 0; i < city_count; ++i) {
        const uint8_t *record = state + 0x157d + (uint32_t)CITY_RECORD * (uint32_t)i;
        cities[i].position.x = (int16_t)word16(record, 0);
        cities[i].position.y = (int16_t)word16(record, 2);
        cities[i].owner = (int8_t)record[0x15];
    }
    for (int16_t i = 0; i < ruin_count; ++i) {
        const uint8_t *record = state + 0x811 + 31u * (uint32_t)i;
        ruins[i].position.x = (int16_t)word16(record, 0);
        ruins[i].position.y = (int16_t)word16(record, 2);
        ruins[i].kind = (int8_t)record[24];
    }
    for (int i = 0; i < 24; ++i)
        ((int16_t *)&heroes)[i] = (int16_t)word16(out, 2u * (uint32_t)i);
    memcpy(strategy.bytes, plan, 16);
    player.state = (uint8_t *)state;
    player.finder.table.tile_classes = (const int8_t *)(state + TABLES);
    session.player = &player;
    session.world.side = side_of(state);
    session.game.city_count = city_count;
    session.game.movement_cities = cities;
    session.map.tiles = (uint8_t *)tiles;
    session.map.armies = (W2DArmy *)(tiles + ARMY_BANK);
    session.map.army_count = armies < 0 || armies > ARMIES ? 0 : armies;
    session.map.ruins = ruins;
    session.map.ruin_count = ruin_count;
    session.map.finder = &player.finder;
    w2d_collectComputerHeroes(&session, &strategy, &heroes);
    for (int i = 0; i < 24; ++i)
        put_word16(out, 2u * (uint32_t)i, (uint16_t)((int16_t *)&heroes)[i]);
    memcpy(plan, strategy.bytes, 16);
    for (int i = 0; i < 6 && heroes.army[i] >= 0; ++i)
        w2d_itemQueryScratch(state, heroes.army[i], count, list, names);
}
