#ifndef WARLORDS2_DELUXE_PILOT_DB_H
#define WARLORDS2_DELUXE_PILOT_DB_H
#include <stdint.h>

/* Block-form versions of Deluxe 2.2.6 functions for tools/check_function.py (round 2, agent db), in the style
   of pilot_dx.h: each takes the original's own arguments and its globals as pointers to blocks with the
   original byte layout and calls the rebuilt function, which stays the behaviour reference. */

/* Palette cycles (cycles is the 481 bytes from ds:0x3662: eight 60-byte records, then the enabled byte). */
void w2d_xAddSingleColorCycleBlocks(uint8_t *cycles, int16_t color, int8_t delay, int16_t count,
                                    const uint8_t *sequence);
void w2d_xStopAllColorCycleBlocks(uint8_t *cycles);
void w2d_startMapColorCyclesBlocks(uint8_t *cycles, const uint8_t *rows, uint8_t *tracked);

/* Map display (display is the 669-byte buffer). */
void w2d_clearFogTilesBlocks(uint8_t *fog);
void w2d_skipUnchangedMapSquaresBlocks(uint8_t *current, const uint8_t *previous);
void w2d_constructTerrainDataBlocks(uint8_t *display, const uint8_t *hidden, const uint8_t *bounds,
                                    const uint8_t *roads, const uint8_t *tiles, uint8_t *fog,
                                    const uint8_t *flag_a, const uint8_t *flag_b);
void w2d_constructRouteDisplayDataBlocks(uint8_t *display, const uint8_t *bounds, const uint8_t *flag,
                                         const uint8_t *leader, const uint8_t *steps, const uint8_t *route,
                                         const uint8_t *pictures);

/* Movement, armies, production, computer plans. */
void w2d_setMoveDataBlocks(uint8_t *move, uint32_t path, const uint8_t *leader, const uint8_t *modes);
int16_t w2d_prepareNewArmyBlocks(uint8_t *armies, const uint8_t *side, uint8_t *army, int16_t *index,
                                 uint16_t offset);
uint8_t w2d_chooseGarrisonProductionBlocks(uint8_t *cities, int16_t city, int16_t mode, const uint8_t *side,
                                           const uint8_t *advantages, const uint8_t *traits);
void w2d_setComputerDifficultyBlocks(uint8_t *plan, int16_t level, uint32_t *seed);
void w2d_resetComputerPlanBlocks(uint8_t *plan, const uint8_t *state, int16_t side, uint32_t *seed);
void w2d_cancelAssaultPlanBlocks(uint8_t *plan, int16_t slot);

#endif
