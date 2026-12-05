#ifndef WARLORDS2_CLASSIC_PILOT_T_H
#define WARLORDS2_CLASSIC_PILOT_T_H
#include <stdint.h>

#include "block_hooks.h"

/* Checker widening, 2026-12-05: functions the checker could judge once it carried the x87 emulator's code patches,
   loaded overlays behind INT 3Fh stubs and answered DOS and BIOS calls in original callees (tools/check_machine.py,
   tools/check_dos.py). Globals are passed as pointers to blocks with the original byte layout; original callees
   follow block_hooks.h. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments. */
W2C_CALLEE(void, w2c_claimNearbyRegionBlocks, (void));
W2C_CALLEE(int16_t, w2c_pickAssaultOpponentBlocks, (int16_t arg));
W2C_CALLEE(int16_t, w2c_avoidHumanConflictBlocks, (int16_t side));
W2C_CALLEE(void, w2c_cancelAssaultBlocks, (int16_t index, int16_t arg));

void w2c_aiDiplomacyPhase(const uint8_t *side, const uint8_t *sideTypes, const uint8_t *present,
                          const uint8_t *flag11c, const uint8_t *flag116, uint8_t *relations,
                          const uint8_t *cityBlock, const uint8_t *map, const uint8_t *classes, uint8_t *ai,
                          uint8_t *enemy, uint8_t *tally, const uint8_t *allowed);
#endif
