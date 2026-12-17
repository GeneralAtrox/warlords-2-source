/* Random maps from a terrain set's own pieces, GEOMORPH.DAT (W2.EXE 2.2.4, 88d6). Classic has no
   counterpart. Names of the file routines come from the geomorph editor, W2GEO.EXE.
   A native block handle is a stable pointer: the DOS page mapping before each read has no
   effect here and only the routines that do nothing else keep the call. */
#include "dlane16_geomorph.h"
#include "scenario_world.h"

static void geomorphPath(uint8_t *path, const uint8_t *directory)
{
    size_t n = strlen((const char *)directory);
    memcpy(path, directory, n);
    memcpy(path + n, "\\GEOMORPH.DAT", 14);
}

/* 88d6:0000. The header's last word is the percentage of maps to build from pieces.
   header is 22 bytes of scratch, cleared afterwards; DOS keeps it on the stack. */
uint8_t w2d_rmUseGeomorphs(const uint8_t *directory, uint8_t *path, int16_t *handle, uint8_t *geo, uint32_t *seed,
                           uint8_t *header)
{
    geomorphPath(path, directory);
    int16_t file = W2D_CALL(w2d_l16_openResource)(1, path, 0x8001);
    if (file < 0) return 0;
    W2D_CALL(w2d_l16_readFile)(file, header, GEO_HEADER);
    W2D_CALL(w2d_l16_closeFile)(file);
    int16_t chance = rmWord(header + GEO_CHANCE);
    memset(header, 0, GEO_HEADER);
    if (w2d_scenarioDice(seed, 1, 100, 0) > chance) return 0;
    if (w2d_initGeomorphs(directory, path, handle, geo)) return 1;
    w2d_closeGeomorphs(handle);
    return 0;
}

/* 88d6:007f. The far address the block is mapped at, or 0. Natively that is the geo pointer. */
uint32_t w2d_getGeomorphs(const int16_t *handle, const uint32_t *frame)
{
    if (!*handle) return 0;
    W2D_CALL(w2d_l16_lockBlock)(*handle);
    return *frame;
}

/* 88d6:00a4 */
uint8_t w2d_initGeomorphs(const uint8_t *directory, uint8_t *path, int16_t *handle, uint8_t *geo)
{
    *handle = W2D_CALL(w2d_l16_allocBlock)(GEO_BYTES);
    return *handle ? w2d_readGeomorphs(directory, path, handle, geo) : 0;
}

/* 88d6:00cc. The handle keeps its value. */
uint8_t w2d_closeGeomorphs(const int16_t *handle)
{
    if (*handle) W2D_CALL(w2d_l16_freeBlock)(*handle);
    return 1;
}

/* 88d6:00e6. Both callers hold a block, so the mapping succeeds. */
uint8_t w2d_readGeomorphs(const uint8_t *directory, uint8_t *path, const int16_t *handle, uint8_t *geo)
{
    geomorphPath(path, directory);
    if (!W2D_CALL(w2d_l16_resourceExists)(1, path)) return 0;
    int16_t file = W2D_CALL(w2d_l16_openResource)(1, path, 0x8001);
    if (file < 0) return 0;
    W2D_CALL(w2d_l16_lockBlock)(*handle);
    W2D_CALL(w2d_l16_readFile)(file, geo, GEO_BYTES);
    W2D_CALL(w2d_l16_closeFile)(file);
    return 1;
}

static void pieceSides(const uint8_t *geo, int piece, int16_t *side)
{
    memcpy(side, geo + GEO_PIECES + GEO_PIECE_BYTES * piece + GEO_SIDES, 8);
}

static void stamp(uint8_t *ws, const uint8_t *geo, int piece, int left, int top)
{
    static const uint8_t tiles[6] = {RM_PLAIN, RM_WATER, RM_FOREST, RM_HILL, RM_MOUNTAIN, RM_MARSH};
    const uint8_t *squares = geo + GEO_PIECES + GEO_PIECE_BYTES * piece + GEO_SQUARES;
    for (int x = 0; x < GEO_WIDE; ++x)
        for (int y = 0; y < GEO_HIGH; ++y) {
            uint8_t code = squares[x * GEO_HIGH + y];
            if (code < 6) *rmTile(ws, left + x, top + y) = tiles[code];
        }
}

