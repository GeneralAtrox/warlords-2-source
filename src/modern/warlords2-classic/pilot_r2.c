#include "pilot_r.h"

#include <stdio.h>
#include <string.h>

#include "pilot_a.h"
#include "pilot_d.h"
#include "pilot_g.h"
#include "pilot_i.h"
#include "pilot_l.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 7563:0000 (hero_offer_check): decides whether the current side is offered a hero now and where. out is the
   word block at ds:0x44e6 (+0 the side holds a hero army, +2 y, +4 x, +6 the city), roll the word at ds:0x1110. On turn 1
   the offer is at the side's start point (side records of 0x14 bytes at 3c04:0x185: gold +0, x +4, y +6). Later it
   needs fewer than 40 hero armies (type byte 0x1c, record +4) and fewer of the side's own than 5 (6 with 40 cities),
   gold at least dice(1,400,300) (dice(1,600,1000) when the side already has one), dice(1,30) of 6 or less, and then
   takes the dice(1, side's city count)-th city of the side: the human side gets it, a computer side asks
   ai_hero_city (5db9:0919). Returns 1 when an offer is made. */
int16_t w2c_heroOfferCheck(W2cRandom *r, const uint8_t *blocked, const uint8_t *currentSide,
                           const uint8_t *armyCount, const uint8_t *sides, const uint8_t *armies,
                           const uint8_t *cityCount, const uint8_t *cities, const uint8_t *cityCounts,
                           uint8_t *roll, uint8_t *out, const uint8_t *sideTypes, const uint8_t *humanOverride,
                           const uint8_t *kinds)
{
    int16_t heroes = 0, own = 0, limit = 5;
    uint16_t side = word16(currentSide, 0);
    uint16_t record = (uint16_t)(side * 0x14);
    put16(roll, 0, 0);
    if (word16(blocked, 0) != 0)
        return 0;
    if (W2C_CALL(w2c_gameTurnNumberBlocks)() == 1) {
        put16(out, 4, word16(sides, (uint16_t)(record + 4)));
        put16(out, 2, word16(sides, (uint16_t)(record + 6)));
        put16(out, 6, (uint16_t)W2C_CALL(w2c_cityAtTileBlocks)((int16_t)word16(out, 4), (int16_t)word16(out, 2)));
        return 1;
    }
    W2C_CALL(w2c_countCitiesOwnedBlocks)();
    if ((int16_t)word16(cityCounts, (uint16_t)(side * 2)) >= 0x28)
        limit = 6;
    put16(out, 0, 0);
    for (uint16_t n = word16(armyCount, 0); n != 0;) {
        const uint8_t *army = armies + (uint16_t)(--n * 0x16);
        if (army[4] != 0x1c)
            continue;
        heroes++;
        if (army[5] == currentSide[0]) {
            put16(out, 0, 1);
            own++;
        }
    }
    if (heroes >= 0x28 || own >= limit)
        return 0;
    put16(roll, 0, (uint16_t)(word16(out, 0) != 0 ? W2C_ROLL(r, 1, 600, 1000) : W2C_ROLL(r, 1, 400, 300)));
    if ((int16_t)word16(sides, record) < (int16_t)word16(roll, 0))
        return 0;
    if (W2C_ROLL(r, 1, 30, 0) > 6)
        return 0;
    int16_t pick = W2C_ROLL(r, 1, (int16_t)word16(cityCounts, (uint16_t)(side * 2)), 0);
    int16_t found = -1, index = 1;
    for (int16_t city = 0; (int16_t)word16(cityCount, 0) > city; city++) {
        if (cities[(uint16_t)(city * 0x41 + 0x15)] == currentSide[0]) {
            found = city;
            if (index++ == pick)
                break;
        }
    }
    if (found == -1)
        return 0;
    if (w2c_isComputerTurn(currentSide, sideTypes, humanOverride) != 0)
        found = w2c_bestHeroCity(r, found, cityCount, cities, currentSide, kinds);
    put16(out, 6, (uint16_t)found);
    return 1;
}

/* 1.02 6087:17db (FUN_6087_17db): evens out the carried items between the sides in list (8 words, 0xffff = no
   side; each word an army number). Each side's items come from list_carried_items (796c:03d9, mode 2: count at
   ds:0x482e, ids at ds:0x4bfc) into a row of 22 slots; the kind byte of an item (items is the table of 29-byte
   records at 3c04:0xcfd, kind +0, owner word +3) counts it as kinds 1, 2 and 8 together, 5, 6 or 7, and a total.
   Kinds 6, 5 and 7 then go to sides that have none (1a3d, w2c_movePlansToEmptySides), and the first kind-1/2/8 item
   of a side that holds more than the poorest other side moves to that side, until a pass moves nothing. Empty
   slots hold 0xff, which the original reads as item -1 (sign extension) and never skips. */
void w2c_redistributeCarriedItems(const uint8_t *list, const uint8_t *armies, const uint8_t *itemCount,
                                  const uint8_t *itemIds, uint8_t *items, uint8_t *scenario)
{
    uint8_t seven[8] = {0}, five[8] = {0}, six[8] = {0}, mixed[8] = {0}, total[8] = {0}, slots[8 * 0x16];
    memset(slots, 0xff, sizeof slots);
    for (int16_t side = 0; side < 8; side++) {
        uint16_t army = word16(list, (uint16_t)(side * 2));
        if (army == 0xffff)
            continue;
        W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, (uint8_t *)armies + (uint16_t)(army * 0x16));
        for (int16_t n = 0; n < (int16_t)word16(itemCount, 0); n++) {
            uint16_t id = word16(itemIds, (uint16_t)(n * 2));
            slots[side * 0x16 + n] = (uint8_t)id;
            uint16_t kind = (uint16_t)((int16_t)(int8_t)items[(uint16_t)(id * 0x1d)] - 1);
            if (kind == 0 || kind == 1 || kind == 7)
                mixed[side]++;
            else if (kind == 4)
                five[side]++;
            else if (kind == 5)
                six[side]++;
            else if (kind == 6)
                seven[side]++;
            total[side]++;
        }
    }
    w2c_movePlansToEmptySides(list, six, slots, 6, items, scenario);
    w2c_movePlansToEmptySides(list, five, slots, 5, items, scenario);
    w2c_movePlansToEmptySides(list, seven, slots, 7, items, scenario);
    for (int16_t done = 0; !done;) {
        done = 1;
        for (int16_t side = 0; side < 8; side++) {
            int16_t best, to = -1;
            if (word16(list, (uint16_t)(side * 2)) == 0xffff || mixed[side] == 0)
                continue;
            best = (int8_t)mixed[side];
            for (int16_t other = 0; other < 8; other++) {
                if (other != side && word16(list, (uint16_t)(other * 2)) != 0xffff && (int8_t)mixed[other] < best) {
                    best = (int8_t)mixed[other];
                    to = other;
                }
            }
            if (to == -1)
                continue;
            for (int16_t n = 0; n < 0x16; n++) {
                int16_t id = (int8_t)slots[side * 0x16 + n];
                uint8_t *item = items + (int16_t)(id * 0x1d);
                if (id == 0xff || (item[0] != 1 && item[0] != 2 && item[0] != 8))
                    continue;
                slots[side * 0x16 + n] = 0xff;
                done = 0;
                put16(scenario, 0x4c, (uint16_t)(word16(scenario, 0x4c) + 1));
                put16(item, 3, word16(list, (uint16_t)(to * 2)));
                mixed[side]--;
                mixed[to]++;
                break;
            }
        }
    }
}

