#include "pilot_z6.h"
#include <string.h>
#include "pilot_z.h"
#include "pilot_zw.h"
#include "startup.h"
#include "image_bridge.h"
#include "turn.h"

/* Original callees (see pilot_zh.c for the shared hooks). 828e:04fa nearest_city; 7087:14ac armytype_lookup
   copies the 0x3e-byte army type row whose first word is `type` to dest (nothing when no row has it). */
W2C_CALLEE(int16_t, w2c_nearestCityBlocks, (int16_t x, int16_t y, int16_t owner, int16_t visibleOnly));
W2C_CALLEE(void, w2c_armytypeLookupBlocks, (int16_t type, uint8_t *dest));
W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));

/* A function that also runs original callees is compared outside its blocks too, where the original dice
   (7ecb:02bf) leaves x87 emulator state the native dice does not; so there the compare library rolls through the
   original dice on the same random state block (as W2C_ROLL in pilot_r.h). Game builds roll with w2c_dice. */
#ifdef W2C_COMPARE
#define Z6_ROLL(r, count, faces, adjustment) ((void)(r), W2C_CALL(w2c_diceBlocks)(count, faces, adjustment))
#else
#define Z6_ROLL(r, count, faces, adjustment) w2c_dice(r, count, faces, adjustment)
#endif

/* 1.02 67cc:08a6 (combat_resolve): fights the two stacks of the battle tables to the end. Blocks: rules is
   3c04:0x126 (+0 nonzero: 24-sided dice, else 20; +8 the hero-protection rule), heroSides the eight words at
   3c04:0xd0, casualties ds:0x41b2 (+0 word set to 1 when a stack starts empty, +2 casualty count, +3 one byte per
   casualty: 1 attacker, 0 defender), hero ds:0x41fa (+0 side, +1 owner), stacks ds:0x4224 (attacker alive +0,
   defender alive +8, attacker type +0x28, attacker hits +0x50, defender hits +0x58, attacker strength +0x78,
   defender strength +0x80, attacker count +0xa0, defender count +0xa1). Each round the defender then the
   attacker roll dice(1,faces,0); the one rolling at most its strength (at least 1) while the other does not
   wins the round and the other loses a hit; below zero hits it dies and the next unit steps in. After 10000
   rounds the defender wins every round. An attacking hero (type 0x1c) takes no hits when the rule is on, the
   side's word is 0 and the owner byte is 15. Returns 1 when the defender stack is used up (or either count is
   0 at the start), 0 when the attacker stack is. d indexes the defender, s the attacker. */
int16_t w2c_resolveBattleBlock(W2cRandom *r, const uint8_t *rules, const uint8_t *heroSides, uint8_t *casualties,
                               const uint8_t *hero, uint8_t *stacks)
{
    int16_t result = 1, d = 0, s = 0;
    int done = 0;
    casualties[2] = 0;
    zPut(casualties, 0, 0);
    if ((int8_t)stacks[0xa0] == s || (int8_t)stacks[0xa1] == d) {
        done = 1;
        zPut(casualties, 0, 1);
    }
    while (!done) {
        int killed = 0;
        int16_t tries = 0;
        int16_t a = (int8_t)stacks[0x80 + d] < 1 ? 1 : (int8_t)stacks[0x80 + d];
        int16_t b = (int8_t)stacks[0x78 + s] < 1 ? 1 : (int8_t)stacks[0x78 + s];
        while (!killed) {
            int16_t r1 = w2c_dice(r, 1, zSWord(rules, 0) ? 0x18 : 0x14, 0);
            int16_t r2 = w2c_dice(r, 1, zSWord(rules, 0) ? 0x18 : 0x14, 0);
            if (tries++ > 10000) {
                r1 = 0;
                r2 = 100;
            }
            if ((r1 <= a && r2 <= b) || (r1 > a && r2 > b))
                continue;
            if (r1 <= a) {
                int prot = zSWord(rules, 8) != 0 && stacks[0x28 + s] == 0x1c &&
                           zSWord(heroSides, (uint16_t)((int8_t)hero[0] * 2)) == 0 && hero[1] == 0xf;
                if (!prot) {
                    stacks[0x50 + s]--;
                    if ((int8_t)stacks[0x50 + s] < 0) {
                        killed = 1;
                        stacks[s] = 0;
                        s++;
                        casualties[(uint16_t)(3 + (int8_t)casualties[2])] = 1;
                        casualties[2]++;
                    }
                }
            } else {
                stacks[0x58 + d]--;
                if ((int8_t)stacks[0x58 + d] < 0) {
                    killed = 1;
                    stacks[8 + d] = 0;
                    d++;
                    casualties[(uint16_t)(3 + (int8_t)casualties[2])] = 0;
                    casualties[2]++;
                }
            }
            if ((int8_t)stacks[0xa1] == d || (int8_t)stacks[0xa0] == s) {
                done = 1;
                result = (int8_t)stacks[0xa1] == d;
            }
        }
    }
    return result;
}

