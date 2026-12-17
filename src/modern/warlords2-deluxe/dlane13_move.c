#include "dlane13.h"

#include <string.h>

#include "movement.h"

static void read_head(W2DMove *move, const uint8_t *record)
{
    memset(move, 0, sizeof *move);
    move->from.x = l13_rd16(record, 0);
    move->from.y = l13_rd16(record, 2);
    move->to.x = l13_rd16(record, 4);
    move->to.y = l13_rd16(record, 6);
    move->bonus = l13_rd16(record, 8);
    move->status = l13_rd16(record, 10);
}

static void read_move(W2DMove *move, const uint8_t *record, const uint8_t *path)
{
    read_head(move, record);
    memcpy(move->path, path, W2D_PATH_LENGTH);
}

/* 2.2.4 98d6:0de1: the same globals as trySweep2 (dlane12_a_move.c); this sweep runs x upwards and y downwards. */
void w2d_trySweep3Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move)
{
    W2DScanState s;
    W2DMove m;
    memset(&s, 0, sizeof s);
    read_head(&m, move);
    s.active.high.y = l13_rd16(active, 0);
    s.active.high.x = l13_rd16(active, 2);
    s.active.low.y = l13_rd16(active, 4);
    s.active.low.x = l13_rd16(active, 6);
    s.limit.low.y = l13_rd16(limit, 0);
    s.limit.low.x = l13_rd16(limit, 2);
    s.limit.high.y = l13_rd16(limit, 4);
    s.limit.high.x = l13_rd16(limit, 6);
    s.reached = l13_rd16(reached, 0);
    s.scanned = l13_rd16(scanned, 0);
    s.random_map = l13_rd16(random_map, 0);
    s.port_penalty = l13_rd16(penalty, 0);
    w2d_trySweep3(&s, (W2DMovementFrame *)frame, &m);
    l13_wr16(reached, 0, s.reached);
    l13_wr16(scanned, 0, s.scanned);
}

/* 2.2.4 98d6:1b8e: record is the far move record, path the buffer behind its far pointer at +12. */
void w2d_generatePathBlocks(uint8_t *record, uint8_t *path, const uint8_t *frame, const uint8_t *tiles,
                            const uint8_t *state, const uint8_t *random_map)
{
    static W2DPathfinder s;
    W2DMove move;
    memset(&s, 0, sizeof s);
    read_move(&move, record, path);
    s.frame = (W2DMovementFrame *)frame;
    s.ready = 1;
    s.table.tile_bytes = tiles;
    s.table.tile_classes = (const int8_t *)(state + L13_CLASSES);
    s.search.random_map = l13_rd16(random_map, 0);
    w2d_generatePath(&s, &move);
    l13_wr16(record, 0, move.from.x);
    l13_wr16(record, 2, move.from.y);
    memcpy(path, move.path, W2D_PATH_LENGTH);
}

/* The original keeps the map centre (3ba8:017d, 017f) on the step before it draws through bb3d:0383. */
static void centre(void *context, int16_t x, int16_t y)
{
    uint8_t *state = context;
    l13_wr16(state, L13_CENTRE_X, x);
    l13_wr16(state, L13_CENTRE_Y, y);
    W2D_CALL(w2d_l13_centreMap)(x, y);
}

/* 2.2.4 98d6:1e32 */
void w2d_andTrackItBlocks(const uint8_t *record, const uint8_t *path, uint8_t *state)
{
    W2DMove move;
    read_move(&move, record, path);
    w2d_andTrackIt(&move, state, centre);
}

/* 2.2.4 98d6:1f6f */
int16_t w2d_checkStoreBlocks(uint8_t *frame, const uint8_t *record, uint8_t *path, int16_t full)
{
    W2DMove move;
    read_move(&move, record, path);
    int16_t found = w2d_checkStore(&((W2DMovementFrame *)frame)->cache, &move, full);
    memcpy(path, move.path, W2D_PATH_LENGTH);
    return found;
}

/* 2.2.4 98d6:2173 */
void w2d_setStorePathBlocks(int16_t distance, const uint8_t *record, const uint8_t *path, int16_t full,
                            uint8_t *frame)
{
    W2DMove move;
    read_move(&move, record, path);
    w2d_setStorePath(&((W2DMovementFrame *)frame)->cache, distance, &move, full);
}

/* 2.2.4 98d6:23b3: costs is the caller's 100-byte buffer or null. */
int16_t w2d_generateCostingBlocks(const uint8_t *record, const uint8_t *path, int16_t points, uint8_t *costs,
                                  const uint8_t *frame)
{
    W2DMove move;
    read_move(&move, record, path);
    return w2d_generateCosting(&move, frame, points, costs);
}
