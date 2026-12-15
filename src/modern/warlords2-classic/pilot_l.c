#include "pilot_l.h"
#include "pilot_b.h"
#include "game_logic.h"
#include <string.h>

/* The original data is little-endian 16-bit words in byte blocks with its own layout. */
static uint16_t get16(const uint8_t *p, uint16_t at) { return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }

/* 1.02 6087:063c (FUN_6087_063c). The word at 0x958 + 2 * rank for a site, rank being its count of earlier type-1 sites
   (see w2c_siteRankBeforeSite); 0xffff when the site is not in the list. rank_values is the data-segment block at 0x958. */
int16_t w2c_siteRankValue(int16_t site, const uint8_t *site_count, const uint8_t *site_records,
                          const uint8_t *rank_values)
{
    int16_t rank = w2c_siteRankBeforeSite(site, site_count, site_records);
    if (rank == -1)
        return -1;
    return (int16_t)get16(rank_values, (uint16_t)(rank * 2));
}

/* 1.02 5db9:0919 (ai_hero_city). Among the current side's cities (65-byte records from 0x157d, owner byte +0x15, the
   side word at 0x110) it rolls a score for each, highest index first: dice 1d100+100 when the city's kind byte is 7,
   1d100+50 for kind 2, 1d100 for kind 3, none (0) otherwise. Returns the city with the highest score above 0, else
   fallback. city_kinds is the block the far pointer at ds:0x40ee points at; kind of city n is at +0x56 + n. */
int16_t w2c_bestHeroCity(W2cRandom *random, int16_t fallback, const uint8_t *city_count, const uint8_t *cities,
                         const uint8_t *current_side, const uint8_t *city_kinds)
{
    int16_t best = fallback, best_score = 0;
    for (uint16_t n = get16(city_count, 0); n != 0;) {
        uint16_t city = --n;
        if ((int16_t)(int8_t)cities[(uint16_t)(city * 0x41 + 0x15)] != (int16_t)get16(current_side, 0))
            continue;
        int16_t score = 0;
        uint8_t kind = city_kinds[(uint16_t)(city + 0x56)];
        if (kind == 7)
            score = w2c_dice(random, 1, 100, 100);
        else if (kind == 2)
            score = w2c_dice(random, 1, 100, 50);
        else if (kind == 3)
            score = w2c_dice(random, 1, 100, 0);
        if (score > best_score) {
            best = (int16_t)city;
            best_score = score;
        }
    }
    return best;
}

/* 1.02 8c07:09e7 (FUN_8c07_09e7). 1 when the current side (byte at 0x110) has an army record (22 bytes from 0x8880:
   x +0, y +2, side +5, flags +0xc) with x >= 0, flag 1 set and flag 0x40 clear, whose manhattan distance to the word
   pair at ds:0x3250 (16-bit arithmetic, 0 counted as 9000) is below 10000; else 0. The original keeps the nearest
   such army (flag 0x200 apart from the others) in locals it never returns, so only the yes/no leaves. */
int16_t w2c_sideHasArmyInReach(const uint8_t *army_count, const uint8_t *armies, const uint8_t *current_side,
                               const uint8_t *point)
{
    W2cPoint p = {(int16_t)get16(point, 0), (int16_t)get16(point, 2)};
    int16_t found = 0;
    for (uint16_t n = get16(army_count, 0); n != 0;) {
        uint16_t at = (uint16_t)(--n * 0x16);
        W2cSelectedArmy a;
        memset(&a, 0, sizeof(a));
        a.position.x = (int16_t)get16(armies, at);
        a.position.y = (int16_t)get16(armies, (uint16_t)(at + 2));
        a.owner = armies[(uint16_t)(at + 5)];
        a.flags = get16(armies, (uint16_t)(at + 0xc));
        found |= w2c_armyInReach(&a, 1, current_side[0], p);
    }
    return found;
}

/* 1.02 63f5:0034 (FUN_63f5_0034): does nothing; only the frame is set up and torn down. */
void w2c_emptyStub63f5(void) {}

/* 1.02 59bf:0cd2 (FUN_59bf_0cd2): does nothing, the same empty body as w2c_emptyStub63f5. */
void w2c_emptyStub59bf(void) {}
