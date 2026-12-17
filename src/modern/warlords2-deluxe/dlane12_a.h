#ifndef WARLORDS2_DELUXE_DLANE12_A_H
#define WARLORDS2_DELUXE_DLANE12_A_H

#include <stdint.h>

#include "block_hooks.h"

/* Lane 12 group a: block-form adapters that call the live movement functions with the DOS 2.2.4
   globals (research/check-specs-deluxe-lane12a.tsv). Original callees bound through dlane12_a_calls.c. */

W2D_CALLEE(int16_t, w2d_l12_aDoScan, (uint8_t *move, int16_t pass));
W2D_CALLEE(int16_t, w2d_l12_aComputer, (void));
W2D_CALLEE(int16_t, w2d_l12_aOpen, (int16_t kind, uint8_t *name, uint16_t mode));
W2D_CALLEE(int16_t, w2d_l12_aReadLine, (int16_t handle, char *line, int16_t size));
W2D_CALLEE(void, w2d_l12_aClose, (int16_t handle));

void w2d_setMoveMemoryBlocks(uint8_t **handle, uint8_t *ready);
void w2d_trySweep2Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move);
int16_t w2d_testMovementBlocks(uint8_t *record, uint8_t *path, uint8_t **handle, uint8_t *ready, const uint8_t *state,
                               const uint8_t *tiles, const uint8_t *flags, const uint8_t *costs, uint8_t *legal,
                               const uint8_t *random_map);
void w2d_setupRandomMoveCostBlocks(uint8_t *costs, const uint8_t *directory, uint8_t *filename);

#endif
