#include "pilot_z3.h"
#include "pilot_zw.h"
#include "image_bridge_g1.h"
#include "startup.h"

static const uint8_t *armyTypeRow(const uint8_t *table, int16_t type)
{
    int16_t i;
    for (i = 0; i < 0x1d; i++) {
        if (zWord(table, (uint16_t)(i * 0x3e)) == (uint16_t)type)
            return table + i * 0x3e;
    }
    return 0;
}

static void swapPair(uint8_t *a, int16_t at)
{
    uint8_t t = a[at];
    a[at] = a[at - 1];
    a[at - 1] = t;
}

/* 1.02 7087:1544 (sort_city_production_by_cost): city's four production slots (signed bytes +0x16..+0x19, -1 ends
   the list; nothing happens when the first is negative) are insertion-sorted by the absolute value of the type's
   cost word (+0x1e of its 0x3e-byte row in the army type table, 29 rows, found by the row's first word). Each swap
   moves the four-byte columns at +0x16, +0x1a, +0x1e, +0x22 and +0x26 together. */
void w2c_sortCityProductionBlock(int16_t city, uint8_t *cities, const uint8_t *armyTable)
{
    W2cBridge *b = w2c_bridgeReset();
    w2c_bridgeCitiesIn(b, cities);
    w2c_sortCityProduction(&b->production[city], armyTable);
    w2c_bridgeCitiesOut(b, cities);
}
