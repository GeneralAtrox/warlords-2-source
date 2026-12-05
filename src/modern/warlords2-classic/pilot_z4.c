#include <stddef.h>
#include <string.h>

#include "pilot_z4.h"
#include "pilot_zw.h"

/* 57ea:01f6 (ai_neutral_neighbours) runs as the original: fills buf (6 bytes) with the city's neutral
   neighbour ids (255 where none) and returns how many. The second buffer is always null here. */
W2C_CALLEE_HOOK(int16_t, w2c_neutralNeighboursBlocks, (int16_t city, uint8_t *buf, uint8_t *buf2))
/* 623c:0f10 (vector_city_to): points the city's production at the destination city. */
W2C_CALLEE_HOOK(void, w2c_vectorCityToBlocks, (int16_t city, int16_t dest))
/* 8065:225b (game_turn): the turn counter, at least 1 (hook defined in pilot_r.c). */
W2C_CALLEE(int16_t, w2c_gameTurnNumberBlocks, (void));

#define CITY(i) ((uint16_t)(2 + (uint16_t)((i) * 0x41)))
#define OWNER(cities, i) ((int8_t)(cities)[(uint16_t)(CITY(i) + 0x15)])

/* The neighbour call with its result buffer held in the spare scratch bytes, which are restored afterwards. */
static int16_t neighbours(int16_t city, uint8_t *scratch, uint8_t out[6])
{
    uint8_t keep[6];
    int16_t n;
    memcpy(keep, scratch, 6);
    n = W2C_CALL(w2c_neutralNeighboursBlocks)(city, scratch, NULL);
    memcpy(out, scratch, 6);
    memcpy(scratch, keep, 6);
    return n;
}

/* The terrain class of the tile under a city (the word at y * 0xe0 + x * 2 in the tile block). */
static uint8_t cityTerrainClass(const uint8_t *cities, uint16_t i, const uint8_t *terrain, const uint8_t *classes)
{
    uint16_t at = (uint16_t)((uint16_t)(zSWord(cities, (uint16_t)(CITY(i) + 2)) * 0xe0) +
                             (uint16_t)(zWord(cities, CITY(i)) << 1));
    return classes[terrain[at]];
}

/* 1.02 59bf:0b95 (ai_update_city_visibility): if any map flag byte in the 4x4 tiles from (x-1, y-1) has bit 5
   set, the city's hidden bit (bit 0 of its flag byte at ai+0x11e) is cleared. */
void w2c_checkCitySeenBlock(int16_t city, const uint8_t *cities, const uint8_t *seen, uint8_t *ai)
{
    int16_t x = zSWord(cities, CITY(city)), y = zSWord(cities, (uint16_t)(CITY(city) + 2));
    int16_t dx, cy;
    int found = 0;
    for (dx = (int16_t)(x - 1); (int16_t)(x + 2) >= dx; dx++)
        for (cy = (int16_t)(y - 1); (int16_t)(y + 2) >= cy; cy++)
            if ((seen[(uint16_t)(cy * 0x70 + dx)] >> 5) & 1)
                found = 1;
    if (found)
        ai[(uint16_t)(city + 0x11e)] &= 0xfe;
}

/* 1.02 59bf:0b55 (ai_recheck_city_visibility): when the word at 3c04:0x124 is set, runs the visibility check
   on every city whose flag bit 0 is set, last city first. */
void w2c_clearSeenCityFlagsBlock(const uint8_t *enabled, const uint8_t *cities, const uint8_t *seen, uint8_t *ai)
{
    uint16_t i;
    if (zWord(enabled, 0) == 0)
        return;
    i = zWord(cities, 0);
    while (i-- != 0)
        if (ai[(uint16_t)(i + 0x11e)] & 1)
            w2c_checkCitySeenBlock((int16_t)i, cities, seen, ai);
}

/* 1.02 59bf:09cf (ai_mark_flier_cities): for every city on terrain class 10, bit 1 of its flag byte is set
   when one of its first four production slots holds a unit type whose first table byte is not zero, else cleared. */