/* 1.02 67cc:10d7 (update_player_city_coordinates): for side < 8, when exactly one side is active the side's home
   (+4/+6) becomes its capitol (+0xe/+0x10). Otherwise the city counts (ds:0x5dea) are recounted and the city at
   the capitol is taken when its tile (map 2e1d:0, y*0xe0 + x*2) has terrain class 10 (table 3c04:0x710); when
   the side owns cities but not that one, home moves to the nearest city the side owns (unchanged when none). */
void w2c_repositionCapitolBlock(int16_t side, const uint8_t *active, uint8_t *sides, const uint8_t *cities,
                                uint8_t *counts, const uint8_t *map, const uint8_t *classes)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeWords8(b->turn.active, active);
    w2c_bridgeSidesIn(b, sides);
    w2c_bridgeCitiesIn(b, cities);
    w2c_bridgeWords8(b->turn.cities_owned, counts);
    w2c_bridgeTilesIn(b, map, 1024);
    w2c_bridgeClassesIn(b, classes);
    w2c_repositionCapitol(&b->turn, side);
    w2c_bridgeSidesOut(b, sides);
    w2c_bridgePutWords8(counts, b->turn.cities_owned);
}

/* 7087:1544 (sort_city_production) runs as the original until its block form is proven. */
W2C_CALLEE_HOOK(void, w2c_sortCityProductionBlocks, (int16_t city))

/* The live setup's dice: the original dice (7ecb:02bf) on the same random state (see Z6_ROLL). */
static int16_t startupDie(void *context, int16_t faces, int16_t adjustment)
{
    return Z6_ROLL((W2cRandom *)context, 1, faces, adjustment);
}

/* 1.02 79fa:0a75 (setup_city_production): the live w2c_setupCityProduction on the city records. `types` is the
   army type handle at 4125:0xe88 (the live lookup and sort read the 62-byte records from it); row is the work
   buffer the original never touches, given back unchanged. */
void w2c_setupCityProductionBlock(W2cRandom *r, uint8_t *cities, uint8_t *row, uint8_t **types, uint8_t **lock)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cStartup s;
    (void)row;
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cities, 0), cities + 2);
    memset(&s, 0, sizeof s);
    s.turn = &b->turn;
    s.cities = b->cities;
    s.defence = b->defence;
    *lock = *types;
    s.unit_records = *types;
    s.die = startupDie;
    s.context = r;
    w2c_setupCityProduction(&s);
    w2c_bridgeCitiesRawOut(b, b->rules.city_count, cities + 2);
}

/* 6bd8:0000 (set_city_tiles) runs as the original until its block form is proven: it writes the four map tiles
   (2e1d:0) of the city at the far pointer for `owner` (15 is neutral). */
W2C_CALLEE_HOOK(void, w2c_setCityTilesBlocks, (uint8_t *city, int16_t owner))

/* 1.02 79fa:07ca (setup_capitals): the live w2c_setupCapitals (homes and capitols from 3c04:0x185 and the
   active words 0x137, the distribute word 0x128, the city records, the map tiles at 2e1d:0 and the army type
   handle at 4125:0xe88) with the original dice. */
void w2c_setupCapitalsBlock(W2cRandom *r, const uint8_t *active, const uint8_t *distribute, uint8_t *sides,
                            uint8_t *cities, uint8_t *row, uint8_t *map, uint8_t **types, uint8_t **lock)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cStartup s;
    (void)row;
    w2c_bridgeWords8(b->turn.active, active);
    w2c_bridgeSidesIn(b, sides);
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cities, 0), cities + 2);
    w2c_bridgeTilesIn(b, map, 1024);
    memset(&s, 0, sizeof s);
    s.turn = &b->turn;
    s.cities = b->cities;
    s.defence = b->defence;
    *lock = *types;
    s.unit_records = *types;
    s.distribute_cities = w2c_bridgeWord(distribute, 0);
    s.die = startupDie;
    s.context = r;
    w2c_setupCapitals(&s);
    w2c_bridgeSidesOut(b, sides);
    w2c_bridgeCitiesRawOut(b, b->rules.city_count, cities + 2);
    w2c_bridgeTilesOut(b, map, 1024);
}
