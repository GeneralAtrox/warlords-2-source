#include "pilot_aa1.h"
#include "pilot_p.h"
#include "pilot_y.h"

W2C_CALLEE_HOOK(int16_t, w2c_lordsDirection, (int16_t x1, int16_t y1, int16_t x2, int16_t y2))

/* 1.02 1555:020e (path_single_step): the one-step shortcut for a move whose distance is 1. Terrain classes come
   from the tile byte of the map (rows of 0xe0 bytes, two bytes a tile) through the class table at 3c04:0x710. Unless the
   move's status is 2 (flying), the step is refused when exactly one end is water (class 2 or 3) or when the class's
   move cost (ds:0x1274) is 0. On success the direction from direction_between is stored in the first path byte. */
int16_t w2c_setShortDistBlock(uint8_t *move, uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                              const uint8_t *moveCosts)
{
    int16_t fromClass = (int8_t)classes[tiles[(uint16_t)(aa1_rs(move, 2) * 0xe0 + aa1_rs(move, 0) * 2)]];
    int16_t toClass = (int8_t)classes[tiles[(uint16_t)(aa1_rs(move, 6) * 0xe0 + aa1_rs(move, 4) * 2)]];
    int fromWater = fromClass == 2 || fromClass == 3;
    int toWater = toClass == 2 || toClass == 3;
    if (aa1_rs(move, 10) != 2) {
        if ((fromWater && !toWater) || (!fromWater && toWater))
            return 0;
        if (aa1_rd(moveCosts, (uint16_t)(toClass * 2)) == 0)
            return 0;
    }
    path[0] = (uint8_t)W2C_CALL(w2c_lordsDirection)(aa1_rs(move, 0), aa1_rs(move, 2), aa1_rs(move, 4),
                                                     aa1_rs(move, 6));
    return 1;
}

/* 1.02 1e68:00f3 (masked_word_blit): for `height` rows of `width` words, dest = (dest & mask) | (~mask & source),
   then each row moves on by its stride minus the width (strides in words; the mask stride advances the mask). */
void w2c_blendMaskedPlaneBlock(const uint8_t *source, uint16_t sourceStride, uint8_t *dest, uint16_t destStride,
                               uint16_t width, uint16_t height, const uint8_t *mask, uint16_t maskStride)
{
    uint32_t s = 0, d = 0, m = 0;
    do {
        uint16_t count = width;
        do {
            uint16_t keep = aa1_rd(mask, m);
            aa1_wr(dest, d, (uint16_t)((aa1_rd(dest, d) & keep) | (~keep & aa1_rd(source, s))));
            m += 2;
            d += 2;
            s += 2;
        } while (--count != 0);
        s += 2 * (int32_t)(int16_t)(uint16_t)(sourceStride - width);
        d += 2 * (int32_t)(int16_t)(uint16_t)(destStride - width);
        m += 2 * (int32_t)(int16_t)(uint16_t)(maskStride - width);
    } while (--height != 0);
}
