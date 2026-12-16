#ifndef WARLORDS2_CLASSIC_SIDE_EXPLORATION_H
#define WARLORDS2_CLASSIC_SIDE_EXPLORATION_H

#include <stdint.h>

/* Whose map is shown (8611, WARLORD2.EXE 1.02). handle is ds:0x1270, the packed map of what every side has explored;
 * buffer, ds:0x126c, where it is locked; other_side, ds:0x2d28, is set while another side's map is shown. */

/* 8611:0dc7: Keeps what the current side has explored and shows what another side has. */
void w2c_switchActiveSideExploration(int16_t side, uint8_t **handle, uint8_t **buffer, uint8_t *seen,
    uint8_t *other_side);
/* 8611:0e59: Shows what the current side has explored again. */
void w2c_restoreActiveSideExploration(uint8_t *other_side);

#endif
