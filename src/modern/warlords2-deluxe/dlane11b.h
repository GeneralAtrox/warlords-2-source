#ifndef WARLORDS2_DELUXE_DLANE11B_H
#define WARLORDS2_DELUXE_DLANE11B_H

#include <stdint.h>

#include "dlane11b_calls.h"
#include "orders.h"

/* Deluxe 2.2.4 Lane 11 group B: block adapters that hand the original's memory to live turn-model functions. */

static inline uint16_t l11b_rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static inline void l11b_wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void w2d_sendPillageOrderBlocks(int16_t side, int16_t city, const uint8_t *net, const uint8_t *gs, uint32_t *seed,
                                uint8_t *work);
void w2d_sendSackOrderBlocks(int16_t side, int16_t city, const uint8_t *net, const uint8_t *gs, uint32_t *seed,
                             uint8_t *work);
void w2d_sendRazeOrderBlocks(int16_t side, int16_t city, int16_t captured, const uint8_t *net, const uint8_t *gs,
                             uint32_t *seed, uint8_t *work);
void w2d_resetAssaultPlanSlotBlocks(uint8_t *plan, int16_t slot);
void w2d_resetComputerPlansBlocks(uint8_t **current, uint8_t *p0, uint8_t *p1, uint8_t *p2, uint8_t *p3, uint8_t *p4,
                                  uint8_t *p5, uint8_t *p6, uint8_t *p7, const uint8_t *state, uint32_t *seed);
void w2d_recordStrategicBattleBlocks(int16_t x, int16_t y, const uint8_t *map, const uint8_t *gs, const uint8_t *count,
                                     const uint8_t *alive, uint8_t *a0, uint8_t *d0, uint8_t *d1, uint8_t *d2,
                                     uint8_t *d3, uint8_t *d4, uint8_t *d5, uint8_t *d6, uint8_t *d7, uint8_t *p0,
                                     uint8_t *p1, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6,
                                     uint8_t *p7);
void w2d_relocateSelectedArmiesBlocks(int16_t x, int16_t y, uint8_t *selected, uint8_t *g0, uint8_t *g1, uint8_t *g2,
                                      uint8_t *g3, uint8_t *g4, uint8_t *g5, uint8_t *g6, uint8_t *g7,
                                      const uint8_t *update, const uint8_t *mode, uint8_t *index, uint8_t *tiles,
                                      const uint8_t *state);
/* The live order state of 6e89:0a31 and 6e89:1243, opened over the original's blocks (dlane11b_route.c). */
enum { L11B_ARMY_MAX = 40, L11B_RUIN_MAX = 40 };
typedef struct {
    W2DArmyOrders orders;
    W2DArmyMap map;
    W2DPathfinder finder;
    W2DMove move;
    W2DRuin ruins[L11B_RUIN_MAX];
    int16_t levels[16], modes[8]; /* The original indexes the levels by tile owner, 0-15. */
} L11BRoute;

typedef struct {
    uint8_t *selected, *group[8], *vars, *affordable, *occupants, *tiles, *state;
    const uint8_t *mode, *flags, *roads;
    uint16_t segment;
} L11BRouteBlocks;

void w2d_l11b_routeLoad(L11BRoute *r, const L11BRouteBlocks *b);
void w2d_l11b_routeStore(const L11BRoute *r, const L11BRouteBlocks *b);
void w2d_l11b_orderEvent(void *context, W2DOrderEvent kind, int16_t a, int16_t b, W2DArmy *army);
void w2d_dispatchArmyRouteStepsBlocks(const uint8_t *move, const uint8_t *path, int16_t steps, const uint8_t *flags,
                                      const uint8_t *count, const uint8_t *selected, const uint8_t *state);
int16_t w2d_executeArmyRouteBlocks(const uint8_t *move, const uint8_t *path, uint8_t *selected, uint8_t *g0,
                                   uint8_t *g1, uint8_t *g2, uint8_t *g3, uint8_t *g4, uint8_t *g5, uint8_t *g6,
                                   uint8_t *g7, const uint8_t *mode, const uint8_t *flags, uint8_t *vars,
                                   uint8_t *affordable, uint8_t *occupants, uint8_t *tiles, uint8_t *state,
                                   const uint8_t *roads, const uint8_t *frame, uint16_t segment);

int16_t w2d_orderSelectedArmyBlocks(int16_t x, int16_t y, int16_t quiet, uint8_t *selected, uint8_t *g0, uint8_t *g1,
                                    uint8_t *g2, uint8_t *g3, uint8_t *g4, uint8_t *g5, uint8_t *g6, uint8_t *g7,
                                    const uint8_t *mode, const uint8_t *flags, uint8_t *vars, uint8_t *route_vars,
                                    uint8_t *occupants, uint8_t *tiles, uint8_t *state, const uint8_t *roads,
                                    uint8_t **handle, uint16_t segment, uint8_t *ready, const uint8_t *costs,
                                    uint8_t *legal, const uint8_t *random_map, uint8_t *end, uint8_t *points,
                                    uint8_t *record, uint8_t *record_far);

#endif
