#ifndef WARLORDS2_CLASSIC_PILOT_R_H
#define WARLORDS2_CLASSIC_PILOT_R_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Round 3, agent r. Globals are passed as pointers to blocks with the original byte layout; memory handles and
   original callees follow block_hooks.h. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments. */
W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));
W2C_CALLEE(void, w2c_pathInitBlocks, (void));
W2C_CALLEE(uint32_t, w2c_autoUiBeingAttackedBlocks, (int16_t x, int16_t y, int16_t flag));
W2C_CALLEE(int16_t, w2c_cityAtTileBlocks, (int16_t x, int16_t y));
W2C_CALLEE(void, w2c_countCitiesOwnedBlocks, (void));
W2C_CALLEE(int16_t, w2c_gameTurnNumberBlocks, (void));
W2C_CALLEE(void, w2c_assaultConquestBlocks, (int16_t city, int16_t flag));
W2C_CALLEE(void, w2c_checkQuestBlocks, (int16_t kind, int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_selectArmyGroupBlocks, (uint8_t *army));
W2C_CALLEE(int16_t, w2c_marchComputerStackBlocks, (int16_t x, int16_t y, int16_t flag));
W2C_CALLEE(void, w2c_listCarriedItemsBlocks, (int16_t mode, int16_t a, int16_t b, uint8_t *army));

/* A function that runs original callees is compared with the memory outside its blocks too, and the original's first
   dice call patches the x87 emulator stubs in code memory, which the native dice does not. So in the compare library
   such a function rolls through the original dice (7ecb:02bf, on the same random state block); a game build rolls
   with w2c_dice. */
#ifdef W2C_COMPARE
#define W2C_ROLL(r, count, faces, adjustment) (W2C_CALL(w2c_diceBlocks)(count, faces, adjustment))
#else
#define W2C_ROLL(r, count, faces, adjustment) w2c_dice(r, count, faces, adjustment)
#endif

void w2c_sortCurrentStackByRank(const uint8_t *twoMarked, uint8_t *state, const uint8_t *armies,
                                const uint8_t *typeTable);
int16_t w2c_recordBufferLastByte(uint8_t **handle, uint8_t **pointer);
void w2c_lockPathBuffer(const uint8_t *ready, uint8_t **handle, uint8_t **pointer);
int16_t w2c_advisorSimulateWins(int16_t x, int16_t y, const uint8_t *vectorWord);
void w2c_setArmyTargetAndMarch(int16_t army, int16_t x, int16_t y, uint8_t *armies, uint8_t **leader);
void w2c_questCheckAfterCityAssault(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *currentSide,
                                    const uint8_t *sideQuests, const uint8_t *listCount, const uint8_t *list,
                                    uint16_t armiesSegment, uint8_t *scenario);
void w2c_grantCapitalUnitType(W2cRandom *r, const uint8_t *sides, uint8_t *cities, const uint8_t *typeFlags,
                              uint8_t **typeHandle, uint8_t **typePointer);
int16_t w2c_heroOfferCheck(W2cRandom *r, const uint8_t *blocked, const uint8_t *currentSide,
                           const uint8_t *armyCount, const uint8_t *sides, const uint8_t *armies,
                           const uint8_t *cityCount, const uint8_t *cities, const uint8_t *cityCounts,
                           uint8_t *roll, uint8_t *out, const uint8_t *sideTypes, const uint8_t *humanOverride,
                           const uint8_t *kinds);
void w2c_redistributeCarriedItems(const uint8_t *list, const uint8_t *armies, const uint8_t *itemCount,
                                  const uint8_t *itemIds, uint8_t *items, uint8_t *scenario);
void w2c_pickRandomMapSpot(W2cRandom *r, int16_t tile, uint8_t *outX, uint8_t *outY, const uint8_t *workspace,
                           uint8_t *corner);
void w2c_randomMapCityEconomy(W2cRandom *r, uint8_t *workspace, const uint8_t *options, uint8_t *cities,
                              int16_t city, int16_t value);
#endif
