#include "pilot_dx.h"

#include "army.h"
#include "victory.h"

enum { CITY_RECORD = 65, RUIN_RECORD = 31, RUIN_BATCH = 40 };

static uint16_t word16(const uint8_t *block, uint32_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

/* 2.2.6 9d53:079c (FUN_9d53_079c): counts the production slots of city `city` that hold a type, from the city
   table of the game-state segment (4a4b:0x157d in 2.2.6, 65-byte records, slots at +0x16). cities is that table. */
int16_t w2d_countCityProductionBlocks(const uint8_t *cities, int16_t city)
{
    return w2d_countCityProduction((const W2DCityRecord *)(cities + CITY_RECORD * city));
}

/* 2.2.6 820d:04ed (FUN_820d_04ed): the index of the ruin at (x, y), or -1. The game-state segment holds the ruin
   count (4a4b:0x80f in 2.2.6) and then 31-byte ruin records with x at +0 and y at +2; ruins is the block from the
   count. The records are read into the turn model's W2DRuin a batch at a time, so any count the original walks
   is walked here too. */
int16_t w2d_getRuinAtBlocks(const uint8_t *ruins, int16_t x, int16_t y)
{
    int16_t count = (int16_t)word16(ruins, 0);
    for (int32_t first = 0; first < count; first += RUIN_BATCH) {
        W2DRuin batch[RUIN_BATCH];
        int16_t n = count - first < RUIN_BATCH ? (int16_t)(count - first) : RUIN_BATCH;
        for (int16_t i = 0; i < n; ++i) {
            uint32_t at = 2 + (uint32_t)RUIN_RECORD * (uint32_t)(first + i);
            batch[i].position.x = (int16_t)word16(ruins, at);
            batch[i].position.y = (int16_t)word16(ruins, at + 2);
            batch[i].kind = 0;
        }
        int16_t found = w2d_getRuinAt(batch, n, x, y);
        if (found >= 0)
            return (int16_t)(first + found);
    }
    return -1;
}
