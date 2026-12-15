#include "pilot_y.h"
#include "image_bridge_g3.h"
#include "map_display.h"
#include <string.h>

W2C_CALLEE(void, w2c_scrollMapDisplayBlocksy, (int16_t direction));

#define COLS 0x70 /* map width in tiles; the seen array has one byte per tile, 112 to a row, 156 rows */

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 8611:0d39 (FUN_8611_0d39): for each of the 156 x 112 map tiles, bit 5 of its seen byte takes the current side's
   bit (side word at 3c04:0x110) of the matching byte of the exploration buffer (handle ds:0x1270, locked into ds:0x126c). */
void w2c_loadSideExplorationBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *side, uint8_t *seen)
{
    W2cBridge *b = w2c_bridgeReset();
    *buffer = *handle;
    w2c_g3NewWorld(b, *buffer, seen, NULL);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_loadSideExploration(&b->turn);
}

/* 1.02 8611:0e68 (FUN_8611_0e68): ORs each tile's seen bit 5 into the current side's bit of the exploration buffer.
   When exactly one side is active (word 3c04:0x137 + 2i set) and human (word 3c04:0xd0 + 2i zero) and the current side
   is human, bit 7 of each seen byte first takes its bit 5. */
void w2c_saveSideExplorationBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *side, const uint8_t *active,
                                  const uint8_t *types, uint8_t *seen)
{
    W2cBridge *b = w2c_bridgeReset();
    *buffer = *handle;
    w2c_g3NewWorld(b, *buffer, seen, NULL);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeWords8(b->turn.active, active);
    w2c_bridgeWords8(b->turn.levels, types);
    w2c_saveSideExploration(&b->turn);
}

/* 1.02 8611:0f6f (FUN_8611_0f6f): mask of the eight neighbours of tile (x, y) (offset words at ds:0x2eda / 0x2eea)
   that are off the map, or whose seen byte lacks bit 7 (word ds:0x3254 set) or bit 5 (clear). */
int16_t w2c_hiddenNeighbourMaskBlock(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *dx, const uint8_t *dy,
                                     const uint8_t *seen)
{
    W2cPoint tile;
    tile.x = x;
    tile.y = y;
    (void)dx; /* the live function holds the direction tables the original keeps at ds:0x2eda and ds:0x2eea */
    (void)dy;
    return w2c_hiddenNeighbourMask(seen, tile, rd(flag, 0) != 0);
}

/* 1.02 8611:113b (FUN_8611_113b): clears the exploration buffer to 0 (hidden map, word 3c04:0x124) or 0xff, sets bit
   5 and clears bit 7 of every seen byte, fills the 9 x 9 cache at ds:0x5ed4 with 0xff, then for each side p marks bit p
   of the buffer over the 6 x 6 tiles around each of its cities (owner byte +0x15, x and y words at +0, +2). */
void w2c_initSeenBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *hidden, uint8_t *seen, uint8_t *cache,
                       const uint8_t *cityCount, const uint8_t *cities)
{
    static W2cStartup start;
    W2cBridge *b = w2c_bridgeReset();
    W2cNewWorld *world;
    *buffer = *handle;
    world = w2c_g3NewWorld(b, *buffer, seen, NULL);
    w2c_g3CitiesInN(b, cities, 10); /* the block holds ten records */
    b->rules.city_count = w2c_bridgeWord(cityCount, 0);
    b->rules.hidden_map = w2c_bridgeWord(hidden, 0);
    start.turn = &b->turn;
    start.cities = b->cities;
    w2c_initSeen(&start, world);
    memcpy(cache, world->viewport_dirty, sizeof(world->viewport_dirty));
}

/* 1.02 8611:1298 (FUN_8611_1298): with the hidden map on (word 3c04:0x124), looks at the tiles within 1 of (x, y)
   (within 2 when the scan word ds:0x5dfc is 2 or the tile is a city, class 10): if one on the map has bit 5 clear all
   of them get bit 5 set and 1 is returned, else 0. The first argument is unused. */