/* Piece 0 is the open sea; mode 0 rings the map with two or three of it, mode 1 with one or two. */
static void ringPlan(W2DGeomorph *plan, const uint8_t *geo, int16_t mode)
{
    W2DGeomorph border = {0};
    pieceSides(geo, 0, border.side);
    if (mode != 0 && mode != 1) return;
    for (int x = 0; x < GEO_COLUMNS; ++x)
        for (int y = 0; y < GEO_ROWS; ++y) {
            int rows = mode ? 1 : 2, west = mode ? 2 : 3;
            if (y < rows || y >= GEO_ROWS - rows || x < west || x >= GEO_COLUMNS - west) plan[x * GEO_ROWS + y] = border;
        }
}

/* 88d6:0160 */
void w2d_rmCreateFromGeomorphs(uint8_t *ws, const uint8_t *geo, const int16_t *handle, uint32_t *seed, int16_t mode)
{
    W2DGeomorph plan[GEO_COLUMNS * GEO_ROWS];
    memset(plan, 0xff, sizeof plan);
    ringPlan(plan, geo, mode);
    for (int16_t y = 0; y < GEO_ROWS; ++y) {
        W2D_CALL(w2d_l16_showProgress)((int16_t)(10 + y * 25 / 13));
        for (int16_t x = 0; x < GEO_COLUMNS; ++x) {
            W2DGeomorph *square = plan + x * GEO_ROWS + y;
            int16_t side[4];
            if (square->piece >= 0) continue;
            w2d_rmGeomorphSides(plan, x, y, side);
            square->piece = w2d_rmPickGeomorph(geo, seed, side);
            pieceSides(geo, square->piece, square->side);
        }
    }
    for (int y = 0; y < GEO_ROWS; ++y) {
        W2D_CALL(w2d_l16_showProgress)((int16_t)(35 + y * 25 / 13));
        for (int x = 0; x < GEO_COLUMNS; ++x) {
            W2D_CALL(w2d_l16_keepProgress)();
            stamp(ws, geo, plan[x * GEO_ROWS + y].piece, x * GEO_WIDE, y * GEO_HIGH);
        }
    }
    w2d_closeGeomorphs(handle);
    W2D_CALL(w2d_l16_keepProgress)();
}

/* 88d6:071e. What each side must join: the neighbour's facing side, or 0 at the map edge. */
void w2d_rmGeomorphSides(const W2DGeomorph *plan, int16_t x, int16_t y, int16_t *side)
{
    const W2DGeomorph *at = plan + x * GEO_ROWS + y;
    side[GEO_NORTH] = y == 0 ? 0 : at[-1].side[GEO_SOUTH];
    side[GEO_SOUTH] = y == GEO_ROWS - 1 ? 0 : at[1].side[GEO_NORTH];
    side[GEO_WEST] = x == 0 ? 0 : at[-GEO_ROWS].side[GEO_EAST];
    side[GEO_EAST] = x == GEO_COLUMNS - 1 ? 0 : at[GEO_ROWS].side[GEO_WEST];
}

static int fits(const uint8_t *geo, int piece, const int16_t *wanted)
{
    int16_t side[4];
    pieceSides(geo, piece, side);
    for (int i = 0; i < 4; ++i)
        if (wanted[i] >= 0 && wanted[i] != side[i]) return 0;
    return 1;
}

/* 88d6:07df. A random fitting piece, or any piece when none fits. */
int16_t w2d_rmPickGeomorph(const uint8_t *geo, uint32_t *seed, const int16_t *side)
{
    int16_t count = rmWord(geo + GEO_COUNT), matches = 0, i = 0;
    for (int16_t k = 0; k < count; ++k) matches = (int16_t)(matches + fits(geo, k, side));
    if (!matches) return w2d_scenarioDice(seed, 1, count, -1);
    int16_t chosen = w2d_scenarioDice(seed, 1, matches, -1);
    while (i < count && !(fits(geo, i, side) && chosen-- == 0)) ++i;
    return i;
}
