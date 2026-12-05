#ifndef WARLORDS2_CLASSIC_PILOT_X1_H
#define WARLORDS2_CLASSIC_PILOT_X1_H
#include <stdint.h>

#include "block_hooks.h"

/* Round 5, agent x, sub-agent x1. Globals are passed as pointers to blocks with the original byte layout. A far
   pointer stored inside a block (the move record's path pointer at +0xc) is given as its own argument. */

W2C_CALLEE(void, w2c_listCarriedItemsBlocks, (int16_t mode, int16_t a, int16_t b, uint8_t *army));

void w2c_setMoveDataBlock(uint8_t *move, uint32_t path, const uint8_t *army, const uint8_t *modeWords);
int16_t w2c_terrainCostBlock(const uint8_t *move, int16_t x, int16_t y, int16_t seaBonus, int16_t *stop,
                             const uint8_t *table);
int16_t w2c_generateCostingBlock(const uint8_t *move, int16_t budget, uint8_t *costs, const uint8_t *path,
                                 uint8_t **costHandle, uint8_t **costPointer, uint8_t **mapHandle,
                                 uint8_t **mapPointer);
uint32_t w2c_armiesAtTileBlock(int16_t x, int16_t y, int16_t *outCount, uint8_t *list, const uint8_t *armyCount,
                               const uint8_t *armies, const uint8_t *typeTable, uint16_t armySegment);
int16_t w2c_freeArmyGroupIdBlock(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies);
void w2c_projectRouteBlock(int16_t x, int16_t y, const uint8_t *path, const uint8_t *dirs, uint8_t *count,
                           uint8_t *route);
int16_t w2c_heroFlightItemsBlock(uint8_t *hero, const uint8_t *itemCount, const uint8_t *itemIds,
                                 const uint8_t *items);
void w2c_enterLandBattleBlock(int16_t x, int16_t y, int16_t viewX, int16_t viewY, const uint8_t *groupFlag,
                              const uint8_t *loss, const uint8_t *modeWord, uint8_t *moves,
                              const uint8_t *capTable, const uint8_t *tileKinds, const uint8_t *map,
                              uint8_t *view, uint8_t *leader, uint8_t *m0, uint8_t *m1, uint8_t *m2, uint8_t *m3,
                              uint8_t *m4, uint8_t *m5, uint8_t *m6, uint8_t *m7, const uint8_t *itemCount,
                              const uint8_t *itemIds, const uint8_t *items);
#endif
