/* Comparison library only: see image_bridge_g2.h. */
#include "image_bridge_g2.h"
#include <string.h>

void w2c_g2CarriedIn(W2cBridge *b, const uint8_t *count, const uint8_t *ids, const uint8_t *names)
{
    W2cEconomy *e = &b->turn.economy;
    e->carried_count = w2c_bridgeWord(count, 0);
    for (int i = 0; i < W2C_G2_CARRIED; ++i)
        e->carried[i] = w2c_bridgeWord(ids, 2u * (unsigned)i);
    memcpy(e->carried_names, names, sizeof(e->carried_names));
}

void w2c_g2CarriedOut(const W2cBridge *b, uint8_t *count, uint8_t *ids, uint8_t *names)
{
    const W2cEconomy *e = &b->turn.economy;
    w2c_bridgePut(count, 0, e->carried_count);
    for (int i = 0; i < W2C_G2_CARRIED; ++i)
        w2c_bridgePut(ids, 2u * (unsigned)i, e->carried[i]);
    memcpy(names, e->carried_names, sizeof(e->carried_names));
}

void w2c_g2ItemsIn(W2cBridge *b, const uint8_t *block)
{
    w2c_bridgeItemsIn(b, block + W2C_G2_ITEM_BASE);
}

void w2c_g2ItemsOut(const W2cBridge *b, uint8_t *block)
{
    w2c_bridgeItemsOut(b, block + W2C_G2_ITEM_BASE);
}

void w2c_g2TilesIn(W2cBridge *b, const uint8_t *map, int rows)
{
    for (int i = 0; i < rows * W2C_MAP_WIDTH; ++i) b->tiles[i] = (uint16_t)w2c_bridgeWord(map, 2u * (unsigned)i);
}

void w2c_g2TilesOut(const W2cBridge *b, uint8_t *map, int rows)
{
    for (int i = 0; i < rows * W2C_MAP_WIDTH; ++i) w2c_bridgePut(map, 2u * (unsigned)i, (int16_t)b->tiles[i]);
}

uint16_t w2c_g2ArmyOffset(const W2cBridge *b, const W2cSelectedArmy *army)
{
    return (uint16_t)(0x8880 + (army - b->armies) * W2C_BRIDGE_ARMY);
}

void w2c_g2ArmyListOut(const W2cBridge *b, uint8_t *list, uint16_t segment)
{
    for (int i = 0; i < 8; ++i) {
        const W2cSelectedArmy *a = b->world.tile_armies[i];
        w2c_bridgePut(list, 4u * (unsigned)i, (int16_t)(a ? w2c_g2ArmyOffset(b, a) : 0));
        w2c_bridgePut(list, 4u * (unsigned)i + 2, (int16_t)(a ? segment : 0));
    }
}
