#include "pilot_aa1.h"
#include "board_graphics.h"
#include "pilot_p.h"
#include "pilot_y.h"
#include "image_bridge.h"

W2C_CALLEE_HOOK(int16_t, w2c_lordsDirection, (int16_t x1, int16_t y1, int16_t x2, int16_t y2))

/* 1.02 1555:020e (path_single_step): the one-step shortcut for a move whose distance is 1. Terrain classes come
   from the tile byte of the map (rows of 0xe0 bytes, two bytes a tile) through the class table at 3c04:0x710. Unless the
   move's status is 2 (flying), the step is refused when exactly one end is water (class 2 or 3) or when the class's
   move cost (ds:0x1274) is 0. On success the direction from direction_between is stored in the first path byte.
   Runs the live w2c_setShortDist (classes here are 0..9, the first ten words of the cost table). */
int16_t w2c_setShortDistBlock(uint8_t *move, uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                              const uint8_t *moveCosts)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMovementImage image = {0};
    W2cMove m;
    int16_t result;
    image.tiles = tiles;
    image.classes = classes;
    image.move_costs = moveCosts;
    image.move_cost_words = 10;
    w2c_bridgeMovementIn(b, &image);
    w2c_bridgeMovementMoveIn(&m, move, path, W2C_PATH_LENGTH);
    result = w2c_setShortDist(&m, &b->movement.map);
    w2c_bridgeMovementMoveOut(&m, move, path, W2C_PATH_LENGTH);
    return result;
}

/* 1.02 1e68:00f3 (masked_word_blit): for `height` rows of `width` words, dest = (dest & mask) | (~mask & source),
   then each row moves on by its stride minus the width (strides in words; the mask stride advances the mask). */
void w2c_blendMaskedPlaneBlock(const uint8_t *source, uint16_t sourceStride, uint8_t *dest, uint16_t destStride,
                               uint16_t width, uint16_t height, const uint8_t *mask, uint16_t maskStride)
{
    /* The original's strides count words; the live function's count bytes. */
    w2c_blendMaskedPlane(source, (uint16_t)(2u * sourceStride), dest, (uint16_t)(2u * destStride), mask,
                         (uint16_t)(2u * maskStride), width, height);
}
