#ifndef WARLORDS2_CLASSIC_OPENING_H
#define WARLORDS2_CLASSIC_OPENING_H

#include "w2_screen.h"

/* Classic's opening, the separate START.EXE that WAR2.BAT runs before the
 * game: the SSG logo, the warrior and dragon, the falling title, sparkles
 * and the credits, timed in the original's 18.2 Hz BIOS ticks. Space, Enter
 * or Esc skips the whole opening, as in the original. See docs/OPENING.md. */

typedef enum {
    W2C_OPENING_FINISHED = 0,
    W2C_OPENING_SKIPPED = 1,
    W2C_OPENING_CLOSED = 2,     /* The window was closed. */
    W2C_OPENING_MISSING = 3     /* A START file could not be read. */
} W2cOpeningResult;

typedef struct {
    /* Called at the end of each stage with its number (1 = logo shown,
     * 2 = logo cleared, 3 = picture shown, 4 = title landed, 5 = sparkles
     * done, 6 = credits done, 7 = black; 10 to 16 = each credit page shown, just
     * before it is cleared). May be NULL. */
    void (*stage)(void *context, int stage, double ms);
    void *context;
} W2cOpeningHooks;

W2cOpeningResult w2c_playOpening(W2Screen *screen, const char *install, const W2cOpeningHooks *hooks);

#endif
