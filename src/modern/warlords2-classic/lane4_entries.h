#ifndef WARLORDS2_CLASSIC_LANE4_ENTRIES_H
#define WARLORDS2_CLASSIC_LANE4_ENTRIES_H

#include <stdint.h>

/* w2c_openInGameSidesDialog (in_game_lanes.h, 64d2:0000) can be asked for in the middle of a computer turn, where
 * the rules have no screen. The request waits here for the game screen to open the dialog; the dialog's own
 * routines are in ingame_sides_blocks.h. */
typedef struct {
    int pending;
    int16_t from_game; /* 0: asked for by a key during a computer turn */
} W2cSidesRequest;

const W2cSidesRequest *w2c_sidesRequest(void);
void w2c_sidesRequestDone(void);

#endif
