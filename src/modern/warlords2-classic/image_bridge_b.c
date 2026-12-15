/* Comparison library only: see image_bridge_b.h. */
#include "image_bridge_b.h"
#include <string.h>

W2cG5 *w2c_bPlayerIn(int side, const uint8_t *ai, unsigned bytes)
{
    uint8_t record[W2C_G5_PLAYER];
    W2cG5 *g = w2c_g5Reset();
    memset(record, 0, sizeof(record));
    memcpy(record, ai, bytes < W2C_G5_PLAYER ? bytes : W2C_G5_PLAYER);
    w2c_g5PlayerIn(g, side, record);
    g->b->rules.current_side = (int16_t)side;
    return g;
}

void w2c_bPlayerOut(const W2cG5 *g, int side, uint8_t *ai, unsigned bytes)
{
    uint8_t record[W2C_G5_PLAYER];
    w2c_g5PlayerOut(g, side, record);
    memcpy(ai, record, bytes < W2C_G5_PLAYER ? bytes : W2C_G5_PLAYER);
}

void w2c_bRoutesIn(W2cAssaultRoutes *routes, const uint8_t *table)
{
    for (unsigned i = 0; i < W2C_GAME_CITIES; ++i) {
        routes->reached[i] = w2c_bridgeWord(table, 2u * i) != 0;
        routes->cost[i] = w2c_bridgeWord(table, 200u + 2u * i);
    }
}

void w2c_bRoutesOut(const W2cAssaultRoutes *routes, uint8_t *table, int expanded)
{
    for (int i = 0; i < W2C_GAME_CITIES; ++i) {
        w2c_bridgePut(table, 2u * (unsigned)i, routes->reached[i]);
        w2c_bridgePut(table, 200u + 2u * (unsigned)i, routes->cost[i]);
        if (i < expanded)
            w2c_bridgePut(table, 400u + 2u * (unsigned)i, routes->reached[i]);
    }
}
