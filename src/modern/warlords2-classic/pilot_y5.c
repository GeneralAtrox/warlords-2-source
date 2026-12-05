#include "pilot_y.h"

W2C_CALLEE(void, w2c_scrollMapDisplayBlocksy, (int16_t direction));

#define COLS 0x70 /* map width in tiles; the seen array has one byte per tile, 112 to a row, 156 rows */

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 8611:0d39 (FUN_8611_0d39): for each of the 156 x 112 map tiles, bit 5 of its seen byte takes the current side's
   bit (side word at 3c04:0x110) of the matching byte of the exploration buffer (handle ds:0x1270, locked into ds:0x126c). */
void w2c_loadSideExplorationBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *side, uint8_t *seen)
{
    *buffer = *handle;
    const uint8_t *p = *buffer;
    uint16_t mask = (uint16_t)(1u << (side[0] & 0xff));
    for (int si = 0; si < 0x9c; ++si)
        for (int cx = 0; cx < COLS; ++cx) {
            uint8_t bit = (mask & *p++) ? 1 : 0;
            seen[si * COLS + cx] = (uint8_t)((seen[si * COLS + cx] & 0xdf) | (bit << 5));
        }
}

/* 1.02 8611:0e68 (FUN_8611_0e68): ORs each tile's seen bit 5 into the current side's bit of the exploration buffer.
   When exactly one side is active (word 3c04:0x137 + 2i set) and human (word 3c04:0xd0 + 2i zero) and the current side
   is human, bit 7 of each seen byte first takes its bit 5. */
void w2c_saveSideExplorationBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *side, const uint8_t *active,
                                  const uint8_t *types, uint8_t *seen)
{
    int count = 0;
    for (int i = 0; i < 8; ++i)
        if (rd(active, (uint32_t)i * 2) != 0 && rd(types, (uint32_t)i * 2) == 0)
            ++count;
    int single = count == 1 && rd(types, (uint32_t)rd(side, 0) * 2) == 0;
    *buffer = *handle;
    uint8_t *p = *buffer;
    for (int di = 0; di < 0x9c; ++di)
        for (int si = 0; si < COLS; ++si) {
            uint8_t *s = &seen[di * COLS + si];
            if (single)
                *s = (uint8_t)((*s & 0x7f) | (((*s >> 5) & 1) << 7));
            *p++ |= (uint8_t)(((*s >> 5) & 1) << (side[0] & 0xff));
        }
}

/* 1.02 8611:0f6f (FUN_8611_0f6f): mask of the eight neighbours of tile (x, y) (offset words at ds:0x2eda / 0x2eea)
   that are off the map, or whose seen byte lacks bit 7 (word ds:0x3254 set) or bit 5 (clear). */
int16_t w2c_hiddenNeighbourMaskBlock(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *dx, const uint8_t *dy,
                                     const uint8_t *seen)
{
    int16_t mask = 0;
    int shift = rd(flag, 0) != 0 ? 7 : 5;
    for (int d = 0; d < 8; ++d) {
        int16_t cx = (int16_t)(x + (int16_t)rd(dx, (uint32_t)d * 2));
        int16_t di = (int16_t)(y + (int16_t)rd(dy, (uint32_t)d * 2));
        if (cx < 0 || di < 0 || cx >= COLS || di >= 0x9c)
            mask |= (int16_t)(1 << d);
        else if (!((seen[di * COLS + cx] >> shift) & 1))
            mask |= (int16_t)(1 << d);
    }
    return mask;
}

/* 1.02 8611:113b (FUN_8611_113b): clears the exploration buffer to 0 (hidden map, word 3c04:0x124) or 0xff, sets bit
   5 and clears bit 7 of every seen byte, fills the 9 x 9 cache at ds:0x5ed4 with 0xff, then for each side p marks bit p
   of the buffer over the 6 x 6 tiles around each of its cities (owner byte +0x15, x and y words at +0, +2). */