int16_t w2c_revealComputerSearchStepBlock(int16_t unused, int16_t x, int16_t y, const uint8_t *hidden,
                                          const uint8_t *tiles, const uint8_t *classes, const uint8_t *scan,
                                          uint8_t *seen)
{
    (void)unused;
    if (rd(hidden, 0) == 0)
        return 0;
    int16_t kind = classes[tiles[(uint16_t)(y * 0xe0 + x * 2)]];
    int16_t r = (rd(scan, 0) == 2 || kind == 10) ? 2 : 1;
    int unmarked = 0;
    for (int16_t dx = (int16_t)(x - r); dx <= x + r; ++dx)
        for (int16_t cx = (int16_t)(y - r); cx <= y + r; ++cx)
            if (dx >= 0 && dx < COLS && cx >= 0 && cx < 0x9c && !((seen[cx * COLS + dx] >> 5) & 1))
                unmarked = 1;
    if (!unmarked)
        return 0;
    for (int16_t dx = (int16_t)(x - r); dx <= x + r; ++dx)
        for (int16_t cx = (int16_t)(y - r); cx <= y + r; ++cx)
            if (dx >= 0 && dx < COLS && cx >= 0 && cx < 0x9c)
                seen[cx * COLS + dx] |= 0x20;
    return 1;
}

/* 1.02 8611:13c8 (FUN_8611_13c8): refreshes the 9 x 9 tile cache (ds:0x5ed4) for the viewport (words 3c04:0x175,
   0x177 top-left y and x; 0x179, 0x17b bottom-right y and x) or for the single tile (x, y) when both are not
   negative: 0xff for a tile whose bit 7 (word ds:0x3254 set) or bit 5 is set, else the lookup byte (ds:0x2d56)
   of its hidden-neighbour mask; ds:0x5ed2 counts the lookups. Does nothing without the hidden map. */
void w2c_updateFogTilesBlock(int16_t x, int16_t y, const uint8_t *hidden, const uint8_t *viewport,
                             const uint8_t *flag, uint8_t *counter, uint8_t *cache, const uint8_t *seen,
                             const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy)
{
    W2cMapView view;
    (void)lookup; /* the live code holds the fog sprite table and direction tables the original keeps in ds */
    (void)dx;
    (void)dy;
    memset(&view, 0, sizeof(view));
    view.low.y = w2c_bridgeWord(viewport, 0);
    view.low.x = w2c_bridgeWord(viewport, 2);
    view.high.y = w2c_bridgeWord(viewport, 4);
    view.high.x = w2c_bridgeWord(viewport, 6);
    view.overlay = seen;
    view.hidden = w2c_bridgeWord(hidden, 0);
    view.previous_view = w2c_bridgeWord(flag, 0);
    view.hidden_count = w2c_bridgeWord(counter, 0);
    memcpy(view.fog, cache, sizeof(view.fog));
    w2c_updateFogTiles(&view, x, y);
    memcpy(cache, view.fog, sizeof(view.fog));
    w2c_bridgePut(counter, 0, view.hidden_count);
}

/* 1.02 8611:1558 (FUN_8611_1558): with ds:0x3254 cleared for the duration, two passes over the map set bit 5 of every
   tile that lacks it and whose hidden-neighbour lookup byte (ds:0x2d56) is 0xff. */
void w2c_fillVisibilityGapsBlock(uint8_t *flag, const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy,
                                 uint8_t *seen)
{
    (void)flag; /* the original clears it for the passes and restores it */
    (void)lookup; /* the live code holds the lookup table and direction tables the original keeps in ds */
    (void)dx;
    (void)dy;
    w2c_fillVisibilityGaps(seen);
}

/* 1.02 8611:1972 (FUN_8611_1972): when the snapshot is valid (bit 0 of the byte at +0x544 of the view block), a view
   that has moved by at most one tile (words +0, +2 against the snapshot at +0x2a6) is scrolled in the snapshot
   (scrollMapDisplay, with mapScrollDirection from the view to the snapshot position); then each flagged snapshot tile record (8 bytes at +0x2a6
   +0x16, 9 to a row of 0x48) equal to the current record (+0x16) in all 8 bytes clears bit 0 of the current flag. */
void w2c_skipUnchangedMapSquaresBlock(uint8_t *view)
{
    static const W2cMapPainter painter; /* the pixel scroll is the original callee's; its painter is not used here */
    W2cMapDisplay current, previous;
    memcpy(&current, view, sizeof(current));
    memcpy(&previous, view + sizeof(current), sizeof(previous));
    w2c_skipUnchangedMapSquares(&current, &previous, &painter);
    memcpy(view, &current, sizeof(current));
    memcpy(view + sizeof(current), &previous, sizeof(previous));
}
