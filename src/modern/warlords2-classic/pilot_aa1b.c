#include "pilot_aa1.h"

/* 1.02 1555:0373 (path_wavefront, doScan): grows the cost wave outwards from the move's destination, ring by ring.
   Weights are words at weights + x*0x138 + y*2 (30001 untouched, 30000 never legal, 0 or less queued with
   -cost, positive settled); terrain bytes at terrain + x*0x9c + y (bits 0-2 move cost, 8 water, 0x10 city,
   0x20/0x40 bonus terrain, 0x80 blocked). The ring size is the word at ds:0x3f68; a scan with the AI bit (0x10)
   of the move's bonus stops when it reaches ds:0x3f70, otherwise a pass reaches 6 (pass 0) or 50 (pass 1; 20 on
   a random map, which has no pass 1). Neighbour lists come from the three tables at ds:0xe2 (first entry of each
   of nine edge cases), ds:0xf6 (dx) and ds:0x162 (dy), each list ended by -10 in the dx table.
   The call to biostime at the top has no effect on the result. The original reports an impossible neighbour
   through sprintf and 5c52:0478 (never reached with the original's tables), left out here.
   *lastCost is CX at the return: the original's generatePath reads it as the first heading. */
int16_t w2c_doScanBlock(const uint8_t *move, int16_t pass, uint8_t *radius, const uint8_t *seaPenalty,
                        const uint8_t *aiDistance, const uint8_t *randomMap, const uint8_t *startTable,
                        const uint8_t *dxTable, const uint8_t *dyTable, const uint8_t *terrain, uint8_t *weights,
                        int16_t *lastCost)
{
    int16_t fromX = aa1_rs(move, 0), fromY = aa1_rs(move, 2), toX = aa1_rs(move, 4), toY = aa1_rs(move, 6);
    int16_t bonus = aa1_rs(move, 8), status = aa1_rs(move, 10);
    int16_t random = aa1_rs(randomMap, 0), cost = 0, extent, result = 1;
    int running = 1;
    if (random != 0 && pass != 0)
        return 0;
    if ((bonus & 0x10) == 0) {
        if (pass == 0) {
            aa1_wr(radius, 0, 0);
            extent = 6;
        } else {
            extent = random == 0 ? 0x32 : 0x14;
        }
    } else {
        aa1_wr(radius, 0, 0);
        extent = aa1_rs(aiDistance, 0);
    }
    int16_t lowX = fromX < toX ? fromX : toX, lowY = fromY < toY ? fromY : toY;
    int16_t highX = fromX > toX ? fromX : toX, highY = fromY > toY ? fromY : toY;
    int16_t minX = lowX < extent ? 0 : (int16_t)(lowX - extent);
    int16_t minY = lowY < extent ? 0 : (int16_t)(lowY - extent);
    int16_t maxX = (int16_t)(highX + extent) <= 0x6f ? (int16_t)(highX + extent) : 0x6f;
    int16_t maxY = (int16_t)(highY + extent) <= 0x9b ? (int16_t)(highY + extent) : 0x9b;
    cost = toY;
    while (running) {
        int touched = 0;
        int16_t ring = aa1_rs(radius, 0);
        if ((bonus & 0x10) != 0 && ring == extent)
            break;
        int16_t x1 = (int16_t)(toX + ring) > 0x6f ? 0x6f : (int16_t)(toX + ring);
        int16_t y1 = (int16_t)(toY + ring) > 0x9b ? 0x9b : (int16_t)(toY + ring);
        int16_t x0 = toX < ring ? 0 : (int16_t)(toX - ring);
        for (int16_t x = x0; x <= x1; ++x) {
            int16_t y0 = toY < ring ? 0 : (int16_t)(toY - ring);
            for (int16_t y = y0; y <= y1; ++y) {
                if (x < minX || x > maxX || y < minY || y > maxY)
                    continue;
                uint32_t here = (uint16_t)(x * 0x138 + y * 2);
                if (aa1_rs(weights, here) > 0)
                    continue;
                touched = 1;
                uint8_t current = terrain[(uint16_t)(x * 0x9c + y)];
                int16_t base = (int16_t)-aa1_rs(weights, here);
                aa1_wr(weights, here, (uint16_t)base);
                int16_t edge = random == 0 ? 0 : 9;
                if (y == 0)
                    edge = x == 0 ? 1 : x == 0x6f ? 3 : 2;
                else if (y == 0x9b)
                    edge = x == 0 ? 6 : x == 0x6f ? 8 : 7;
                else if (x == 0)
                    edge = 4;
                else if (x == 0x6f)
                    edge = 5;
                uint32_t at = (uint16_t)(2 * aa1_rs(startTable, (uint16_t)(edge * 2)));
                while (aa1_rs(dxTable, at) != -10) {
                    int16_t nx = (int16_t)(x + aa1_rs(dxTable, at)), ny = (int16_t)(y + aa1_rs(dyTable, at));
                    at += 2;
                    uint32_t cell = (uint16_t)(nx * 0x138 + ny * 2);
                    if (aa1_rd(weights, cell) == 0x7531)
                        continue;
                    uint8_t tile = terrain[(uint16_t)(nx * 0x9c + ny)];
                    int16_t step = tile & 7;
                    cost = step;
                    int water = (current & 8) != 0, city = (current & 0x10) != 0;
                    if (fromX == nx && fromY == ny) {
                        if (status == 1 && !city && !(tile & 0x10) && (tile & 8) != (current & 8))
                            continue;
                        step = 1;
                    } else if (status == 2) {
                        if ((tile & 8) && !(tile & 0x10))
                            step = 2;
                        else
                            step = step == 0 || step > 2 ? 2 : step;
                    } else if (status == 0) {
                        if (!(tile & 8) && !(tile & 0x80)) {
                            aa1_wr(weights, cell, 0x7531);
                            continue;
                        }
                    } else {
                        if (!city && !(tile & 0x10) && (tile & 8) != (current & 8))
                            continue;
                        if (bonus != 0 && step > 2 && (((bonus & 1) && (tile & 0x20)) || ((bonus & 2) && (tile & 0x40))))
                            step = 2;
                        if ((!water || city) && (tile & 8) && !(tile & 0x10))
                            step = (int16_t)(step + aa1_rs(seaPenalty, 0));
                    }
                    cost = step;
                    int16_t weight = aa1_rs(weights, cell);
                    int16_t magnitude = weight < 0 ? (int16_t)-weight : weight;
                    if (magnitude > (int16_t)(base + step))
                        aa1_wr(weights, cell, (uint16_t)(-base - step));
                }
                if (fromX == x && fromY == y && (bonus & 0x10) == 0)
                    running = 0;
            }
        }
        aa1_wr(radius, 0, (uint16_t)(ring + 1));
        if (!touched) {
            running = 0;
            result = 0;
        }
    }
    if (lastCost)
        *lastCost = cost;
    return result;
}
