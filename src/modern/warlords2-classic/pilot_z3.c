#include "pilot_z3.h"
#include "pilot_p.h"
#include "pilot_z.h"
#include "pilot_zw.h"
#include "image_bridge_g1.h"
#include "recruitment.h"

/* 623c:010b (the AI set-up pass, draws the "setting up game" screen) and 7087:00ff (city_start_chosen_production,
   redraws the city dialog) run as the originals. */
W2C_CALLEE_HOOK(void, w2c_startAiSetupBlocks, (void))
W2C_CALLEE_HOOK(void, w2c_cityStartChosenProductionBlocks, (void))

static uint16_t tileOffset(int16_t x, int16_t y)
{
    return (uint16_t)(y * 0xe0 + x * 2);
}

/* 1.02 6f8c:0d4f (army_can_arrive): 0 when a city stands on (x, y) and belongs to another side (owner byte +0x15,
   signed); 1 when the army type's flag byte (6 bytes a type, ds:0x45c4) is set; else 1 when the tile's terrain class
   (3c04:0x710 indexed by the map byte) has a positive word in the passable table at ds:0x1274. */
int16_t w2c_armyCanArriveBlock(int16_t type, int16_t x, int16_t y, const uint8_t *side, const uint8_t *cities,
                               const uint8_t *map, const uint8_t *terrainClass, const uint8_t *typeFlags,
                               const uint8_t *classOk)
{
    static int16_t costs[12];
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint tile;
    tile.x = x;
    tile.y = y;
    w2c_bridgeCitiesIn(b, cities);
    w2c_g1TilesIn(b, map, 784);
    w2c_bridgeClassesIn(b, terrainClass);
    b->turn.unit_traits = typeFlags;
    for (int i = 0; i < 12; ++i) costs[i] = w2c_bridgeWord(classOk, 2u * (unsigned)i);
    b->movement.map.move_cost = costs;
    b->rules.current_side = w2c_bridgeWord(side, 0);
    return w2c_armyCanArrive(&b->turn, type, tile);
}

/* 1.02 6a89:0000 (combat_terrain_class): 0 when the tile's second map byte has bit 5 set; else the terrain class
   (3c04:0x710 indexed by the first byte) minus 4 picks, through the jump table at 6a89:007b: 4 -> 2, 5 and 6 -> 3,
   7 to 9 -> 1, 10 and 11 -> 0; any class outside 4..11 -> 1. */
int16_t w2c_combatTerrainClassBlock(int16_t x, int16_t y, const uint8_t *map, const uint8_t *terrainClass)
{
    uint16_t at = tileOffset(x, y);
    uint16_t pick;
    if ((map[(uint16_t)(at + 1)] >> 5) & 1)
        return 0;
    pick = (uint16_t)((int8_t)terrainClass[map[at]] - 4);
    if (pick > 7)
        return 1;
    if (pick == 0)
        return 2;
    if (pick <= 2)
        return 3;
    if (pick <= 5)
        return 1;
    return 0;
}

/* 1.02 7563:0b47 (standard_planted_at): sets both outputs to -1, then for item `item` (0x1d-byte records at
   3c04:0xce0, kind byte +0x1f) of kind 1 whose tile (x word +0x22, y word +0x24) has bit 6 set in the map flag
   bytes (y * 0x70 + x) stores the tile in the outputs and returns 1; else returns 0. */
int16_t w2c_standardPlantedAtBlock(int16_t item, uint8_t *outX, uint8_t *outY, const uint8_t *items,
                                   const uint8_t *flags)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cPoint tile;
    int16_t planted;
    w2c_bridgeItemsIn(b, items + 9);
    b->rules.visibility = flags;
    planted = w2c_standardPlantedAt(&b->turn, item, &tile);
    w2c_bridgePut(outX, 0, tile.x);
    w2c_bridgePut(outY, 0, tile.y);
    return planted;
}

/* 1.02 7563:0bd9 (cancel_vectors_to_missing_standard): when the current side's standard (item index = side) is not
   planted, every city of that side (owner byte +0x15, signed) with a vector (word +0x31) whose destination (word
   +0x33) is -2 has the vector word cleared. */
void w2c_stopMissingStandardVectorsBlock(const uint8_t *side, uint8_t *cities, const uint8_t *items,
                                         const uint8_t *flags)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesIn(b, cities);
    w2c_bridgeItemsIn(b, items + 9);
    b->rules.visibility = flags;
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_stopMissingStandardVectors(&b->turn);
    w2c_bridgeCitiesOut(b, cities);
}

/* 1.02 7087:00c8 (ui_choose_production): when production slot `slot` (bytes +0x16.. of the chosen city, ds:0xe98)
   is not negative, stores its signed value in the chosen type word (ds:0xe9e); then 7087:00ff redraws the city. */
void w2c_selectCityProductionSlotBlock(int16_t slot, const uint8_t *chosenCity, const uint8_t *cities,
                                       uint8_t *chosenType)
{
    uint16_t at = (uint16_t)(zSWord(chosenCity, 0) * 0x41 + slot);
    int8_t kind = (int8_t)cities[(uint16_t)(0x18 + at)];
    if (kind >= 0)
        zPut(chosenType, 0, kind);
    W2C_CALL(w2c_cityStartChosenProductionBlocks)();
}