void w2c_markFlyingCitiesBlock(const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                               const uint8_t *unitTable, uint8_t *ai)
{
    uint16_t i = zWord(cities, 0);
    while (i-- != 0) {
        int16_t k, any = 0;
        if (cityTerrainClass(cities, i, terrain, classes) != 0xa)
            continue;
        ai[(uint16_t)(i + 0x11e)] &= 0xfd;
        for (k = 3; k >= 0; k--) {
            int16_t slot = (int8_t)cities[(uint16_t)((uint16_t)(i * 0x41) + k + 0x18)];
            if (slot != -1 && unitTable[(uint16_t)(slot * 6)] != 0)
                any = 1;
        }
        if (any)
            ai[(uint16_t)(i + 0x11e)] |= 2;
    }
}

/* 1.02 57ea:02ff (update_neutral_city_status): for each city of the current side in state 3, when it has
   neutral neighbours and none of them is still hidden (flag bit 0 clear), its state becomes 2. */
void w2c_reviewHiddenProductionBlock(const uint8_t *side, const uint8_t *cities, uint8_t *ai, uint8_t *scratch)
{
    uint16_t i = zWord(cities, 0);
    while (i-- != 0) {
        uint8_t nb[6];
        int16_t k, hidden = 0;
        if ((uint8_t)cities[(uint16_t)(CITY(i) + 0x15)] != side[0])
            continue;
        if (ai[(uint16_t)(i + 0x56)] != 3)
            continue;
        if (neighbours((int16_t)i, scratch, nb) == 0)
            continue;
        for (k = 5; k >= 0; k--) {
            uint16_t id = nb[k];
            if (id == 0xff)
                continue;
            if (cities[(uint16_t)(CITY(id) + 0x15)] == 0xf && !(ai[(uint16_t)(id + 0x11e)] & 1))
                hidden = 1;
        }
        if (!hidden)
            ai[(uint16_t)(i + 0x56)] = 2;
    }
}

/* 1.02 59bf:0c1c (ai_phase_update_hide): re-checks which cities are still hidden, then a city in state 2 goes
   to state 3 as soon as one of its neutral neighbours has flag bit 0 clear. */
void w2c_updateHiddenCityPlansBlock(const uint8_t *enabled, const uint8_t *cities, const uint8_t *seen, uint8_t *ai,
                                    uint8_t *scratch)
{
    uint16_t i;
    w2c_clearSeenCityFlagsBlock(enabled, cities, seen, ai);
    i = zWord(cities, 0);
    while (i-- != 0) {
        uint8_t nb[6];
        int16_t k;
        if (ai[(uint16_t)(i + 0x56)] != 2)
            continue;
        neighbours((int16_t)i, scratch, nb);
        for (k = 5; k >= 0; k--) {
            uint16_t id = nb[k];
            if (id == 0xff)
                continue;
            if (!(ai[(uint16_t)(id + 0x11e)] & 1)) {
                ai[(uint16_t)(i + 0x56)] = 3;
                break;
            }
        }
    }
}

/* 1.02 59bf:0000 (ai_phase_evaluate): refreshes the flier and hidden flags, zeroes the counters (ai words +2,
   +4, +6, +8), then classes every city: off class 10 it has no plan; a city of another side (seen if flag bit 0)
   counts in +8, +6 (neutral, owner 15) or +4 and loses its plan; one of `side` counts in +2, bumps its byte at
   +0xba and starts at plan 1 when it had none. If the side has cities: state 8 becomes 0xb while hidden
   enemies exist, fewer than five of +0x24 and a flier flag; state 1 becomes 3 or 5 by the neighbour count.
   Word +0 counts the passes. */
