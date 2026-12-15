#ifndef WARLORDS2_CLASSIC_PILOT_X4_H
#define WARLORDS2_CLASSIC_PILOT_X4_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_b.h"
#include "pilot_l.h"
#include "pilot_p.h"
#include "pilot_r.h"
#include "pilot_v.h"
#include "pilot_xh.h"
#include "random.h"

/* Round 5, agent x, group 4: the computer's neutral-city expeditions (57ea:00b5..12eb). Globals are passed as
   pointers to blocks with the original byte layout:
     links    far pointer ds:0x40ea target (6 neighbour bytes per city, their costs +0x258)
     ai       far pointer ds:0x40ee target (the AI block)
     cities   3c04:0x157d (65-byte records, count word at 3c04:0x157b)
     tiles    2e1d:0 (map words, rows of 0xe0 bytes); classes 3c04:0x710 (terrain class by tile byte)
     armies   2e1d:0x8880 (22-byte records, count word 3c04:0x181); side the word at 3c04:0x110
   A `party` argument is the 8-word array of army indices the original keeps in its own stack frame and hands to
   623c:0ae7; the block form takes it from the caller so original callees see it. */

/* The original keeps a party array in a stack frame, where the frames of earlier calls leave their own bytes. A
   caller that hands such an array to a callee which fills it puts the array back as it was afterwards in the
   compare library, so the check sees only what the original's frame really holds; a game build has no use for it. */
#ifdef W2C_COMPARE
#include <string.h>
#define W2C_SCRATCH_SAVE(name, array) uint8_t name[16]; memcpy(name, (array), 16)
#define W2C_SCRATCH_RESTORE(name, array) memcpy((array), name, 16)
#else
#define W2C_SCRATCH_SAVE(name, array)
#define W2C_SCRATCH_RESTORE(name, array)
#endif

int16_t w2c_neutralNeighboursBlock(int16_t city, uint8_t *firstOut, uint8_t *costOut, const uint8_t *links,
                                   const uint8_t *ai, const uint8_t *cities, const uint8_t *tiles,
                                   const uint8_t *classes);
int16_t w2c_unreservedNeutralBlock(int16_t city, const uint8_t *reservations, const uint8_t *links,
                                   const uint8_t *ai, const uint8_t *cities, const uint8_t *tiles,
                                   const uint8_t *classes);
W2C_CALLEE(int16_t, w2c_nearestArmyDistanceBlocksx4, (int16_t x, int16_t y, int16_t owner));
int16_t w2c_nearestArmyDistanceBlock(int16_t x, int16_t y, int16_t owner, const uint8_t *armyCount,
                                     const uint8_t *armies, const uint8_t *side, const uint8_t *flag124,
                                     const uint8_t *flags);
void w2c_scoutFromCityBlock(int16_t army, int16_t flag, uint8_t *armies, int16_t *party);
void w2c_sendToPassiveNeutralBlock(W2cRandom *r, int16_t city, int16_t delta, uint8_t *reservations,
                                   int16_t *party, int16_t *outFlag, const uint8_t *side, const uint8_t *flag11a,
                                   const uint8_t *flag124, const uint8_t *ai, const uint8_t *cities,
                                   const uint8_t *links, const uint8_t *tiles, const uint8_t *classes,
                                   const uint8_t *armyCount, const uint8_t *armies, uint8_t *lastTarget,
                                   uint8_t *lastCity, uint8_t **leader);
int16_t w2c_musterNeutralGroupBlock(W2cRandom *r, int16_t city, uint8_t *reservations, int16_t *party,
                                    const uint8_t *side, const uint8_t *flag11a, const uint8_t *flag124,
                                    const uint8_t *ai, const uint8_t *cities, const uint8_t *links,
                                    const uint8_t *tiles, const uint8_t *classes, const uint8_t *armyCount,
                                    uint8_t *armies, uint8_t *lastTarget, uint8_t *lastCity,
                                    uint8_t **leader);
void w2c_musterNeutralSinglesBlock(int16_t city, int16_t flag, int16_t *party, uint8_t *armies,
                                   const uint8_t *armyCount, const uint8_t *side, const uint8_t *flag124,
                                   const uint8_t *ai, const uint8_t *cities, const uint8_t *capable);
int16_t w2c_dispatchNeutralExpeditionsBlock(W2cRandom *r, int16_t flag, uint8_t *reservations,
                                            int16_t *groupParty, int16_t *scoutParty, const uint8_t *side,
                                            const uint8_t *cityCount, const uint8_t *flag11a,
                                            const uint8_t *flag124, const uint8_t *flag128, uint8_t *ai,
                                            const uint8_t *cities, const uint8_t *links, const uint8_t *tiles,
                                            const uint8_t *classes, const uint8_t *armyCount, uint8_t *armies,
                                            uint8_t *lastTarget, uint8_t *lastCity, uint8_t **leader,
                                            const uint8_t *capable);
int16_t w2c_findScoutAssaultBlock(int16_t army, int16_t x, int16_t y, int16_t *party, uint8_t *armies,
                                  const uint8_t *cityCount, const uint8_t *cities, uint8_t *ai,
                                  const uint8_t *tiles, const uint8_t *classes, const uint8_t *side,
                                  uint8_t **leader);
int16_t w2c_scoutVisitSiteBlock(int16_t army, int16_t x, int16_t y, int16_t *party, uint8_t *armies,
                                const uint8_t *map, const uint8_t *classes, const uint8_t *siteCount,
                                const uint8_t *siteRecords, const uint8_t *rankValues, const uint8_t *side,
                                const uint8_t *armyCount, const uint8_t *capable, uint8_t **leader);
#endif
