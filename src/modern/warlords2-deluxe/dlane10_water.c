#include "dlane10_setup.h"

#include <string.h>

enum { COLUMNS = 156, ROWS = 112, CELLS = COLUMNS * ROWS };

/* Follow one shoreline in both directions. The previous line permits
   at most one extra water tile. A full line leaves the limit unchanged. */
static void sweep(const uint8_t *tiles, const uint8_t *classes, uint8_t *mask,
                  int across, int step, int reverse, uint8_t flag)
{
    int lines = across ? ROWS : COLUMNS;
    int depth = across ? COLUMNS : ROWS;
    int limit = step > 0 ? depth : 0;
    int i, p;
    for (i = 0; i < lines; i++) {
        int line = reverse ? lines - i - 1 : i;
        for (p = step > 0 ? 0 : depth - 1; p >= 0 && p < depth; p += step) {
            int cell = across ? p * ROWS + line : line * ROWS + p;
            int mark = p - 10 * step;
            if (classes[tiles[2 * cell]] != 2 || p - step == limit) {
                limit = p;
                break;
            }
            if (mark >= 0 && mark < depth)
                mask[across ? line * COLUMNS + mark : mark * COLUMNS + line] |= flag;
        }
    }
}

void w2d_revealOuterWater(const int16_t *hidden, const uint8_t *tiles,
                          const uint8_t *classes, uint8_t *visible,
                          uint8_t **scratch, uint32_t *frame)
{
    if (*hidden == 0) return;
    int i, edge, count = 0;
    uint8_t *mask = w2c_blockAlloc(0x8000);
    *scratch = mask;
    *frame = mask ? 0xf0000000u : 0;
    if (!mask) return;
    memset(mask, 0, CELLS);
    for (i = 0; i < CELLS; i++)
        if (classes[tiles[2 * i]] == 2) count += 1;
    if (count >= 5000) {
        for (edge = 0; edge < 4; edge++) {
            int step = (edge & 1) ? -1 : 1;
            sweep(tiles, classes, mask, edge >= 2, step, 0, edge ? 4 : 1);
            sweep(tiles, classes, mask, edge >= 2, step, 1, edge ? 8 : 2);
            for (i = 0; i < CELLS; i++)
                mask[i] = (uint8_t)(edge ? (mask[i] & 1) || mask[i] == 12 : mask[i] == 3);
        }
        /* Visibility is column-major, unlike the temporary mask. */
        for (i = 0; i < CELLS; i++)
            if (mask[i % ROWS * COLUMNS + i / ROWS]) visible[i] = 0xff;
    }
    w2c_blockFree(mask);
}
