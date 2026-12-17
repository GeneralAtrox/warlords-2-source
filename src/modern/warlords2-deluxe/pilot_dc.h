#ifndef WARLORDS2_DELUXE_PILOT_DC_H
#define WARLORDS2_DELUXE_PILOT_DC_H
#include <stdint.h>

/* Block-form versions of Deluxe functions for tools/check_function.py (Deluxe editions: tools/check_editions.py),
   in the style of pilot_dy.h. Each takes the original's own arguments and globals as blocks with the original byte
   layout and calls the rebuilt function, which stays the behaviour reference. state is the game-state segment
   (4a4b), tiles the tile map (3c64:0), armies the 22-byte army records (3c64:0x8880), plan the computer plan the
   far pointer ds:0xbac holds. */

void w2d_xAddGroupColorCycleBlocks(uint8_t *cycles, int16_t first, int16_t length, int8_t delay);
void w2d_updateComputerCityPosturesBlocks(const uint8_t *state, uint8_t *plan, uint8_t *postures);
void w2d_markFlyerProductionBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *attributes,
                                   uint8_t *plan);
int16_t w2d_findUnassignedNeutralCityBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *plan,
                                            const uint8_t *routes, int16_t city, const uint8_t *en_route);
uint32_t w2d_collectArmiesAtBlocks(const uint8_t *state, const uint8_t *armies, int16_t x, int16_t y,
                                   int16_t *count, uint8_t *occupants);
uint32_t w2d_collectArmiesAtSegBlocks(const uint8_t *state, const uint8_t *armies, int16_t x, int16_t y,
                                      int16_t *count, uint8_t *occupants, uint16_t segment);
int w2d_nextArmyMissionGroupBlocks(const uint8_t *state, const uint8_t *armies);
uint32_t w2d_findNextStandingArmyBlocks(const uint8_t *state, const uint8_t *armies, uint8_t *cursor,
                                        uint16_t segment);
uint8_t w2d_findOpenCitySquareBlocks(const uint8_t *state, const uint8_t *armies, uint8_t *occupants,
                                     int16_t city, int16_t *x, int16_t *y, uint16_t segment);
void w2d_buildArmyRoutePreviewBlocks(int16_t x, int16_t y, const uint8_t *directions, uint8_t *end,
                                     uint8_t *points, uint8_t *length, uint8_t *index);
int16_t w2d_countHeroFlightItemsBlocks(const uint8_t *state, int16_t offset, int16_t segment, uint8_t *count,
                                       uint8_t *list, uint8_t *names, uint16_t army_segment);
void w2d_finishArmyMoveTileBlocks(const uint8_t *frame, uint8_t *tiles, uint8_t *armies, const uint8_t *state,
                                  const uint8_t *selected, const uint8_t *group, const uint8_t *attributes,
                                  uint8_t *water_change, int16_t status, int16_t bonus);
void w2d_rememberMapDisplayBlocks(const uint8_t *current, uint8_t *previous);
void w2d_constructArmyDisplayDataBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *armies,
                                        const uint8_t *selected, uint8_t *display);
uint8_t w2d_runFightBlocks(const uint8_t *state, uint8_t *seed, uint8_t *unopposed, uint8_t *casualties,
                           uint8_t *log, const uint8_t *attacker_side, const uint8_t *defender_side,
                           const uint8_t *att_types, uint8_t *att_hits, const uint8_t *att_strength,
                           uint8_t *att_alive, const uint8_t *att_count, uint8_t *def_hits,
                           const uint8_t *def_strength, uint8_t *def_alive, const uint8_t *def_count);

#endif