static int16_t mapTile(const uint8_t *workspace, int16_t x, int16_t y)
{
    return (int8_t)workspace[(uint16_t)(y * 0x70 + x + 0x6120)];
}

/* 1.02 513d:0a77 (FUN_513d_0a77): picks a map spot whose workspace tile (byte at +0x6120 + y * 0x70 + x) is `tile`
   and stores x and y through outX and outY. corner is the word at ds:0x2d4 (-1 = not chosen yet: dice(1,16,-1)); it
   picks one of 16 boxes of the map (x from 4 + 28 * (corner % 4), 20 wide; y from 4 + 39 * (corner / 4), 31 high).
   Up to 50 tries in the box want the tile with no tile 10 beside it or tile 11 beside it or 3 tiles away in four
   directions; then up to 50 anywhere (5..106 by 5..151) with no 10 or 11 beside it; then up to 50 anywhere on any
   tile other than 10 and 11. The last drawn spot is used when all fail. corner then steps to the next box (mod 16). */
void w2c_pickRandomMapSpot(W2cRandom *r, int16_t tile, uint8_t *outX, uint8_t *outY, const uint8_t *workspace,
                           uint8_t *corner)
{
    int16_t found = 0, x = 0, y = 0, box = (int16_t)word16(corner, 0);
    if (box == -1) {
        box = w2c_dice(r, 1, 16, -1);
        put16(corner, 0, (uint16_t)box);
    }
    int16_t left = (int16_t)((int16_t)((box % 4) * 0x70) / 4 + 4);
    int16_t right = (int16_t)(left + 0x14);
    int16_t top = (int16_t)((int16_t)((box / 4) * 0x9c) / 4 + 4);
    int16_t bottom = (int16_t)(top + 0x1f);
    for (int16_t i = 0; !found && i++ < 0x32;) {
        x = w2c_dice(r, 1, (int16_t)(right - left), (int16_t)(left - 1));
        y = w2c_dice(r, 1, (int16_t)(bottom - top), (int16_t)(top - 1));
        if (mapTile(workspace, x, y) == tile && !w2c_terrainNear(x, y, 10, workspace) &&
            !w2c_terrainNear(x, y, 11, workspace) && !w2c_terrainNear((int16_t)(x - 3), y, 11, workspace) &&
            !w2c_terrainNear((int16_t)(x + 3), y, 11, workspace) &&
            !w2c_terrainNear(x, (int16_t)(y - 3), 11, workspace) &&
            !w2c_terrainNear(x, (int16_t)(y + 3), 11, workspace))
            found = 1;
    }
    for (int16_t i = 0; !found && i++ < 0x32;) {
        x = w2c_dice(r, 1, 0x66, 5);
        y = w2c_dice(r, 1, 0x92, 5);
        if (mapTile(workspace, x, y) == tile && !w2c_terrainNear(x, y, 10, workspace) &&
            !w2c_terrainNear(x, y, 11, workspace))
            found = 1;
    }
    if (!found) {
        x = w2c_dice(r, 1, 0x66, 5);
        y = w2c_dice(r, 1, 0x92, 5);
        for (int16_t i = 0; !found && i++ < 0x32;) {
            x = w2c_dice(r, 1, 0x66, 5);
            y = w2c_dice(r, 1, 0x92, 5);
            if (mapTile(workspace, x, y) != 10 && mapTile(workspace, x, y) != 11)
                found = 1;
        }
    }
    put16(outX, 0, (uint16_t)x);
    put16(outY, 0, (uint16_t)y);
    put16(corner, 0, (uint16_t)((int16_t)(word16(corner, 0) + 1) % 16));
}

