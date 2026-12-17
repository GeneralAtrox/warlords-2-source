#include "dlane12_a.h"

#include <string.h>

#include "movement.h"

static int16_t rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The 64 KB movement frame block the original allocates through the EMS manager (31de:029e). */
static W2DMovementFrame *allocate_frame(void *context)
{
    uint8_t **handle = context;
    *handle = w2c_blockAlloc(0x10000);
    return (W2DMovementFrame *)*handle;
}

/* 2.2.4 98d6:0449: allocates the frame, stores its handle (ds:0x20dc), sets the ready word (ds:0x20de) and clears
   the route cache. The frame pointer copy (ds:0x8d68) is the manager's fixed page frame. */
void w2d_setMoveMemoryBlocks(uint8_t **handle, uint8_t *ready)
{
    static W2DPathfinder state;
    memset(&state, 0, sizeof state);
    state.ready = rd16(ready, 0);
    state.context = handle;
    state.allocate_frame = allocate_frame;
    w2d_setMoveMemory(&state);
    wr16(ready, 0, state.ready);
}

/* 2.2.4 98d6:0b30: the scan window (ds:0x8d48: high y, high x, low y, low x), the clip (ds:0x8d54: low y, low x,
   high y, high x), the destination and progress flags (ds:0x8d5c, 0x8d64), the random-map flag (ds:0x20e0), the
   port penalty (ds:0x20e2) and the move record behind the far pointer at ds:0x8d50; frame is the whole movement
   frame behind ds:0x8d68. */
void w2d_trySweep2Blocks(uint8_t *frame, const uint8_t *active, const uint8_t *limit, uint8_t *reached,
                         uint8_t *scanned, const uint8_t *random_map, const uint8_t *penalty, const uint8_t *move)
{
    W2DScanState s;
    W2DMove m;
    memset(&s, 0, sizeof s);
    memset(&m, 0, sizeof m);
    s.active.high.y = rd16(active, 0);
    s.active.high.x = rd16(active, 2);
    s.active.low.y = rd16(active, 4);
    s.active.low.x = rd16(active, 6);
    s.limit.low.y = rd16(limit, 0);
    s.limit.low.x = rd16(limit, 2);
    s.limit.high.y = rd16(limit, 4);
    s.limit.high.x = rd16(limit, 6);
    s.reached = rd16(reached, 0);
    s.scanned = rd16(scanned, 0);
    s.random_map = rd16(random_map, 0);
    s.port_penalty = rd16(penalty, 0);
    m.from.x = rd16(move, 0);
    m.from.y = rd16(move, 2);
    m.to.x = rd16(move, 4);
    m.to.y = rd16(move, 6);
    m.bonus = rd16(move, 8);
    m.status = rd16(move, 10);
    w2d_trySweep2(&s, (W2DMovementFrame *)frame, &m);
    wr16(reached, 0, s.reached);
    wr16(scanned, 0, s.scanned);
}

static int16_t open_file(void *context, int16_t kind, const char *name, uint16_t mode)
{
    (void)context;
    return W2D_CALL(w2d_l12_aOpen)(kind, (uint8_t *)name, mode);
}

static int16_t read_line(void *context, int16_t handle, char *line, uint16_t size)
{
    (void)context;
    return W2D_CALL(w2d_l12_aReadLine)(handle, line, (int16_t)size);
}

static void close_file(void *context, int16_t handle)
{
    (void)context;
    W2D_CALL(w2d_l12_aClose)(handle);
}

/* 2.2.4 98d6:0000: costs are the random-map class cost words 4..8 (ds:0x20ec..0x20f5), directory the terrain folder
   string (ds:0x22a4) and filename the path buffer (ds:0x999e). The file is opened, read line by line and closed by
   the original resource routines. */
void w2d_setupRandomMoveCostBlocks(uint8_t *costs, const uint8_t *directory, uint8_t *filename)
{
    static const W2DTerrainFile files = { NULL, open_file, read_line, close_file };
    int16_t table[9];
    memset(table, 0, sizeof table);
    for (int i = 4; i < 9; ++i)
        table[i] = rd16(costs, 2u * (uint32_t)(i - 4));
    w2d_setupRandomMoveCost(table, (const char *)directory, (char *)filename, &files);
    for (int i = 4; i < 9; ++i)
        wr16(costs, 2u * (uint32_t)(i - 4), table[i]);
}
