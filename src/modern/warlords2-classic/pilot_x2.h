#ifndef WARLORDS2_CLASSIC_PILOT_X2_H
#define WARLORDS2_CLASSIC_PILOT_X2_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_b.h"
#include "pilot_i.h"
#include "pilot_n.h"
#include "pilot_q.h"
#include "pilot_r.h"
#include "pilot_v.h"
#include "pilot_xh.h"
#include "random.h"

/* Round 5, agent x2: block forms of the computer's assault-party routines (563e, 558d:0851). Globals are passed
   as pointers to blocks with the original byte layout; memory handles and original callees follow block_hooks.h.
   `ai` is the block the far pointer at ds:0x40ee points at: the side's assault groups sit from +0x24c in
   records of 0x5c bytes (+0x24c counter, +0x24e side, +0x250 city, +0x252 four words, +0x25a six candidate
   cities, +0x272 and +0x27e six words each, +0x28a four leader army slots), their count is the word at
   +0x24a, and bytes +0x56 + city are the per-city states. `armies` is the block at 2e1d:0x8880 (22-byte
   records: x, y, owner +5, type +4, score +8, group tag +0xe, flags +0xf). */

static inline uint16_t x2Word(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static inline void x2Put(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Offset of a field of assault group `group` in the AI block (16-bit wrap as in the original). */
static inline uint16_t x2Group(int16_t group, uint16_t field)
{
    return (uint16_t)(group * 0x5c + field);
}

/* Offset of a field of army record `army` from the start of the armies block. */
static inline uint16_t x2Army(int16_t army, uint16_t field)
{
    return (uint16_t)(army * 0x16 + field);
}

int16_t w2c_mayAttackCityBlock(int16_t city, const uint8_t *currentSide, const uint8_t *present,
                               const uint8_t *world, const uint8_t *ai);
void w2c_registerAssaultLeaderBlock(int16_t group, const int16_t *list, const uint8_t *armies, uint8_t *ai);
void w2c_pruneAssaultLeadersBlock(int16_t group, const uint8_t *currentSide, const uint8_t *armies, uint8_t *ai);
void w2c_cancelAssaultGroupBlock(int16_t index, uint8_t *ai);
void w2c_abandonOldestAssaultBlock(uint8_t *ai);
int16_t w2c_assaultTileDetourBlock(int16_t unused, int16_t *list, int16_t owner, int16_t radius,
                                   const uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                                   const uint8_t *flags, const uint8_t *limit, const uint8_t *currentSide,
                                   const uint8_t *armyCount, uint8_t *armies, uint8_t *leader);
int16_t w2c_assaultCityDetourBlock(int16_t group, int16_t *list, int16_t owner, int16_t radius,
                                   const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                                   const uint8_t *cities, const uint8_t *limit, const uint8_t *tiles,
                                   const uint8_t *classes, const uint8_t *flags, const uint8_t *currentSide,
                                   const uint8_t *armyCount, uint8_t *armies, uint8_t *leader);
int16_t w2c_attackFromRallyBlock(W2cRandom *r, int16_t group, int16_t *list, uint8_t *ai, const uint8_t *cities,
                                 const uint8_t *currentSide, const uint8_t *armyCount, uint8_t *armies,
                                 uint8_t *state, uint8_t *twoMarked);
int16_t w2c_gatherAssaultPartiesBlock(int16_t group, int16_t *list, uint8_t *ai, const uint8_t *cities,
                                      const uint8_t *scan, const uint8_t *pathReady, uint8_t **pathHandle,
                                      uint8_t **pathPointer, const uint8_t *tiles, const uint8_t *classes,
                                      const uint8_t *flags, const uint8_t *currentSide, const uint8_t *armyCount,
                                      uint8_t *armies, uint8_t *state, uint8_t *twoMarked);
int16_t w2c_runAssaultPartyBlock(int16_t group, W2cRandom *r, int16_t *stack, uint8_t *ai, const uint8_t *cities,
                                 const uint8_t *sides, const uint8_t *currentSide, const uint8_t *armyCount,
                                 uint8_t *armies, uint8_t *state, uint8_t *twoMarked, const uint8_t *scan,
                                 const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                                 const uint8_t *tiles, const uint8_t *classes, const uint8_t *flags);
void w2c_prepareComputerAssaultsBlock(W2cRandom *r, int16_t *stack, uint8_t *ai, const uint8_t *cities,
                                      const uint8_t *sides, const uint8_t *currentSide, const uint8_t *armyCount,
                                      uint8_t *armies, uint8_t *state, uint8_t *twoMarked, const uint8_t *scan,
                                      const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                                      const uint8_t *tiles, const uint8_t *classes, const uint8_t *flags);
#endif