/* Picks slot `n` of the 16-byte strings at workspace + base: dice(1,10,-1) draws n. */
static const char *workspaceString(uint8_t *workspace, uint16_t base, int16_t n)
{
    return (const char *)workspace + (uint16_t)(base + n * 16);
}

/* 1.02 513d:1171 (random_map_city_economy): names the city (513d:1468), sets its word +0x2a (record at
   3c04:0x157d + 0x41 * city) to value * 2 + dice(1,8) + 14 and writes a line "#%03d|%s is a %s|%s, %s|%s %s|\n"
   (the format at ds:0x361) for it at the end of the workspace text area: the city number, its name (record +4) and
   five words picked from workspace tables of 16-byte strings; the line goes to workspace + 0x1f56 + the word at
   workspace +0x1064, which then grows by the line's length. options is the 5 words at ds:0x2d6 (+2, +6, +8 steer
   the picks). */
void w2c_randomMapCityEconomy(W2cRandom *r, uint8_t *workspace, const uint8_t *options, uint8_t *cities,
                              int16_t city, int16_t value)
{
    char line[0x10e];
    const char *third, *fourth, *fifth;
    int16_t first, second, kind;
    w2c_nameWorkspaceCity(r, workspace, options, cities, city);
    put16(cities, (uint16_t)(city * 0x41 + 0x2a), (uint16_t)(value * 2 + w2c_dice(r, 1, 8, 0) + 0xe));
    first = w2c_dice(r, 1, 3, (int16_t)(value - 2));
    second = w2c_dice(r, 1, 3, (int16_t)(value - 2));
    first = first > 0 ? (first < 9 ? first : 9) : 0;
    second = second > 0 ? (second < 9 ? second : 9) : 0;
    if ((word16(options, 2) != 0 || word16(options, 8) != 0 || word16(options, 6) != 0) &&
        w2c_dice(r, 1, 100, 0) < 0x50) {
        if (word16(options, 8) != 0)
            kind = w2c_dice(r, 1, 2, 7);
        else
            kind = w2c_dice(r, 1, 4, word16(options, 6) != 0 ? 3 : -1);
        third = workspaceString(workspace, 0x12e8, w2c_dice(r, 1, 10, -1));
        fourth = workspaceString(workspace, 0x1388, w2c_dice(r, 1, 10, -1));
        fifth = workspaceString(workspace, 0x1428, kind);
    } else if (w2c_dice(r, 1, 100, 0) < 0x32) {
        third = workspaceString(workspace, 0x16a8, w2c_dice(r, 1, 10, -1));
        fourth = workspaceString(workspace, 0x1748, w2c_dice(r, 1, 10, -1));
        fifth = workspaceString(workspace, 0x17e8, w2c_dice(r, 1, 10, -1));
    } else {
        third = workspaceString(workspace, 0x14c8, w2c_dice(r, 1, 10, -1));
        fourth = workspaceString(workspace, 0x1568, w2c_dice(r, 1, 10, -1));
        fifth = workspaceString(workspace, 0x1608, w2c_dice(r, 1, 10, -1));
    }
    snprintf(line, sizeof line, "#%03d|%s is a %s|%s, %s|%s %s|\n", (int)city,
             (const char *)cities + (uint16_t)(city * 0x41 + 4),
             workspaceString(workspace, 0x1068, (int16_t)(first * 3 + w2c_dice(r, 1, 3, -1))),
             workspaceString(workspace, 0x1248, second), third, fourth, fifth);
    strcpy((char *)workspace + (uint16_t)(word16(workspace, 0x1064) + 0x1f56), line);
    put16(workspace, 0x1064, (uint16_t)(word16(workspace, 0x1064) + strlen(line)));
}
