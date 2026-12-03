#ifndef WARLORDS2_DELUXE_PALETTE_CYCLE_H
#define WARLORDS2_DELUXE_PALETTE_CYCLE_H

#include "map_pictures.h"

typedef struct {
    uint8_t active, frame, count;
    int8_t delay;
    int16_t first, length;
    uint32_t last_tick;
    uint8_t sequence[16][3];
} W2DColorCycle;

typedef struct {
    W2DColorCycle slots[8];
    uint8_t enabled;
    int16_t map_first[3];
} W2DPaletteCycles;

void w2d_xAddGroupColorCycle(W2DPaletteCycles *cycles, int16_t first, int16_t length, int8_t delay);
void w2d_xAddSingleColorCycle(W2DPaletteCycles *cycles, int16_t color, int8_t delay,
                              int16_t count, const uint8_t *sequence);
void w2d_xStopColorCycle(W2DPaletteCycles *cycles, int16_t first);
void w2d_xStopAllColorCycle(W2DPaletteCycles *cycles);
int w2d_xUpdateColorCycle(W2DPaletteCycles *cycles, W2DDisplayPalette *palette, uint32_t bios_ticks);
void w2d_startMapColorCycles(W2DPaletteCycles *cycles, const int16_t rows[3][3]);
void w2d_stopMapColorCycles(W2DPaletteCycles *cycles);
int w2d_loadMapColorCycles(W2DPaletteCycles *cycles, W2DDisplayPalette *palette,
                           const char *install, const char *scenario, const char *terrain);

#endif