void w2c_initSeenBlock(uint8_t **handle, uint8_t **buffer, const uint8_t *hidden, uint8_t *seen, uint8_t *cache,
                       const uint8_t *cityCount, const uint8_t *cities)
{
    *buffer = *handle;
    uint8_t fill = rd(hidden, 0) != 0 ? 0 : 0xff;
    uint8_t *p = *buffer;
    for (int di = 0; di < 0x9c; ++di)
        for (int si = 0; si < COLS; ++si) {
            *p++ = fill;
            seen[di * COLS + si] |= 0x20;
            seen[di * COLS + si] &= 0x7f;
        }
    for (int i = 0; i < 81; ++i)
        cache[i] = 0xff;
    for (int16_t side = 0; side < 8; ++side)
        for (int16_t j = 0; j < (int16_t)rd(cityCount, 0); ++j) {
            const uint8_t *c = cities + (uint16_t)(j * 0x41);
            if ((int8_t)c[0x15] != side)
                continue;
            int16_t x = (int16_t)rd(c, 0), y = (int16_t)rd(c, 2);
            for (int16_t sx = (int16_t)(x - 2); sx <= x + 3; ++sx)
                for (int16_t sy = (int16_t)(y - 2); sy <= y + 3; ++sy)
                    (*buffer)[(uint16_t)(sy * COLS + sx)] |= (uint8_t)(1 << side);
        }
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
    if (rd(hidden, 0) == 0)
        return;
    wr(counter, 0, 0);
    int16_t x0 = x >= 0 ? x : (int16_t)rd(viewport, 2);
    int16_t y0 = y >= 0 ? y : (int16_t)rd(viewport, 0);
    int16_t x1 = x >= 0 ? (int16_t)(x + 1) : (int16_t)(rd(viewport, 6) + 1);
    int16_t y1 = y >= 0 ? (int16_t)(y + 1) : (int16_t)(rd(viewport, 4) + 1);
    int shift = rd(flag, 0) != 0 ? 7 : 5;
    for (int16_t si = x0; si < x1; ++si)
        for (int16_t di = y0; di < y1; ++di) {
            uint16_t at = (uint16_t)((si - (int16_t)rd(viewport, 2)) * 9 + (di - (int16_t)rd(viewport, 0)));
            if ((seen[di * COLS + si] >> shift) & 1) {
                cache[at] = 0xff;
            } else {
                int16_t mask = w2c_hiddenNeighbourMaskBlock(si, di, flag, dx, dy, seen);
                cache[at] = lookup[(uint16_t)mask];
                wr(counter, 0, (uint16_t)(rd(counter, 0) + 1));
            }
        }
}

/* 1.02 8611:1558 (FUN_8611_1558): with ds:0x3254 cleared for the duration, two passes over the map set bit 5 of every
   tile that lacks it and whose hidden-neighbour lookup byte (ds:0x2d56) is 0xff. */
void w2c_fillVisibilityGapsBlock(uint8_t *flag, const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy,
                                 uint8_t *seen)
{
    uint16_t saved = rd(flag, 0);
    wr(flag, 0, 0);
    for (int pass = 0; pass < 2; ++pass)
        for (int16_t si = 0; si < COLS; ++si)
            for (int16_t di = 0; di < 0x9c; ++di)
                if (!((seen[di * COLS + si] >> 5) & 1) &&
                    lookup[(uint16_t)w2c_hiddenNeighbourMaskBlock(si, di, flag, dx, dy, seen)] == 0xff)
                    seen[di * COLS + si] |= 0x20;
    wr(flag, 0, saved);
}

/* 1.02 8611:1972 (FUN_8611_1972): when the snapshot is valid (bit 0 of the byte at +0x544 of the view block), a view
   that has moved by at most one tile (words +0, +2 against the snapshot at +0x2a6) is scrolled in the snapshot
   (scrollMapDisplay, with mapScrollDirection from the view to the snapshot position); then each flagged snapshot tile record (8 bytes at +0x2a6
   +0x16, 9 to a row of 0x48) equal to the current record (+0x16) in all 8 bytes clears bit 0 of the current flag. */
void w2c_skipUnchangedMapSquaresBlock(uint8_t *view)
{
    if (!(view[0x544] & 1))
        return;
    if (rd(view, 0x2a6) != rd(view, 0) || rd(view, 0x2a8) != rd(view, 2)) {
        int16_t ax = (int16_t)(rd(view, 0x2a6) - rd(view, 0)), ay = (int16_t)(rd(view, 0x2a8) - rd(view, 2));
        if ((ax < 0 ? -ax : ax) > 1 || (ay < 0 ? -ay : ay) > 1)
            return;
        int16_t direction = w2c_mapScrollDirectionBlock((int16_t)rd(view, 0), (int16_t)rd(view, 2),
                                                        (int16_t)rd(view, 0x2a6), (int16_t)rd(view, 0x2a8));
        W2C_CALL(w2c_scrollMapDisplayBlocksy)(direction);
    }
    for (int cx = 0; cx < 9; ++cx)
        for (int si = 0; si < 9; ++si) {
            uint8_t *cur = view + 0x16 + cx * 0x48 + si * 8;
            const uint8_t *old = view + 0x2a6 + 0x16 + cx * 0x48 + si * 8;
            if (!(old[0] & 1))
                continue;
            int same = 1;
            for (int k = 0; k < 8; ++k)
                if (cur[k] != old[k])
                    same = 0;
            if (same)
                cur[0] &= 0xfe;
        }
}
