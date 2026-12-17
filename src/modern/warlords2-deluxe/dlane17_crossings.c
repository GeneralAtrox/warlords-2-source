#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"

static int canReach(int x, int y)
{
    return W2D_CALL(w2d_l17_roadTerrain)((int16_t)x, (int16_t)y);
}

void w2d_rmCreateBridges(int16_t *work, uint8_t *tiles, uint8_t *flags, uint8_t *ws,
    const int16_t *count, const uint8_t *cities, uint32_t *seed)
{
    int16_t n = 0;
    for (int y = 1; y < 154; ++y) {
        for (int x = 1; x < 110; ++x) {
            int tile = (y * RM_WIDTH + x) * 2;
            /* Both tests at 085b and 088c require the horizontal 0x26 tile.
               Other pairs recognized by the initial scan never enter the list. */
            if (tiles[tile] != 0x26 || (tiles[tile + 2] != 0x28 && tiles[tile + 2] != 0x18))
                continue;
            if (!(canReach(x - 1, y) && canReach(x + 2, y)) &&
                !(canReach(x, y - 1) && canReach(x, y + 2)))
                continue;
            if (n < 50) {
                work[n] = (int16_t)x;
                work[50 + n] = (int16_t)y;
                work[100 + n] = 1;
                ++n;
            }
        }
    }
    while (n) {
        int i = w2d_rmChooseBridge(work, n, count, cities, seed);
        int pos;
        if (i == -1)
            break;
        work[150 + i] = 1;
        pos = work[50 + i] * RM_WIDTH + work[i];
        tiles[pos * 2] = 0x85;
        tiles[pos * 2 + 2] = 0x86;
        ws[RM_TILES + pos] = ws[RM_TILES + pos + 1] = RM_INSIDE;
        flags[pos + 2] = (uint8_t)((flags[pos + 2] & 0xe0) | 1);
        flags[pos - 1] = (uint8_t)((flags[pos - 1] & 0xe0) | 1);
    }
}

static void resetCrossing(int16_t *work, int i)
{
    work[i] = work[50 + i] = work[100 + i] = -1;
    work[200 + i] = work[250 + i] = -1;
}

void w2d_rmPrepareCrossings(int16_t *work, uint8_t *tiles, uint8_t *flags, uint8_t *ws,
    const int16_t *count, const uint8_t *cities, uint32_t *seed)
{
    for (int i = 50; i-- > 0;) {
        resetCrossing(work, i);
        work[150 + i] = 0;
    }
    w2d_rmCreateBridges(work, tiles, flags, ws, count, cities, seed);
    for (int i = 50; i-- > 0;)
        if (!work[150 + i])
            resetCrossing(work, i);
    W2D_CALL(w2d_l17_ports)((const uint8_t *)work);
}

static int openWater(uint8_t *ws, int x, int y, int tile)
{
    int dx = 0, dy = 0;
    switch (tile) {
    case 32: case 35: dx = -1; break;
    case 33: dy = -1; break;
    case 34: case 37: dx = 1; break;
    case 36: dy = 1; break;
    default: return 0;
    }
    for (int i = 3; i > 0; --i) {
        int tx = x + dx * i, ty = y + dy * i;
        if (tx >= 0 && ty >= 0 && tx < RM_WIDTH && ty < RM_HEIGHT && *rmTile(ws, tx, ty) != RM_WATER)
            return 0;
    }
    return 1;
}

void w2d_rmCreatePorts(int16_t *work, uint8_t *tiles, uint8_t *ws,
    const int16_t *count, const uint8_t *cities, uint32_t *seed)
{
    for (int16_t y = 1; y < 154; ++y) {
        for (int16_t x = 1; x < 110; ++x) {
            if (w2d_scenarioDice(seed, 1, 2, -1))
                continue;
            if (!openWater(ws, x, y, tiles[2 * (y * RM_WIDTH + x)]))
                continue;
            if (W2D_CALL(w2d_l17_nearestCrossing)((const uint8_t *)work, x, y) < 15)
                continue;
            for (int i = 0; i < 50; ++i) {
                if (work[i] == -1) {
                    work[i] = x;
                    work[i + 50] = y;
                    break;
                }
            }
        }
    }
    work[200] = -1;
    for (int n = 0; ; ++n) {
        int i = w2d_rmChoosePort(work, count, cities, seed);
        if (i == -1 || n >= 10)
            break;
        work[150 + i] = 1;
        tiles[2 * (work[50 + i] * RM_WIDTH + work[i]) + 1] |= 0x80;
    }
}
