#ifndef WARLORDS2_CLASSIC_PILOT_H_H
#define WARLORDS2_CLASSIC_PILOT_H_H

#include <stdint.h>

/* Leaf functions rebuilt in pilot round 10 (agent h). Blocks are byte arrays with the original layout. */
int16_t w2c_mapWorkspaceNeighbourIsTile7(int16_t x, int16_t y, const uint8_t *workspace);
void w2c_markStackArmyPointers(const uint8_t *sides, const uint8_t *armies, uint8_t *state, uint8_t *two_marked,
                               uint16_t army_segment);
void w2c_sortArmyPointersByRankBlock(int16_t count, uint8_t *list, int16_t prefer_marked, const uint8_t *state,
                                     const uint8_t *two_marked, const uint8_t *armies, const uint8_t *type_table);
void w2c_sortStackArmyListByRankBlock(int16_t count, int16_t preferMarked, uint8_t *state, const uint8_t *twoMarked,
                                      const uint8_t *armies, const uint8_t *typeTable);
void w2c_sortCurrentStackByRankBlock(const uint8_t *twoMarked, uint8_t *state, const uint8_t *armies,
                                     const uint8_t *typeTable);
void w2c_sortPresentSidesByRating(uint8_t *count, uint8_t *sides, uint8_t *slots, const uint8_t *present,
                                  const uint8_t *rating);

#endif
