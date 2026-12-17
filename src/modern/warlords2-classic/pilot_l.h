#ifndef WARLORDS2_CLASSIC_PILOT_L_H
#define WARLORDS2_CLASSIC_PILOT_L_H

#include <stdint.h>
#include "random.h"

/* Original global blocks are passed as pointers to bytes with the DOS layout. */
int16_t w2c_siteRankValue(int16_t site, const uint8_t *site_count, const uint8_t *site_records,
                          const uint8_t *rank_values);
int16_t w2c_bestHeroCity(W2cRandom *random, int16_t fallback, const uint8_t *city_count, const uint8_t *cities,
                         const uint8_t *current_side, const uint8_t *city_kinds);
int16_t w2c_armyInReachBlock(const uint8_t *army_count, const uint8_t *armies, const uint8_t *current_side,
                               const uint8_t *point);
void w2c_noopNextSideHook(void);
void w2c_emptyStub59bf(void);

#endif
