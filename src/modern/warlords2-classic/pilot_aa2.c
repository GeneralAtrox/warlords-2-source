#include "pilot_aa2.h"
#include <math.h>

/* 1.02 1a8b:0ae4 (direction_between): the compass direction from (x1,y1) to (x2,y2): 0 up, 1 up-right, 2 right,
   3 down-right, 4 down, 5 down-left, 6 left, 7 up-left, 0xff when the points coincide. */
int16_t w2c_lordsDirectionBlock(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    if (x1 == x2 && y1 == y2)
        return 0xff;
    if (x1 == x2)
        return y2 < y1 ? 0 : 4;
    if (y1 == y2)
        return x2 < x1 ? 6 : 2;
    if (x1 <= x2)
        return y2 < y1 ? 1 : 3;
    return y2 < y1 ? 7 : 5;
}

/* 1.02 2012:1199 (map_distance_impl): the straight-line distance, the square root of dx*dx+dy*dy cut to a whole
   number (the original's x87 code, fsqrt then a truncating __ftol). The differences are taken in 16 bits. */
int16_t w2c_lordsDistanceBlock(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int16_t dx = (int16_t)(x1 - x2), dy = (int16_t)(y1 - y2);
    double ax = (double)(int16_t)(dx < 0 ? -dx : dx), ay = (double)(int16_t)(dy < 0 ? -dy : dy);
    double sum = ay * ay + ax * ax;
    return (int16_t)(int32_t)sqrt(sum);
}

/* 1.02 1a8b:0d1a (sea_change_spend_moves): over the eight selected-army far pointers (ds:0x5e3e, 4 bytes each, from
   the last down), clears the movement byte (+7) of each army whose 0x1000 flag (+0xc) is set when the sea-change
   mode (ds:0x5dc4) is 1, or clear when it is 2. */
void w2c_spendSeaChangeMovesBlock(const uint8_t *selection, const uint8_t *seaChange, uint8_t *armies)
{
    for (int i = 7; i >= 0; i--) {
        const uint8_t *cell = selection + i * 4;
        if (aa2_far_null(cell))
            continue;
        uint16_t mode = aa2_word(seaChange, 0);
        uint8_t *army = aa2_army(armies, cell);
        int flagged = (aa2_word(army, 0xc) & 0x1000) != 0;
        if ((mode == 1 && flagged) || (mode == 2 && !flagged))
            army[7] = 0;
    }
}

/* 1.02 1b62:01a7 (find_army_and_clear_empty_tile_flags): the army record (as its offset in the armies segment,
   0x8880 + 22 * index) of the lowest-index army standing on (x,y), or 0 when none does; then the tile's two flag
   bits 0x1000 and 0x2000 (bits 4 and 5 of the high byte of its word in the tile map, 224 bytes a row) are cleared. */
uint16_t w2c_updateVacatedTileBlock(int16_t x, int16_t y, uint8_t *tiles, const uint8_t *armyCount,
                                    const uint8_t *armies)
{
    uint16_t found = 0;
    int16_t seen = 0;
    int16_t i = (int16_t)aa2_word(armyCount, 0);

    while (i-- != 0) {
        const uint8_t *army = armies + i * 0x16;
        if ((int16_t)aa2_word(army, 0) == x && (int16_t)aa2_word(army, 2) == y) {
            seen++;
            found = (uint16_t)(AA2_ARMY_BASE + i * 0x16);
        }
    }
    if (seen == 0) {
        uint16_t at = (uint16_t)(y * 0xe0 + x * 2 + 1);
        tiles[at] &= 0xef;
        tiles[at] &= 0xdf;
    }
    return found;
}

/* 1.02 1b62:0d85 (clear_single_member_army_groups): army group ids 2..254 (byte +0x11 of the 22-byte record) that
   exactly one on-map (x >= 0) army of the current side (3c04:0x110, against owner byte +5) uses are cleared to 0. */
void w2c_clearSingleArmyGroupsBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies)
{
    int16_t members[255];
    int16_t current = (int16_t)aa2_word(side, 0);

    for (int g = 2; g < 0xff; g++)
        members[g] = 0;
    for (int16_t i = (int16_t)aa2_word(armyCount, 0); i-- != 0;) {
        const uint8_t *army = armies + i * 0x16;
        if ((int8_t)army[5] == current && (int16_t)aa2_word(army, 0) >= 0 && army[0x11] >= 2)
            members[army[0x11]]++;
    }
    for (int g = 2; g < 0xff; g++) {
        if (members[g] != 1)
            continue;
        for (int16_t i = (int16_t)aa2_word(armyCount, 0); i-- != 0;) {
            uint8_t *army = armies + i * 0x16;
            if ((int8_t)army[5] == current && (int16_t)aa2_word(army, 0) >= 0 && army[0x11] == g)
                army[0x11] = 0;
        }
    }
}

/* 1.02 1c8c:07fa (selected_units_can_fly): whether the chosen armies (far pointer cells in `pointers`, taken where
   the matching word of `included` is non-zero, `count` of them) can cross water: 1 when a hero (type 0x1c) carries
   a flight item (hero_flight_items, 66d4:08b4), or when every one flies (unit table ds:0x45c4, 6 bytes a type, first
   byte the flight flag) without being marked 0x1000, or when every non-hero flies and at least one unmarked unit does. */
int16_t w2c_armyGroupCanFlyBlock(const uint8_t *pointers, const uint8_t *included, int16_t count,
                                 const uint8_t *traits, uint8_t *armies)
{
    int all = 1, nonHeroes = 1, flyer = 0, heroFlight = 0;

    for (int16_t i = 0; i < count; i++) {
        if (aa2_far_null(pointers + i * 4) || aa2_word(included, (uint16_t)(i * 2)) == 0)
            continue;
        uint8_t *army = aa2_army(armies, pointers + i * 4);
        int type = (int8_t)army[4];
        int marked = (aa2_word(army, 0xc) & 0x1000) != 0;
        if (type == 0x1c && W2C_CALL(w2c_heroFlightItemsBlocks)(army) != 0)
            heroFlight = 1;
        if (traits[type * 6] == 0 || marked)
            all = 0;
        if (type != 0x1c && traits[type * 6] == 0)
            nonHeroes = 0;
        if (traits[type * 6] != 0 && !marked)
            flyer = 1;
    }
    return heroFlight || all || (nonHeroes && flyer) ? 1 : 0;
}
