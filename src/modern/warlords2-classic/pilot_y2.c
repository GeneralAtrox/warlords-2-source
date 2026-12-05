#include "pilot_y.h"
#include "path_cache.h"
#include "pilot_a.h"

#define ROW 0xe0u  /* map tile row: 112 words */
#define COL 0x9cu  /* terrain and weight columns: 156 per x */

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }
static uint8_t tileClass(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y, int adjust)
{
    return classes[tiles[(uint16_t)(y * (int16_t)ROW + x * 2 + adjust)]];
}

/* 1.02 1555:109d (FUN_1555_109d): 1 when the tile (x, y) touches a city tile on its left or above (moving x or y
   back onto the city's corner) and then a walk along the direction list at ds:0x1f8 (words, ended by -1) reaches
   a tile of class 1, 2 or 3 (water); 0 when a step is refused. */
int16_t w2c_inPortCityBlock(int16_t x, int16_t y, const uint8_t *tiles, const uint8_t *classes,
                            const uint8_t *portDirs)
{
    int16_t result = 0;
    int16_t rowBase = (int16_t)(y * (int16_t)ROW);
    if (classes[tiles[(uint16_t)(rowBase + x * 2 - 2)]] == 10)
        --x;
    if (classes[tiles[(uint16_t)(rowBase + x * 2 - (int16_t)ROW)]] == 10)
        --y;
    W2cPoint pos = {x, y};
    for (int si = 0; rd(portDirs, (uint32_t)si * 2) != 0xffff && result == 0; ++si) {
        if (!w2c_lordsCurmv0(&pos, (uint8_t)rd(portDirs, (uint32_t)si * 2)))
            return 0;
        uint8_t kind = tileClass(tiles, classes, pos.x, pos.y, 0);
        if (kind == 1 || kind == 2 || kind == 3)
            result = 1;
    }
    return result;
}

/* 1.02 1555:0bde (path_mark_cities): marks the four tiles of the city at move `to` (entering nonzero: found by
   scanning the cities from the last, remembered in ds:0x3f6a) or the remembered city (entering zero) in the terrain
   block: fill byte ds:0x1288, then 0x18 when the tile is a port, 0 for a city of another side (leaving) and 0x80
   on all. ds:0x1de takes `entering`. cities are the block at 2c04:157d (0x41 bytes each, x and y words first). */
void w2c_resetLegalBlock(const uint8_t *move, int16_t entering, uint8_t *flag1de, uint8_t *marked, uint8_t *terrain,
                         const uint8_t *tiles, const uint8_t *classes, const uint8_t *cityCount,
                         const uint8_t *cities, const uint8_t *side, const uint8_t *fill, const uint8_t *dx,
                         const uint8_t *dy, const uint8_t *portDirs)
{
    if (rd(flag1de, 0) == 0 && entering == 0)
        return;
    if (entering != 0) {
        wr(marked, 0, 0xffff);
        if (tileClass(tiles, classes, (int16_t)rd(move, 4), (int16_t)rd(move, 6), 0) == 10) {
            int16_t cx = (int16_t)rd(cityCount, 0);
            for (uint16_t si = (uint16_t)(cx * 0x41); cx-- > 0;) {
                si = (uint16_t)(si - 0x41);
                int16_t cityX = (int16_t)rd(cities, si), cityY = (int16_t)rd(cities, (uint16_t)(si + 2));
                int16_t tx = (int16_t)rd(move, 4), ty = (int16_t)rd(move, 6);
                if (cityX > tx || cityX + 1 < tx || cityY > ty || cityY + 1 < ty)
                    continue;
                wr(marked, 0, (uint16_t)cx);
                break;
            }
        }
    }
    if (rd(marked, 0) == 0xffff)
        return;
    wr(flag1de, 0, (uint16_t)entering);
    for (int k = 3; k >= 0; --k) {
        uint16_t city = (uint16_t)(rd(marked, 0) * 0x41);
        int16_t di = (int16_t)(rd(cities, city) + rd(dx, (uint32_t)k * 2));
        int16_t si = (int16_t)(rd(cities, (uint16_t)(city + 2)) + rd(dy, (uint32_t)k * 2));
        uint16_t at = (uint16_t)(di * (int16_t)COL + si);
        terrain[at] = fill[0];
        if (entering != 0) {
            if (w2c_inPortCityBlock(di, si, tiles, classes, portDirs))
                terrain[at] |= 0x18;
        } else if ((tiles[(uint16_t)(si * (int16_t)ROW + di * 2 + 1)] & 0xf) != rd(side, 0)) {
            terrain[at] = 0;
        } else if (w2c_inPortCityBlock(di, si, tiles, classes, portDirs)) {
            terrain[at] |= 0x18;
        }
        terrain[at] |= 0x80;
    }
}

