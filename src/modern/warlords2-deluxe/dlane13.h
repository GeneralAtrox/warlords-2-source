#ifndef WARLORDS2_DELUXE_DLANE13_H
#define WARLORDS2_DELUXE_DLANE13_H

#include <stdint.h>

#include "dlane13_calls.h"

/* Lane 13: block-form adapters that call the live Deluxe functions on the DOS 2.2.4 globals
   (research/check-specs-deluxe-lane13.tsv). The original callees are bound through dlane13_calls.c. */

static __inline int16_t l13_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l13_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* Offsets in the game-state segment 3ba8. */
enum { L13_LEVELS = 0xd0, L13_SIDE = 0x110, L13_HIDDEN = 0x124, L13_CENTRE_X = 0x17d, L13_CENTRE_Y = 0x17f,
       L13_CLASSES = 0x710, L13_CITY_COUNT = 0x157b, L13_CITIES = 0x157d, L13_CITY_SIZE = 65, L13_CITY_LIMIT = 100 };

/* dlane13_move.c */
void w2d_trySweep3Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move);
void w2d_generatePathBlocks(uint8_t *record, uint8_t *path, const uint8_t *frame, const uint8_t *tiles,
                            const uint8_t *state, const uint8_t *random_map);
void w2d_andTrackItBlocks(const uint8_t *record, const uint8_t *path, uint8_t *state);
int16_t w2d_checkStoreBlocks(uint8_t *frame, const uint8_t *record, uint8_t *path, int16_t full);
void w2d_setStorePathBlocks(int16_t distance, const uint8_t *record, const uint8_t *path, int16_t full,
                            uint8_t *frame);
int16_t w2d_generateCostingBlocks(const uint8_t *record, const uint8_t *path, int16_t points, uint8_t *costs,
                                  const uint8_t *frame);

/* dlane13_legal.c */
void w2d_resetLegalBlocks(const uint8_t *record, int16_t setup, uint8_t *frame, const uint8_t *state,
                          const uint8_t *tiles, const uint8_t *costs, uint8_t *legal, const uint8_t *random_map,
                          const uint8_t *autoplay);
void w2d_setLegalBlocks(const uint8_t *record, int16_t distance, uint8_t *frame, const uint8_t *state,
                        const uint8_t *tiles, const uint8_t *flags, const uint8_t *costs, uint8_t *legal,
                        const uint8_t *random_map, const uint8_t *autoplay);
void w2d_setTerrainBlocks(int16_t player, int16_t forced, uint8_t **handle, uint8_t *ready, const uint8_t *state,
                          const uint8_t *tiles, const uint8_t *flags, const uint8_t *costs,
                          const uint8_t *random_costs, uint8_t *terrain_player, uint8_t *random_map);
void w2d_scanThisArmyLocBlocks(int16_t radius, int16_t x, int16_t y, int16_t status, int16_t bonus, uint8_t *work,
                               uint8_t **handle, uint8_t *ready, const uint8_t *state, const uint8_t *tiles,
                               const uint8_t *flags, const uint8_t *costs, uint8_t *legal,
                               const uint8_t *random_map, const uint8_t *autoplay, uint8_t *scan_radius);

#endif