/* 1.02 623c:0000 (reset_city_ai_state): for cities 99 down to 0 (not the city count: 100 records), clears the
   bytes +0x2c..+0x2e, the words +0x31, +0x33, +0x35, +0x39, +0x3b, +0x3d, +0x3f and the bytes +0x30 and +0x37,
   +0x38, and copies the owner byte (+0x15) into +0x2f. */
void w2c_resetScenarioCitiesBlock(uint8_t *cities)
{
    int16_t i;
    for (i = 99; i >= 0; i--) {
        uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        c[0x2d] = 0;
        c[0x2e] = 0;
        c[0x2c] = 0;
        zPut(c, 0x35, 0);
        zPut(c, 0x33, 0);
        zPut(c, 0x31, 0);
        c[0x38] = 0;
        c[0x37] = 0;
        zPut(c, 0x3f, 0);
        zPut(c, 0x3d, 0);
        zPut(c, 0x3b, 0);
        zPut(c, 0x39, 0);
        c[0x2f] = c[0x15];
        c[0x30] = 0;
    }
}

/* 1.02 63f5:0000 (start_ai): runs the set-up pass 623c:010b, then clears the eight score words at 3c04:0x10e3 and
   sets the eight words after them (3c04:0x10f3) to -1. tables is the 32 bytes from 0x10e3. */
void w2c_startAIBlock(uint8_t *tables)
{
    int16_t i;
    W2C_CALL(w2c_startAiSetupBlocks)();
    for (i = 0; i < 8; i++) {
        zPut(tables, (uint16_t)(i * 2), 0);
        zPut(tables, (uint16_t)(16 + i * 2), -1);
    }
}

/* 1.02 484e:1063 (update_diplomacy_score): for each other side, from the stance byte relations[me * 8 + other]
   (bits 2-3 = how this side sees it, bits 0-1 = the other way) it adds to this side's score word (3c04:0x10e3) when
   mine < theirs and mine < the other side's own view: (0,1) and (1,2) add dice(1,2) + 1, (0,2) adds dice(1,10) + 10. */
void w2c_scoreDiplomacyBlock(W2cRandom *r, const uint8_t *side, const uint8_t *relations, uint8_t *scores)
{
    int16_t me = zSWord(side, 0), other;
    for (other = 0; other < 8; other++) {
        uint8_t a, b;
        int lo, hi, back, bonus;
        if (other == me)
            continue;
        a = relations[(uint16_t)(me * 8 + other)];
        b = relations[(uint16_t)(other * 8 + me)];
        lo = (a >> 2) & 3;
        hi = a & 3;
        back = (b >> 2) & 3;
        if (!(lo < hi) || !(lo < back))
            continue;
        if ((lo == 0 && hi == 1) || (lo == 1 && hi == 2))
            bonus = (int16_t)(w2c_dice(r, 1, 2, 0) + 1);
        else if (lo == 0 && hi == 2)
            bonus = (int16_t)(w2c_dice(r, 1, 10, 0) + 10);
        else
            continue;
        zPut(scores, (uint16_t)(me * 2), (int16_t)(zSWord(scores, (uint16_t)(me * 2)) + bonus));
    }
}

/* 1.02 558d:0917 (mark_nearest_eligible_city): takes the city at the current side's own spot (side records at
   3c04:0x185, 0x14 bytes, x +0xe, y +0x10); of the cities on terrain class 10 whose second owner byte (+0x2f) is not
   this side and is 15 or a side whose word in ownerFlags (3c04:0x137) is 0, finds the one nearest to that city
   (map_distance below 40, the last city wins ties among equal distances because the scan runs from the last city
   down and only a strictly smaller distance replaces), and writes this side into its +0x2f. The side's spot is
   always inside a city in a running game. */
void w2c_claimNearbyRegionBlock(const uint8_t *side, const uint8_t *sides, uint8_t *cities, const uint8_t *map,
                                const uint8_t *terrainClass, const uint8_t *ownerFlags)
{
    int16_t me = zSWord(side, 0), best = -1, bestDistance = 0x2710, i, home;
    const uint8_t *s = sides + (uint16_t)(me * 0x14);
    const uint8_t *h;
    home = w2c_getCityAtBlock(zSWord(s, 0xe), zSWord(s, 0x10), cities);
    if (home < 0)
        return;
    h = cities + 2 + (uint16_t)(home * 0x41);
    for (i = zSWord(cities, 0); i != 0;) {
        const uint8_t *c;
        int owner;
        int16_t distance;
        i--;
        c = cities + 2 + (uint16_t)(i * 0x41);
        if (terrainClass[map[tileOffset(zSWord(c, 0), zSWord(c, 2))]] != 10)
            continue;
        owner = c[0x2f];
        if (owner == me)
            continue;
        if (owner != 0xf && zWord(ownerFlags, (uint16_t)(owner * 2)) != 0)
            continue;
        distance = w2c_mapDistance(zSWord(c, 0), zSWord(c, 2), zSWord(h, 0), zSWord(h, 2));
        if (distance < 0x28 && distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    if (best != -1)
        cities[2 + (uint16_t)(best * 0x41) + 0x2f] = (uint8_t)me;
}
