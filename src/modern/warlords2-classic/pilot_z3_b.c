#include "pilot_z3.h"
#include "pilot_zw.h"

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
    uint8_t *rec = cities + 2 + (uint16_t)(city * 0x41);
    int16_t cost[4], n, i, k;
    if ((int8_t)rec[0x16] < 0)
        return;
    for (n = 0; n < 4; n++) {
        int16_t type = (int8_t)rec[0x16 + n], c = 0;
        const uint8_t *row;
        if (type < 0)
            break;
        row = armyTypeRow(armyTable, type);
        if (row)
            c = zSWord(row, 0x1e);
        cost[n] = (int16_t)(c < 0 ? (uint16_t)(0 - (uint16_t)c) : c);
    }
    for (i = 1; i < n; i++) {
        for (k = i; k > 0 && cost[k] < cost[k - 1]; k--) {
            int16_t t = cost[k];
            cost[k] = cost[k - 1];
            cost[k - 1] = t;
            swapPair(rec + 0x16, k);
            swapPair(rec + 0x1a, k);
            swapPair(rec + 0x1e, k);
            swapPair(rec + 0x22, k);
            swapPair(rec + 0x26, k);
        }
    }
}