void w2c_evaluateComputerCitiesBlock(int16_t side, const uint8_t *enabled, const uint8_t *cities,
                                     const uint8_t *terrain, const uint8_t *classes, const uint8_t *unitTable,
                                     const uint8_t *seen, uint8_t *ai)
{
    uint16_t i;
    w2c_markFlyingCitiesBlock(cities, terrain, classes, unitTable, ai);
    w2c_clearSeenCityFlagsBlock(enabled, cities, seen, ai);
    zPut(ai, 8, 0);
    zPut(ai, 6, 0);
    zPut(ai, 4, 0);
    zPut(ai, 2, 0);
    i = zWord(cities, 0);
    while (i-- != 0) {
        if (cityTerrainClass(cities, i, terrain, classes) != 0xa) {
            ai[(uint16_t)(i + 0x56)] = 0;
            ai[(uint16_t)(i + 0xba)] = 0;
            continue;
        }
        if (OWNER(cities, i) != side) {
            if (ai[(uint16_t)(i + 0x11e)] & 1)
                zPut(ai, 8, (int16_t)(zWord(ai, 8) + 1));
            ai[(uint16_t)(i + 0x56)] = 0;
            ai[(uint16_t)(i + 0xba)] = 0;
            if (cities[(uint16_t)(CITY(i) + 0x15)] == 0xf)
                zPut(ai, 6, (int16_t)(zWord(ai, 6) + 1));
            else
                zPut(ai, 4, (int16_t)(zWord(ai, 4) + 1));
            continue;
        }
        zPut(ai, 2, (int16_t)(zWord(ai, 2) + 1));
        ai[(uint16_t)(i + 0xba)]++;
        if (ai[(uint16_t)(i + 0x56)] == 0)
            ai[(uint16_t)(i + 0x56)] = 1;
    }
    if (zWord(ai, 2) == 0)
        return;
    i = zWord(cities, 0);
    while (i-- != 0) {
        if (ai[(uint16_t)(i + 0x56)] == 8 && zWord(ai, 8) != 0 && zSWord(ai, 0x24) < 5 &&
            (ai[(uint16_t)(i + 0x11e)] & 2))
            ai[(uint16_t)(i + 0x56)] = 0xb;
        if (ai[(uint16_t)(i + 0x56)] == 1)
            ai[(uint16_t)(i + 0x56)] = W2C_CALL(w2c_neutralNeighboursBlocks)((int16_t)i, NULL, NULL) ? 3 : 5;
    }
    zPut(ai, 0, (int16_t)(zWord(ai, 0) + 1));
}

/* 1.02 5db9:0386 (ai_turn_setup): stores ai word +0x38 in the per-side table (ds:0x40f2), then for each city of
   the current side: state 0xd or 0xb becomes 4 (turn below 5) or 8; when both words 0x128 and 0x124 are set the
   turn number picks 0xd (turn 1) or 0xb (turn 2); flag bit 2 is cleared. */
void w2c_prepareComputerCitiesBlock(const uint8_t *side, const uint8_t *enabled, const uint8_t *enabled2,
                                    const uint8_t *cities, uint8_t *ai, uint8_t *turnTable)
{
    uint16_t i;
    zPut(turnTable, (uint16_t)(zWord(side, 0) << 1), zSWord(ai, 0x38));
    i = zWord(cities, 0);
    while (i-- != 0) {
        if (OWNER(cities, i) != zSWord(side, 0))
            continue;
        if (ai[(uint16_t)(i + 0x56)] == 0xd || ai[(uint16_t)(i + 0x56)] == 0xb)
            ai[(uint16_t)(i + 0x56)] = W2C_CALL(w2c_gameTurnNumberBlocks)() < 5 ? 4 : 8;
        if (zWord(enabled2, 0) != 0 && zWord(enabled, 0) != 0) {
            if (W2C_CALL(w2c_gameTurnNumberBlocks)() == 1)
                ai[(uint16_t)(i + 0x56)] = 0xd;
            else if (W2C_CALL(w2c_gameTurnNumberBlocks)() < 3)
                ai[(uint16_t)(i + 0x56)] = 0xb;
        }
        ai[(uint16_t)(i + 0x11e)] &= 0xfb;
    }
}

/* 1.02 5db9:085f (ai_vectoring): for each plan record (0x5c bytes from ai+0x24c, count at +0x24a) that is in
   use and whose destination city (+0x250) belongs to the current side: the destination goes to state 7 and every
   one of the record's four cities (+0x252..) in state 6 is vectored to it. */
void w2c_vectorPlanProductionBlock(const uint8_t *side, const uint8_t *cities, uint8_t *ai)
{
    uint16_t i = zWord(ai, 0x24a);
    while (i-- != 0) {
        uint16_t rec = (uint16_t)(i * 0x5c);
        int16_t dest, k;
        if (zWord(ai, (uint16_t)(rec + 0x24c)) == 0)
            continue;
        dest = zSWord(ai, (uint16_t)(rec + 0x250));
        if (dest == -1)
            continue;
        if (OWNER(cities, dest) != zSWord(side, 0))
            continue;
        ai[(uint16_t)(dest + 0x56)] = 7;
        for (k = 3; k >= 0; k--) {
            int16_t city = zSWord(ai, (uint16_t)(rec + 0x252 + k * 2));
            if (city == -1)
                continue;
            if (ai[(uint16_t)(city + 0x56)] == 6)
                W2C_CALL(w2c_vectorCityToBlocks)(city, dest);
        }
    }
}
