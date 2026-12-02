#include "random.h"

void w2c_srand(W2cRandom *r, uint16_t seed)
{
    r->state = seed;
}

int16_t w2c_rand(W2cRandom *r)
{
    r->state = r->state * 0x015a4e35UL + 1;
    return (int16_t)((r->state >> 16) & 32767);
}

int16_t w2c_dice(W2cRandom *r, int16_t count, int16_t faces, int16_t adjustment)
{
    if (!faces)
        return adjustment;
    int16_t result = adjustment;
    for (int i = 0; i < count; ++i) {
        int32_t product = (int32_t)w2c_rand(r) * faces;
        int16_t rolled = (int16_t)((product + 32767L) / 32767L);
        result = (int16_t)((uint16_t)result + (uint16_t)rolled);
    }
    int16_t lower = (int16_t)((uint16_t)count + (uint16_t)adjustment);
    int16_t upper = (int16_t)((uint32_t)(uint16_t)count * (uint16_t)faces + (uint16_t)adjustment);
    if (result < lower)
        return lower;
    if (result > upper)
        return upper;
    return result;
}
