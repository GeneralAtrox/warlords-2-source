#include <string.h>

#include "block_hooks.h"
#include "dlane25_d.h"

/* The hidden-map visibility bank (Deluxe 2.2.4 bb3d:135f, bb3d:1447, bb3d:14c3, bb3d:1710). */

enum { ROAD_SEEN = 0x20, ROAD_SECOND = 0x80, BANK_BYTES = 0x8000 };

/* 2.2.4 bb3d:135f "initHidden": makes the bank when there is none, takes the manager's page frame, and clears
   the bank (or reports that there is no memory). */
void w2d_initHidden(uint8_t **hidden, uint32_t *frame, const uint32_t *manager)
{
    if (!*hidden)
        *hidden = w2c_blockAlloc(BANK_BYTES);
    *frame = *manager;
    if (!*frame) {
        W2D_CALL(w2d_l25_d_print)(L25D_DATA(0x339a));
        W2D_CALL(w2d_l25_d_clearEvents)();
        return;
    }
    memset(*hidden, 0, (size_t)L25D_MAP_WIDTH * L25D_MAP_HEIGHT);
}

/* 2.2.4 bb3d:1447: keeps the shown view, then shows what `side` has seen (its bit of the bank as road bit 5). */
void w2d_showSideView(int16_t side, uint8_t *roads, const uint8_t *hidden, uint8_t *shown)
{
    W2D_CALL(w2d_l25_d_storeView)();
    const uint16_t bit = (uint16_t)(1u << ((uint8_t)side & 31));
    for (unsigned i = 0; i < (unsigned)L25D_MAP_WIDTH * L25D_MAP_HEIGHT; ++i)
        roads[i] = (uint8_t)((roads[i] & ~ROAD_SEEN) | (hidden[i] & bit ? ROAD_SEEN : 0));
    *shown = 1;
}

/* 2.2.4 bb3d:14c3: shows the side to move's own view again. */
void w2d_restoreCurrentView(uint8_t *shown)
{
    W2D_CALL(w2d_l25_d_loadView)();
    *shown = 0;
}

/* 2.2.4 bb3d:1710: bit d set for each neighbour d (clockwise from north) the shown side has not seen; a neighbour
   off the map gives edge << d. ds:0x2f6e or ds:0x00ae selects the second view (road bit 7). */
uint16_t w2d_hiddenNeighborMaskEdge(int16_t x, int16_t y, int16_t edge, const uint8_t *roads,
    const uint8_t *flag_a, const uint8_t *flag_b)
{
    static const int16_t dx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    static const int16_t dy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    const uint8_t seen = *flag_a || *flag_b ? ROAD_SECOND : ROAD_SEEN;
    uint16_t mask = 0;
    for (int16_t d = 0; d < 8; ++d) {
        const int16_t nx = (int16_t)(x + dx[d]), ny = (int16_t)(y + dy[d]);
        if (nx < 0 || ny < 0 || nx >= L25D_MAP_WIDTH || ny >= L25D_MAP_HEIGHT)
            mask |= (uint16_t)((uint16_t)edge << d);
        else if (!(roads[ny * L25D_MAP_WIDTH + nx] & seen))
            mask |= (uint16_t)(1u << d);
    }
    return mask;
}
