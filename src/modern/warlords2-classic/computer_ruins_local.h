#ifndef WARLORDS2_CLASSIC_COMPUTER_RUINS_LOCAL_H
#define WARLORDS2_CLASSIC_COMPUTER_RUINS_LOCAL_H

/* Private to the files split from computer_ruins.c: small accessors they share. */

#include "sites.h"
#include "combat.h"
#include "computer.h"
#include "groups.h"
#include "production.h"
#include "quests.h"
#include "search.h"
#include <string.h>

static inline int in_map(W2cPoint p)
{
    return p.x >= 0 && p.x < W2C_MAP_WIDTH && p.y >= 0 && p.y < W2C_MAP_HEIGHT;
}

static inline unsigned square(W2cPoint p)
{
    return (unsigned)p.y * W2C_MAP_WIDTH + p.x;
}

static inline W2cPoint map_point(int x, int y)
{
    W2cPoint p;
    p.x = (int16_t)x;
    p.y = (int16_t)y;
    return p;
}

static inline int distance(W2cPoint a, W2cPoint b)
{
    return w2c_lordsDistance(a.x, a.y, b.x, b.y);
}

#endif
