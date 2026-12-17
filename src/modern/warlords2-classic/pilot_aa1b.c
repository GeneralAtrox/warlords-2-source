#include "pilot_aa1.h"
#include "image_bridge.h"

/* 1.02 1555:0373 (path_wavefront, doScan): grows the cost wave outwards from the move's destination, ring by ring.
   Weights are words at weights + x*0x138 + y*2 (30001 untouched, 30000 never legal, 0 or less queued with
   -cost, positive settled); terrain bytes at terrain + x*0x9c + y (bits 0-2 move cost, 8 water, 0x10 city,
   0x20/0x40 bonus terrain, 0x80 blocked). The ring size is the word at ds:0x3f68; a scan with the AI bit (0x10)
   of the move's bonus stops when it reaches ds:0x3f70, otherwise a pass reaches 6 (pass 0) or 50 (pass 1; 20 on
   a random map, which has no pass 1). Neighbour lists come from the three tables at ds:0xe2 (first entry of each
   of nine edge cases), ds:0xf6 (dx) and ds:0x162 (dy), each list ended by -10 in the dx table.
   The call to biostime at the top has no effect on the result. The original reports an impossible neighbour
   through sprintf and 5c52:0478 (never reached with the original's tables), left out here.
   *lastCost is CX at the return: the original's generatePath reads it as the first heading. Runs the live
   w2c_doScan, whose neighbour tables are the three tables at ds:0xe2, 0xf6 and 0x162 built in. */
int16_t w2c_doScanBlock(int16_t edition, const uint8_t *move, int16_t pass, uint8_t *radius, const uint8_t *seaPenalty,
                        const uint8_t *aiDistance, const uint8_t *randomMap, const uint8_t *startTable,
                        const uint8_t *dxTable, const uint8_t *dyTable, const uint8_t *terrain, uint8_t *weights,
                        int16_t *lastCost)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    int16_t result;
    (void)startTable;
    (void)dxTable;
    (void)dyTable;
    image.weights = weights;
    image.terrain = (uint8_t *)terrain;
    image.radius = radius;
    image.sea_penalty = (uint8_t *)seaPenalty;
    image.ai_distance = (uint8_t *)aiDistance;
    image.random_map = (uint8_t *)randomMap;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, NULL, 0);
    b->rules.edition = (W2cSearchEdition)edition;
    result = w2c_doScan(&b->movement, &m, pass);
    w2c_bridgeMovementOut(b, &image);
    if (lastCost)
        *lastCost = b->rules.last_neighbor_cost;
    return result;
}
