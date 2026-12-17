#include <string.h>

#include "dlane22_d.h"
#include "map_display.h"

/* Adapter for Deluxe 2.2.4 baea:0530 onto the live w2d_invalidateMapDisplay (map_display.c). previous is the
   layers byte of the remembered display at ds:0x9fc3 (+0x295 = ds:0xa258), current that of the display being built
   at ds:0x9d26 (ds:0x9fbb); both are W2DMapDisplay's layers[0]. */

static void invalidate(uint8_t *layers)
{
    W2DMapDisplay display;

    memset(&display, 0, sizeof display);
    display.layers[0] = *layers;
    w2d_invalidateMapDisplay(&display);
    *layers = display.layers[0];
}

/* 2.2.4 baea:0530: both displays repaint every square on their next draw. */
void w2d_invalidateMapDisplaysBlocks(uint8_t *previous, uint8_t *current)
{
    invalidate(previous);
    invalidate(current);
}
