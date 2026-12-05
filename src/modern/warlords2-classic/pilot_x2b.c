#include "pilot_x2.h"

/* 1.02 563e:0c32 (move_stack_to_best_nearby_tile): picks the best tile within `radius` of the stack's first
   army and sends the stack there. `list` holds eight army indices (-1 for none); army list[0] gives the centre
   (words +0, +2); the call does nothing when its flag word +0xc & 0x1000 is set. A tile (x 0..0x6f, y 0..0x9b)
   is a candidate when: `tiles` (the map cells of 2e1d:0, 0xe0 bytes per row: terrain byte, then a byte whose
   bit 4 is set and low nibble is `owner`) says so; its terrain class (`classes` = 3c04:0x710, by terrain
   byte) is not 2, 3 or 10; the absolute value of the word in `path` (rows of 0x138 bytes per x, 2 per y) is
   below the limit word (ds:0x5e00) less one; bit 5 of its byte in `flags` (the map at 29d9:0, 0x70 per row)
   is set; the armies on it (623c:1626) are more than two with total strength above ten, or include one of
   type 0x1c; and 623c:15c5 scores it above 0x4b (run as the original). The highest score, the first tile
   winning a tie, is taken: the army's group tag (nibble +0xe == 1: bits 1..7 of +0xf, else none) is
   remembered, the list is issued as a city order (623c:0ae7 kind 4, flag 0x20), the leader record
   (ds:0x5e62) gets the tile at +0x12/+0x14, the stack marches there (1a8b:0001), and the list is walked: armies
   not owned by the current side (3c04:0x110) are dropped (-1), the others get the tag (+0xe low nibble 1, +0xf
   bits 1..7). Returns 2 when a tile was found, else 0. The first argument word is unused. */
int16_t w2c_assaultTileDetourBlock(int16_t unused, int16_t *list, int16_t owner, int16_t radius,
                                   const uint8_t *path, const uint8_t *tiles, const uint8_t *classes,
                                   const uint8_t *flags, const uint8_t *limit, const uint8_t *currentSide,
                                   const uint8_t *armyCount, uint8_t *armies, uint8_t *leader)
{
    int16_t first = list[0];
    int16_t centreX = (int16_t)x2Word(armies, x2Army(first, 0));
    int16_t centreY = (int16_t)x2Word(armies, x2Army(first, 2));
    int16_t bestX = -1, bestY = -1, bestScore = 0, tag;
    (void)unused;

    if (x2Word(armies, x2Army(first, 0xc)) & 0x1000)
        return 0;
    for (int16_t x = (int16_t)(centreX - radius); (int16_t)(centreX + radius) > x; x++) {
        for (int16_t y = (int16_t)(centreY - radius); (int16_t)(centreY + radius) > y; y++) {
            uint16_t cell;
            int16_t count, strength, heavies, score, cost;

            if (x < 0 || y < 0 || x >= 0x70 || y >= 0x9c)
                continue;
            cell = (uint16_t)(y * 0xe0 + x * 2);
            if (!((tiles[(uint16_t)(cell + 1)] >> 4) & 1))
                continue;
            if ((tiles[(uint16_t)(cell + 1)] & 0xf) != owner)
                continue;
            cost = (int8_t)classes[tiles[cell]];
            if (cost == 10 || cost == 3 || cost == 2)
                continue;
            cost = (int16_t)x2Word(path, (uint16_t)(x * 0x138 + y * 2));
            if (cost < 0)
                cost = (int16_t)-cost;
            if (cost > (int16_t)(x2Word(limit, 0) - 1))
                continue;
            if (!((flags[(uint16_t)(y * 0x70 + x)] >> 5) & 1))
                continue;
            w2c_armyTileTotals(x, y, &count, &strength, &heavies, armyCount, armies);
            score = W2C_CALL(w2c_estimateCityAttackBlocks)(x, y);
            if (score <= 0x4b)
                continue;
            if (!((count > 2 && strength > 10) || heavies != 0))
                continue;
            if (score > bestScore) {
                bestX = x;
                bestY = y;
                bestScore = score;
            }
        }
    }
    if (bestX == -1)
        return 0;
    if ((armies[x2Army(first, 0xe)] & 0xf) == 1)
        tag = (armies[x2Army(first, 0xf)] >> 1) & 0x7f;
    else
        tag = -1;
    W2C_CALL(w2c_issueCityOrderBlocks)(list, 4, 0, 0x20);
    x2Put(leader, 0x12, (uint16_t)bestX);
    x2Put(leader, 0x14, (uint16_t)bestY);
    W2C_CALL(w2c_marchComputerStackBlocks)(bestX, bestY, 0);
    for (int16_t k = 0; k < 8; k++) {
        int16_t army = list[k];

        if (army == -1)
            continue;
        if ((uint16_t)(int16_t)(int8_t)armies[x2Army(army, 5)] != x2Word(currentSide, 0)) {
            list[k] = -1;
            continue;
        }
        if (tag == -1)
            continue;
        armies[x2Army(army, 0xe)] = (uint8_t)((armies[x2Army(army, 0xe)] & 0xf0) | 1);
        armies[x2Army(army, 0xf)] = (uint8_t)((armies[x2Army(army, 0xf)] & 1) | (uint8_t)((tag & 0x7f) << 1));
    }
    return 2;
}

