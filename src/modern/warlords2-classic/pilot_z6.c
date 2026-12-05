#include "pilot_z6.h"
#include <string.h>
#include "pilot_z.h"
#include "pilot_zw.h"
#include "startup.h"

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
    uint8_t *sd;
    int16_t n = 0, i, idx;
    if (side >= 8)
        return;
    sd = sides + (uint16_t)(side * 0x14);
    for (i = 0; i < 8; i++)
        if (zSWord(active, (uint16_t)(i * 2)) != 0)
            n++;
    if (n != 1) {
        const uint8_t *c = 0;
        w2c_countCitiesOwnedBlock(cities, counts);
        idx = w2c_getCityAtBlock(zSWord(sd, 0xe), zSWord(sd, 0x10), cities);
        if (idx >= 0) {
            c = cities + 2 + (uint16_t)(idx * 0x41);
            if (classes[map[(uint16_t)(zSWord(c, 2) * 0xe0 + zSWord(c, 0) * 2)]] != 0xa)
                idx = -1;
        }
        if (zSWord(counts, (uint16_t)(side * 2)) != 0 && (idx < 0 || (int8_t)c[0x15] != side)) {
            idx = W2C_CALL(w2c_nearestCityBlocks)(zSWord(sd, 4), zSWord(sd, 6), side, 0);
            if (idx < 0)
                return;
            c = cities + 2 + (uint16_t)(idx * 0x41);
            zPut(sd, 4, zSWord(c, 0));
            zPut(sd, 6, zSWord(c, 2));
            return;
        }
    }
    zPut(sd, 4, zSWord(sd, 0xe));
    zPut(sd, 6, zSWord(sd, 0x10));
}

/* 7087:1544 (sort_city_production) runs as the original until its block form is proven. */
W2C_CALLEE_HOOK(void, w2c_sortCityProductionBlocks, (int16_t city))

static uint8_t clampDown(uint8_t v, int step, int floor)
{
    return (int16_t)((int8_t)v - step) <= floor ? (uint8_t)floor : (uint8_t)(v - step);
}

/* Random drift of one production slot j of city record c: strength +0x1e, time +0x1a, movement +0x22, cost +0x26. */
static void driftSlot(W2cRandom *r, uint8_t *c, int j)
{
    if (Z6_ROLL(r, 1, 100, 0) < 10) {
        if (Z6_ROLL(r, 1, 100, 0) < 60)
            c[0x1e + j] = (int8_t)c[0x1e + j] + 1 < 9 ? (uint8_t)(c[0x1e + j] + 1) : 9;
        else
            c[0x1e + j] = clampDown(c[0x1e + j], 1, 1);
    }
    if (Z6_ROLL(r, 1, 100, 0) < 20) {
        int16_t d = Z6_ROLL(r, 1, 100, 0);
        if (d < 10)
            c[0x22 + j] = (uint8_t)(c[0x22 + j] + 4);
        else if (d < 60)
            c[0x22 + j] = (uint8_t)(c[0x22 + j] + 2);
        else
            c[0x22 + j] = clampDown(c[0x22 + j], d < 95 ? 2 : 4, 2);
    }
    if ((int8_t)c[0x22 + j] < 6)
        c[0x22 + j] = 6;
    if (Z6_ROLL(r, 1, 100, 0) < 10) {
        uint8_t q = (uint8_t)((int8_t)c[0x26 + j] / 4);
        if (Z6_ROLL(r, 1, 100, 0) < 60)
            c[0x26 + j] = (uint8_t)(c[0x26 + j] - q);
        else
            c[0x26 + j] = (uint8_t)(c[0x26 + j] + q);
    }
    if (Z6_ROLL(r, 1, 100, 0) < 10) {
        if (Z6_ROLL(r, 1, 100, 0) < 60)
            c[0x1a + j] = clampDown(c[0x1a + j], 1, 1);
        else
            c[0x1a + j]++;
    }
}

/* 1.02 79fa:0a75 (setup_city_production): in every city turns production slots (+0x16..+0x19) of type 5 into -1
   and closes the gaps, fills each slot's strength (+0x1e), time (+0x1a), movement (+0x22) and cost (+0x26) from
   bytes 0x16, 0x18, 0x1c and 0x1a of its army type row (types 0..28 looked up in turn; a type with no row keeps
   the previous row), sorts each city's slots (7087:1544), then lets every slot up to the first negative one drift
   at random. row is a 0x3e-byte work buffer for the lookup; it is given back unchanged (the original uses a stack
   local, so the checker passes a block the original never touches). */
