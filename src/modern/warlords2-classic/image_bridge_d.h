#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_D_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_D_H

#include "image_bridge.h"
#include "random.h"
#include "combat.h"

/* Comparison library only (W2C_COMPARE): the capture-loot state for the city-conquest twins, on top of
 * image_bridge.h and image_bridge_g4.h. No game rule lives here, only record layouts:
 *   cities  n 65-byte records without their count word (3c04:0x157d), the count taken as n
 *   units   the original's 29 type rows of 62 bytes (w2c_armytypeLookup reads them)
 *   side    3c04:0x110; sides 3c04:0x185 (gold word of eight 20-byte records); scores 3c04:0x10e3 (eight words)
 *   links   the neighbour bytes at ds:0x40ea (six per city, costs 0x258 further on), NULL for none
 *   loot    the loot list at ds:0x410e (see w2c_dLootListIn) */
W2cTurn *w2c_dLootIn(W2cRandom *r, const uint8_t *side, const uint8_t *sides, const uint8_t *scores,
                     const uint8_t *units, const uint8_t *cities, int n, const uint8_t *links, const uint8_t *loot);
void w2c_dLootOut(W2cTurn *t, uint8_t *sides, uint8_t *scores, uint8_t *cities, int n, uint8_t *loot);
/* The loot list at ds:0x410e (20 bytes: three values, total, first slot, count, three unit ids). */
void w2c_dLootListIn(W2cTurn *t, const uint8_t *list);
void w2c_dLootListOut(const W2cTurn *t, uint8_t *list);
/* All 156 rows of map words (2e1d:0, 112 a row), in and back out. */
void w2c_dMapIn(W2cTurn *t, const uint8_t *map);
void w2c_dMapOut(W2cTurn *t, uint8_t *map);

/* The battle record at ds:0x41fa: counts +0xca/+0xcb; per attacker (8) and defender (32) the flag (+0x2/+0xa,
   the ship), survivor (+0x2a/+0x32), type (+0x52/+0x5a) and strength (+0xa2/+0xaa) bytes and the army far
   pointers (+0xcc/+0xec, offsets into 2e1d:0x8880). */
void w2c_dBattleIn(W2cBattle *battle, const uint8_t *record);
/* The loss tallies at 3c04:0x1163: [side][opponent][entry] words, 8 x 8 x 5. */
void w2c_dLossesIn(W2cTurn *t, const uint8_t *losses);
void w2c_dLossesOut(const W2cTurn *t, uint8_t *losses);

#endif
