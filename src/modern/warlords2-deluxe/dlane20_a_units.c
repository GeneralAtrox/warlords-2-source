#include "dlane20_a.h"

#include <string.h>

/* The unit table (Deluxe 2.2.4, segment 9d28): 29 records of 62 bytes reached through the far pointer ds:0x2406,
   loaded by 9d28:1138 and released by the empty 9d28:12d6 around every use. Records are found by the type word
   at +0; the first match wins. */

enum { LISTED_RECORDS = 28, LISTED_MAX = 20, NAME_ADDRESS = 0x8dca, DATA_SEGMENT = 0x4573 };

static const uint8_t *unit_at(const uint8_t *units, int16_t index)
{
    return units + (int16_t)(index * L20A_UNIT_SIZE);
}

/* 2.2.4 9d28:12e9: the buy dialog's popup for the position-th listed unit (cost not negative, at most 20 of the
   first 28 records); when the list is shorter the position itself is taken as the record. */
void w2d_popupListedArmyType(int16_t position, int16_t x, int16_t y, const uint8_t *units)
{
    int16_t index = position;
    int16_t listed = 0;
    W2D_CALL(w2d_l20_a_lockUnits)();
    for (int16_t i = 0; i < LISTED_RECORDS; ++i) {
        if (l20a_rd16(unit_at(units, i), L20A_UNIT_COST) < 0 || listed >= LISTED_MAX)
            continue;
        if (listed == position) {
            index = i;
            break;
        }
        ++listed;
    }
    const uint8_t *unit = unit_at(units, index);
    W2D_CALL(w2d_l20_a_popupBody)(l20a_rd16(unit, 0), l20a_rd16(unit, L20A_UNIT_TURNS),
                                  l20a_rd16(unit, L20A_UNIT_STRENGTH), l20a_rd16(unit, L20A_UNIT_UPKEEP),
                                  l20a_rd16(unit, L20A_UNIT_MOVES), x, y);
    W2D_CALL(w2d_l20_a_unlockUnits)();
}

static int16_t find_type(const uint8_t *units, int16_t type)
{
    int16_t i = 0;
    while (i < L20A_UNIT_COUNT && l20a_rd16(unit_at(units, i), 0) != type)
        ++i;
    return i;
}

/* 2.2.4 9d28:149d: a unit type's cost, time, strength, upkeep and moves; answers the record's index, 29 when no
   record has the type (the outputs are then left alone). */
int16_t w2d_lookupArmyTypeCost(int16_t type, int16_t *turns, int16_t *strength, int16_t *upkeep, int16_t *cost,
                               int16_t *moves, const uint8_t *units)
{
    W2D_CALL(w2d_l20_a_lockUnits)();
    int16_t index = find_type(units, type);
    if (index < L20A_UNIT_COUNT) {
        const uint8_t *unit = unit_at(units, index);
        *cost = l20a_rd16(unit, L20A_UNIT_COST);
        *turns = l20a_rd16(unit, L20A_UNIT_TURNS);
        *strength = l20a_rd16(unit, L20A_UNIT_STRENGTH);
        *upkeep = l20a_rd16(unit, L20A_UNIT_UPKEEP);
        *moves = l20a_rd16(unit, L20A_UNIT_MOVES);
    }
    W2D_CALL(w2d_l20_a_unlockUnits)();
    return index;
}

/* 2.2.4 9d28:153c: a unit type's time, strength, upkeep and moves (left alone when no record has the type). */
void w2d_lookupArmyTypeStats(int16_t type, int16_t *turns, int16_t *strength, int16_t *upkeep, int16_t *moves,
                             const uint8_t *units)
{
    W2D_CALL(w2d_l20_a_lockUnits)();
    int16_t index = find_type(units, type);
    if (index < L20A_UNIT_COUNT) {
        const uint8_t *unit = unit_at(units, index);
        *turns = l20a_rd16(unit, L20A_UNIT_TURNS);
        *strength = l20a_rd16(unit, L20A_UNIT_STRENGTH);
        *upkeep = l20a_rd16(unit, L20A_UNIT_UPKEEP);
        *moves = l20a_rd16(unit, L20A_UNIT_MOVES);
    }
    W2D_CALL(w2d_l20_a_unlockUnits)();
}

/* 2.2.4 9d28:15c0: copies a unit type's whole 62-byte record (left alone when no record has the type). */
void w2d_copyArmyTypeRecord(int16_t type, uint8_t *record, const uint8_t *units)
{
    W2D_CALL(w2d_l20_a_lockUnits)();
    int16_t index = find_type(units, type);
    if (index < L20A_UNIT_COUNT)
        memcpy(record, unit_at(units, index), L20A_UNIT_SIZE);
    W2D_CALL(w2d_l20_a_unlockUnits)();
}

/* 2.2.4 9d28:160e: copies a unit type's name into the text buffer ds:0x8dca and answers that buffer's far
   address, whether or not a record has the type. */
uint32_t w2d_armyTypeName(int16_t type, uint8_t *name, const uint8_t *units)
{
    W2D_CALL(w2d_l20_a_lockUnits)();
    int16_t index = find_type(units, type);
    if (index < L20A_UNIT_COUNT) {
        const uint8_t *from = unit_at(units, index) + L20A_UNIT_NAME;
        size_t k = 0;
        do
            name[k] = from[k];
        while (from[k++] != 0);
    }
    W2D_CALL(w2d_l20_a_unlockUnits)();
    return (uint32_t)DATA_SEGMENT << 16 | NAME_ADDRESS;
}