/* 1.02 563e:0b49 (move_stack_and_attack_candidate_city): picks the cheapest enemy-side city near the stack and
   moves the stack. The path buffer (handle at ds:0x3f86, pointer ds:0x3f7a) is locked first and released at
   the end (1555:1b0a, 1555:1b2e). Of the cities of `cities` (3c04:0x157b: count word, 0x41-byte records from
   +2: x, y, owner byte +0x15) owned by `owner`, the one with the least approach cost (59bf:0a85, run as the
   original) below 0x32 and below the limit word (ds:0x5e00) whose attack estimate (623c:15c5) is above 0x4b
   is remembered (last city first, the first of equal cost wins). Then the stack detours to the best nearby
   tile (563e:0c32); when that returns nonzero and a city was found, the roster march (563e:0f1b, run as the
   original) with that city gives the result, else the detour's result (0 or 2) is returned. `group` is only
   passed on. */
int16_t w2c_assaultCityDetourBlock(int16_t group, int16_t *list, int16_t owner, int16_t radius,
                                   const uint8_t *pathReady, uint8_t **pathHandle, uint8_t **pathPointer,
                                   const uint8_t *cities, const uint8_t *limit, const uint8_t *tiles,
                                   const uint8_t *classes, const uint8_t *flags, const uint8_t *currentSide,
                                   const uint8_t *armyCount, uint8_t *armies, uint8_t *leader)
{
    int16_t best = -1, bestCost = 1000, result, outX = 0, outY = 0;
    uint8_t *path;
    uint16_t city = x2Word(cities, 0);

    w2c_lockPathBuffer(pathReady, pathHandle, pathPointer);
    path = *pathPointer;
    while (city != 0) {
        uint16_t record = (uint16_t)(2 + --city * 0x41);
        int16_t cost, score;

        if ((int16_t)(int8_t)cities[(uint16_t)(record + 0x15)] != owner)
            continue;
        cost = W2C_CALL(w2c_cityApproachCostBlocks)((int16_t)city, &outX, &outY, path, 0);
        if (cost >= 0x32 || cost >= (int16_t)x2Word(limit, 0))
            continue;
        score = W2C_CALL(w2c_estimateCityAttackBlocks)((int16_t)x2Word(cities, record),
                                                          (int16_t)x2Word(cities, (uint16_t)(record + 2)));
        if (score <= 0x4b || cost >= bestCost)
            continue;
        best = (int16_t)city;
        bestCost = cost;
    }
    result = w2c_assaultTileDetourBlock(group, list, owner, radius, path, tiles, classes, flags, limit,
                                        currentSide, armyCount, armies, leader);
    if (result != 0 && best != -1)
        result = W2C_CALL(w2c_marchAssaultRosterBlocks)(group, list, best);
    w2c_unlockMapWorkspace();
    return result;
}
