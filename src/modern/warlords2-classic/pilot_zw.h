#ifndef WARLORDS2_CLASSIC_PILOT_ZW_H
#define WARLORDS2_CLASSIC_PILOT_ZW_H
#include <stdint.h>

/* Little-endian helpers for the block-form rebuilds in pilot_z*.c (blocks keep the original byte layout). */
static inline uint16_t zWord(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static inline int16_t zSWord(const uint8_t *block, uint16_t at)
{
    return (int16_t)zWord(block, at);
}

static inline void zPut(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)((uint16_t)value >> 8);
}
#endif