/* 1.02 1555:08bf (path_prepare_grid): sets the sea-crossing penalty ds:0x3f6e (10, 20 when the target is water
   of class 2 or 3, only for move mode 1) and the weight word of every cell: 0x7530 open, 0x7531 blocked. Mode 1
   blocks cells without bits 1..7 (land), mode 0 cells without bit 8, others city cells without land bits; cells
   not seen (bit 5 of the seen byte) are blocked on a human turn with hidden map unless on the move's own row or
   column (mode 1: only its target). */
void w2c_setLegalBlock(const uint8_t *move, const uint8_t *hiddenMap, uint8_t *terrain, uint8_t *weights,
                       uint8_t *seaPenalty, const uint8_t *tiles, const uint8_t *classes, const uint8_t *seen,
                       const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                       uint8_t *flag1de, uint8_t *marked, const uint8_t *cityCount, const uint8_t *cities,
                       const uint8_t *fill, const uint8_t *dx, const uint8_t *dy, const uint8_t *portDirs)
{
    int check = 1;
    wr(seaPenalty, 0, 0);
    if (rd(hiddenMap, 0) == 0 || w2c_isComputerTurn(side, sideTypes, humanOverride))
        check = 0;
    int16_t tx = (int16_t)rd(move, 4), ty = (int16_t)rd(move, 6), mode = (int16_t)rd(move, 0xa);
    uint16_t target = (uint16_t)(tx * (int16_t)COL + ty);
    if ((terrain[target] & 0x80) && (terrain[target] & 7) == 0)
        w2c_resetLegalBlock(move, 1, flag1de, marked, terrain, tiles, classes, cityCount, cities, side, fill, dx,
                            dy, portDirs);
    if (mode == 1) {
        wr(seaPenalty, 0, 0xa);
        uint8_t kind = tileClass(tiles, classes, tx, ty, 0);
        if (kind == 3 || kind == 2)
            wr(seaPenalty, 0, 0x14);
    }
    for (int16_t x = 0x6f; x >= 0; --x) {
        for (int16_t y = 0x9b; y >= 0; --y) {
            uint16_t cell = (uint16_t)(x * (int16_t)COL + y);
            uint8_t t = terrain[cell];
            int blocked;
            int unseen = check && !((seen[(uint16_t)(x + y * 0x70)] >> 5) & 1);
            int offTarget = !(tx == x || ty == y);
            wr(weights, (uint32_t)cell * 2, 0x7530);
            if (mode == 1)
                blocked = (unseen && !(tx == x && ty == y)) || (t & 7) == 0;
            else if (mode == 0)
                blocked = (unseen && offTarget) || !(t & 8);
            else
                blocked = (unseen && offTarget) || ((t & 0x80) && (t & 7) == 0);
            if (blocked)
                wr(weights, (uint32_t)cell * 2, 0x7531);
        }
    }
}

