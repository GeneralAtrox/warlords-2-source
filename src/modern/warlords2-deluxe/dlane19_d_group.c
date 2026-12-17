#include "dlane19_d.h"

/* Helpers of the group movement setup of Deluxe 2.2.4 (segment 9789, called from aeed:0b00). The group is an array
   of far pointers to 22-byte army records in the army table at 2dc1:0x8880; a parallel byte array says which
   entries take part. Record fields: type +4 (signed byte), movement points +7 (signed byte), flags +0xc (0x1000
   is embarked). Unit attribute byte 0 (6 bytes per type from ds:0x8160) is non-zero for fliers. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

enum { ARMY_TABLE = 0x8880, ARMY_TYPE = 4, ARMY_MOVEMENT = 7, ARMY_FLAGS = 0xc, FLAG_EMBARKED = 0x1000 };
enum { TYPE_HERO = 28, ATTRIBUTE_SIZE = 6, START_POINTS = 100 };

static uint16_t rd16(const uint8_t *block, int at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

/* 2.2.4 9789:0a63: 1 when the selected armies move as fliers: a hero outside a boat that carries a flight item, or
   fliers only, or fliers and heroes with at least one flier free of boats. */
uint8_t w2d_groupCanFly(const uint8_t *ptrs, const uint8_t *selected, int16_t count, const uint8_t *attrs,
                        const uint8_t *armies)
{
    uint8_t result = 0, all_fly = 1, hero_or_wings = 1, free_wings = 0, flying_item = 0;
    for (int16_t i = 0; i < count; ++i) {
        const uint16_t offset = rd16(ptrs, 4 * i), segment = rd16(ptrs, 4 * i + 2);
        if (!(offset | segment) || !selected[i])
            continue;
        const uint8_t *army = armies + (uint16_t)(offset - ARMY_TABLE);
        const int16_t type = (int8_t)army[ARMY_TYPE];
        const uint16_t embarked = rd16(army, ARMY_FLAGS) & FLAG_EMBARKED;
        const uint8_t flier = attrs[type * ATTRIBUTE_SIZE];
        if (type == TYPE_HERO && !embarked && W2D_CALL(w2d_l19_d_flightItems)(FAR(segment, offset)))
            flying_item = 1;
        if (!flier || embarked)
            all_fly = 0;
        if (type != TYPE_HERO && !flier)
            hero_or_wings = 0;
        if (embarked)
            hero_or_wings = 0;
        if (flier && !embarked)
            free_wings = 1;
    }
    if (flying_item || all_fly || (hero_or_wings && free_wings))
        result = 1;
    return result;
}

/* 2.2.4 9789:0b85: the fewest movement points among the selected armies (100 when none), kept at ds:0x7fea. */
void w2d_groupMinMovement(const uint8_t *ptrs, const uint8_t *selected, int16_t count, const uint8_t *armies,
                          uint8_t *minimum)
{
    int16_t least = START_POINTS;
    for (int16_t i = 0; i < count; ++i) {
        if (!selected[i])
            continue;
        const uint8_t *army = armies + (uint16_t)(rd16(ptrs, 4 * i) - ARMY_TABLE);
        const int16_t points = (int8_t)army[ARMY_MOVEMENT];
        if (points < least)
            least = points;
    }
    minimum[0] = (uint8_t)least;
    minimum[1] = (uint8_t)((uint16_t)least >> 8);
}