void w2c_setupCityProductionBlock(W2cRandom *r, uint8_t *cities, uint8_t *row)
{
    uint8_t cur[0x3e], save[0x3e];
    int16_t i, j, k, t;
    memset(cur, 0, sizeof cur);
    for (i = 0; i < zSWord(cities, 0); i++) {
        uint8_t *slot = cities + 2 + (uint16_t)(i * 0x41) + 0x16;
        for (j = 0; j < 4; j++)
            if (slot[j] == 5)
                slot[j] = 0xff;
        for (j = 0; j < 4; j++)
            if (slot[j] == 0xff) {
                for (k = j; k < 3; k++)
                    slot[k] = slot[k + 1];
                slot[3] = 0xff;
            }
    }
    for (t = 0; t < 0x1d; t++) {
        memcpy(save, row, sizeof save);
        memcpy(row, cur, sizeof cur);
        W2C_CALL(w2c_armytypeLookupBlocks)(t, row);
        memcpy(cur, row, sizeof cur);
        memcpy(row, save, sizeof save);
        for (i = 0; i < zSWord(cities, 0); i++) {
            uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
            for (j = 0; j < 4; j++)
                if ((int8_t)c[0x16 + j] == t) {
                    c[0x1e + j] = cur[0x16];
                    c[0x1a + j] = cur[0x18];
                    c[0x22 + j] = cur[0x1c];
                    c[0x26 + j] = cur[0x1a];
                }
        }
    }
    for (i = 0; i < zSWord(cities, 0); i++)
        W2C_CALL(w2c_sortCityProductionBlocks)(i);
    for (i = 0; i < zSWord(cities, 0); i++) {
        uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        for (j = 0; j < 4 && (int8_t)c[0x16 + j] >= 0; j++)
            driftSlot(r, c, j);
    }
}

/* 6bd8:0000 (set_city_tiles) runs as the original until its block form is proven: it writes the four map tiles
   (2e1d:0) of the city at the far pointer for `owner` (15 is neutral). */
W2C_CALLEE_HOOK(void, w2c_setCityTilesBlocks, (uint8_t *city, int16_t owner))

/* 1.02 79fa:07ca (setup_capitals): from side 7 down to 0 sets each capitol (+0xe/+0x10) to the home (+4/+6), or
   (-1,-1) for an inactive side, and gives the city at the home (828e:044a) to the side, or to 15 when inactive,
   setting its tiles. With a capital given and the distribute word (3c04:0x128) set, neutral cities go round
   the active sides from the last side given one: each takes the neutral city nearest its origin, which becomes
   its home again when dice(1,10,-1) is at most 4 and that city otherwise. Then the city production is set up
   (79fa:0a75) and each city's defence byte (+0x14) is computed (7087:0930). */
void w2c_setupCapitalsBlock(W2cRandom *r, const uint8_t *active, const uint8_t *distribute, uint8_t *sides,
                            uint8_t *cities, uint8_t *row)
{
    int16_t ox[8], oy[8], first = -1, s, city;
    for (s = 7; s >= 0; s--) {
        uint8_t *sd = sides + (uint16_t)(s * 0x14);
        if (zSWord(active, (uint16_t)(s * 2)) != 0) {
            zPut(sd, 0xe, zSWord(sd, 4));
            zPut(sd, 0x10, zSWord(sd, 6));
        } else {
            zPut(sd, 0xe, -1);
            zPut(sd, 0x10, -1);
        }
        ox[s] = zSWord(sd, 4);
        oy[s] = zSWord(sd, 6);
        city = w2c_getCityAtBlock(ox[s], oy[s], cities);
        if (city >= 0) {
            uint8_t *c = cities + 2 + (uint16_t)(city * 0x41);
            if (zSWord(active, (uint16_t)(s * 2)) != 0) {
                W2C_CALL(w2c_setCityTilesBlocks)(c, s);
                c[0x15] = (uint8_t)s;
                first = s;
            } else {
                W2C_CALL(w2c_setCityTilesBlocks)(c, 0xf);
                c[0x15] = 0xf;
            }
        }
    }
    if (first != -1 && zSWord(distribute, 0) != 0) {
        while ((city = W2C_CALL(w2c_nearestCityBlocks)(ox[first], oy[first], 0xf, 0)) >= 0) {
            uint8_t *c = cities + 2 + (uint16_t)(city * 0x41);
            const uint8_t *sd = sides + (uint16_t)(first * 0x14);
            W2C_CALL(w2c_setCityTilesBlocks)(c, first);
            c[0x15] = (uint8_t)first;
            if (Z6_ROLL(r, 1, 10, -1) <= 4) {
                ox[first] = zSWord(sd, 4);
                oy[first] = zSWord(sd, 6);
            } else {
                ox[first] = zSWord(c, 0);
                oy[first] = zSWord(c, 2);
            }
            do
                first = (int16_t)((first + 1) % 8);
            while (zSWord(active, (uint16_t)(first * 2)) == 0);
        }
    }
    w2c_setupCityProductionBlock(r, cities, row);
    for (s = 0; s < zSWord(cities, 0); s++) {
        uint8_t *c = cities + 2 + (uint16_t)(s * 0x41);
        c[0x14] = (uint8_t)w2c_cityComputeDefence((const W2cCityProduction *)(c + 0x16));
    }
}