/* 1.02 1555:0d9e (path_build_cost_grid): rebuilds the terrain block for `player` (unless that player's grid is
   current and `forced` is zero). Sets ds:0xe0 for player 14 (random map), locks the weights (0x3f86 to 0x3f7a) and
   terrain (0x3f82 to 0x3f76) blocks, and for each cell stores the cost: 1 when any of the low five seen bits is
   set, else a byte of the cost table (ds:0x1e0 random-map, ds:0x1274) indexed by tile class; then flags by class
   (1: 0x18, 2/3: 8, 4: 0x40, 5: 0x20, 10 a city: 0 when owned by another side, else 0x18 at a port, and 0x80) and
   0x10 for tiles with bit 15. Finally the four tiles of each remaining port city that is not a city class tile
   get 0x18. */
void w2c_setTerrainBlock(int16_t player, int16_t forced, uint8_t *ready, uint8_t *lastPlayer, uint8_t *randomMap,
                         uint8_t **gridHandle, uint8_t **terrainHandle, uint8_t **cacheHandle, uint8_t **grid,
                         uint8_t **terrain, uint8_t **cache, const uint8_t *tiles, const uint8_t *classes,
                         const uint8_t *seen, const uint8_t *randomCosts, const uint8_t *costs,
                         const uint8_t *cityCount, const uint8_t *cities, const uint8_t *portDirs)
{
    if (rd(ready, 0) == 0)
        w2c_setMoveMemoryBlock(gridHandle, terrainHandle, cacheHandle, ready, cache);
    if (forced == 0 && (int16_t)rd(lastPlayer, 0) == player)
        return;
    wr(lastPlayer, 0, (uint16_t)player);
    wr(randomMap, 0, player == 0xe ? 1 : 0);
    *grid = *gridHandle;
    *terrain = *terrainHandle;
    uint8_t *t = *terrain;
    for (int16_t x = 0x6f; x >= 0; --x) {
        for (int16_t y = 0x9b; y >= 0; --y) {
            uint16_t tileAt = (uint16_t)(y * (int16_t)ROW + x * 2);
            uint8_t kind = classes[tiles[tileAt]];
            uint16_t cell = (uint16_t)(x * (int16_t)COL + y);
            if (player == 0xe)
                t[cell] = (seen[(uint16_t)(x + y * 0x70)] & 0x1f) ? 1 : randomCosts[(uint16_t)(kind * 2)];
            else
                t[cell] = (seen[(uint16_t)(x + y * 0x70)] & 0x1f) ? 1 : costs[(uint16_t)(kind * 2)];
            switch (kind) {
            case 1:
                t[cell] |= 0x10;
                /* fall through */
            case 2:
            case 3:
                t[cell] |= 8;
                break;
            case 4:
                t[cell] |= 0x40;
                break;
            case 5:
                t[cell] |= 0x20;
                break;
            case 10:
                if ((tiles[(uint16_t)(tileAt + 1)] & 0xf) != player)
                    t[cell] = 0;
                else if (w2c_inPortCityBlock(x, y, tiles, classes, portDirs))
                    t[cell] |= 0x18;
                t[cell] |= 0x80;
                break;
            default:
                break;
            }
            if ((tiles[(uint16_t)(tileAt + 1)] >> 7) & 1)
                t[cell] |= 0x10;
        }
    }
    for (int16_t i = (int16_t)rd(cityCount, 0); i-- > 0;) {
        int16_t cx = (int16_t)rd(cities, (uint16_t)(i * 0x41)), cy = (int16_t)rd(cities, (uint16_t)(i * 0x41 + 2));
        if (tileClass(tiles, classes, cx, cy, 0) == 10 || !w2c_inPortCityBlock(cx, cy, tiles, classes, portDirs))
            continue;
        uint16_t at = (uint16_t)(cx * (int16_t)COL + cy);
        t[at] |= 0x18;
        t[(uint16_t)(at + COL)] |= 0x18;
        t[(uint16_t)(at + 1)] |= 0x18;
        t[(uint16_t)(at + COL + 1)] |= 0x18;
    }
}
