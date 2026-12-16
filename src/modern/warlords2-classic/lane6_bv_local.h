#ifndef WARLORDS2_CLASSIC_LANE6_BV_LOCAL_H
#define WARLORDS2_CLASSIC_LANE6_BV_LOCAL_H

#include "lane6_calls.h"
#include "lane6_city.h"

/* Shared by lane6_buy_draw.c, lane6_vector.c and lane6_combat2.c (WARLORD2.EXE 1.02).
 * The city dialog state (ds:0xe86) also holds the vectoring step at +0xe. The army-type table has 62-byte records:
 * the type, its stats at +0x16..+0x1c and its cost at +0x1e; a record with a negative cost is not for sale. */
enum { L6BV_VEC_STEP = 0xe, L6BV_RECORD = 0x3e, L6BV_RECORDS = 28, L6BV_COST = 0x1e };
enum { L6BV_CITY_DEFENCE = 0x14, L6BV_CITY_X = 0, L6BV_CITY_Y = 2, L6BV_SLOTS = 4 };

/* The cities' record at a place in the table and a byte in it. */
static inline const uint8_t *l6bv_city(const uint8_t *cities, int city)
{
    return cities + 65 * city;
}

/* The scenario's far values for the side's and the city's names, as the original passes them to sprintf. */
#define L6BV_SIDE_NAME(side) L6_SCENARIO(20 * (side))
#define L6BV_CITY_NAME(city) L6_SCENARIO(0x1581 + 65 * (city))

#endif
