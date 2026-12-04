#ifndef WARLORDS2_CLASSIC_PILOT_K_H
#define WARLORDS2_CLASSIC_PILOT_K_H
#include <stdint.h>

/* Globals are passed as pointers to blocks with the original byte layout. */
uint16_t w2c_workspaceNeighbourMaskWaterOrEdge(int16_t x, int16_t y, const uint8_t *workspace);
uint16_t w2c_mapNeighbourMaskFlaggedOrClassOne(int16_t x, int16_t y, const uint8_t *workspace, const uint8_t *flags,
                                               const uint8_t *map, const uint8_t *classes);
void w2c_aiDebugLog(void);
void w2c_emptyFunction59bf0ccd(void);
#endif
