#include "pilot_aa3.h"

/* The looting decisions run as the original (563e:1864, 563e:199c, 563e:1a2a); their live forms are
   w2c_computerRazeCity, w2c_computerSackCity and w2c_computerPillageCity. */
W2C_CALLEE_HOOK(int16_t, w2c_computerRazeCityBlocksaa3, (int16_t city, int16_t anyNeighbours))
W2C_CALLEE_HOOK(void, w2c_computerSackCityBlocksaa3, (int16_t city))
W2C_CALLEE_HOOK(void, w2c_computerPillageCityBlocksaa3, (int16_t city))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

#define FIELD(group, at) ((uint16_t)((group) * 0x5c + (at)))

/* The tile at (x, y) is a word at tiles + y * 0xe0 + x * 2 whose low byte indexes the class table (3c04:0x710);
   class 10 marks a city square. Army records are 0x16 bytes from 2e1d:0x8880 (x +0, y +2, owner byte +5). */
static int is_city_square(const uint8_t *tiles, const uint8_t *classes, int16_t x, int16_t y)
{
    return classes[tiles[(uint16_t)(y * 0xe0 + x * 2)]] == 10;
}

/* 1.02 563e:0f1b (attack_city_and_resolve_capture): marches the stack in `list` (army indices, -1 empty) on `city`.
   First, when the leading army is not looking at a city square, the nearest target of the group (+0x25a) that
   is a city square replaces `city`. Then repeatedly: armies of other sides leave the list, the list is ordered
   for the city (623c:0ae7) and moved (1a8b:0001, from the leader's words +0x12/+0x14). A result of 1 refocuses
   the screen (5ca7:0000) and ends with 3. After the move 563e:1251 runs; with the city not taken, or already
   ours, the result is 3; with it taken, plan flags (+0x2a6 bit 0, 1, 2) choose raze (563e:1864, repeated at its
   new city), sack (199c) or pillage (1a2a) unless the city is the side's capital square (sides + 0xe, +0x10);
   then 563e:134c runs and the result is 1. */
int16_t w2c_marchAssaultRosterBlock(int16_t group, int16_t *list, int16_t city, const uint8_t *side,
                                    uint8_t *cities, uint8_t *sides, uint8_t *income, uint8_t *msg,
                                    const uint8_t *text, uint8_t *ai, const uint8_t *table, const uint8_t *tiles,
                                    const uint8_t *classes, const uint8_t *armies, uint8_t **leader)
{
    int16_t current = (int16_t)word16(side, 0);
    (void)msg; /* the looting decisions, run as the original, reach these through its own globals */
    (void)text;
    (void)income;
    if (list[0] != -1 &&
        !is_city_square(tiles, classes, (int16_t)word16(cities, (uint16_t)(city * 0x41)),
                        (int16_t)word16(cities, (uint16_t)(city * 0x41 + 2)))) {
        int16_t bestDistance = 1000, best = -1;
        for (int i = 0; i < 6; ++i) {
            int16_t target = (int16_t)word16(ai, FIELD(group, 0x25a + i * 2));
            if (target == -1)
                continue;
            int16_t tx = (int16_t)word16(cities, (uint16_t)(target * 0x41)), ty = (int16_t)word16(cities, (uint16_t)(target * 0x41 + 2));
            int16_t distance = W2C_CALL(w2c_mapDistanceBlocksaa3)((int16_t)word16(armies, (uint16_t)(list[0] * 0x16)),
                                                                  (int16_t)word16(armies, (uint16_t)(list[0] * 0x16 + 2)), tx, ty);
            if (distance < bestDistance && is_city_square(tiles, classes, tx, ty)) {
                best = target;
                bestDistance = distance;
            }
        }
        if (best != -1)
            city = best;
    }
    for (;;) {
        int16_t targets = 0;
        for (int i = 0; i < 6; ++i)
            if (word16(ai, FIELD(group, 0x25a + i * 2)) != 0xffff)
                ++targets;
        for (int i = 0; i < 8; ++i)
            if (list[i] != -1 && (int16_t)(int8_t)armies[list[i] * 0x16 + 5] != current)
                list[i] = -1;
        int16_t before = (int16_t)(int8_t)cities[city * 0x41 + 0x15];
        W2C_CALL(w2c_listStackBlocksaa3)((uint8_t *)list, 1, city, 0);
        int16_t moved = W2C_CALL(w2c_moveStackToBlocksaa3)((int16_t)word16(*leader, 0x12), (int16_t)word16(*leader, 0x14), 0);
        if (moved == 1) {
            W2C_CALL(w2c_screenFocusBlocksaa3)(1);
            W2C_CALL(w2c_assaultAfterMarchBlocksaa3)(group);
            return 3;
        }
        W2C_CALL(w2c_assaultAfterMarchBlocksaa3)(group);
        if ((int16_t)(int8_t)cities[city * 0x41 + 0x15] != current || current == before)
            return 3;
        int home = word16(cities, (uint16_t)(city * 0x41)) == word16(sides, (uint16_t)(current * 0x14 + 0xe)) &&
                   word16(cities, (uint16_t)(city * 0x41 + 2)) == word16(sides, (uint16_t)(current * 0x14 + 0x10));
        uint16_t flags = word16(ai, FIELD(group, 0x2a6));
        if (!home && targets > 1 && (flags & 1)) {
            city = W2C_CALL(w2c_computerRazeCityBlocksaa3)(city, 0);
            if (city != -1)
                continue;
            return 1;
        }
        if (!home && (flags & 2))
            W2C_CALL(w2c_computerSackCityBlocksaa3)(city);
        else if (!home && (flags & 4))
            W2C_CALL(w2c_computerPillageCityBlocksaa3)(city);
        w2c_trackAssaultCaptureBlock(group, city, cities, ai, table);
        return 1;
    }
}
