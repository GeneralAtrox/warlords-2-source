#include "pilot_aa4.h"

W2C_CALLEE_HOOK(void, w2c_markTargetNearFlaggedTileBlocksaa4, (int16_t army, int16_t x, int16_t y, int16_t *priority,
                                                               int16_t *nearX, int16_t *nearY))
W2C_CALLEE_HOOK(void, w2c_findFlaggedNeighbourBlocksaa4, (int16_t army, int16_t x, int16_t y, int16_t *priority,
                                                          int16_t *nearX, int16_t *nearY))
W2C_CALLEE_HOOK(int16_t, w2c_mapDistanceBlocksaa4, (int16_t x1, int16_t y1, int16_t x2, int16_t y2))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

/* How many of the nine squares around x, y (on the map) the army has not seen (bit 5 of `seen`, 0x70 per row). */
static int16_t countUnseen(const uint8_t *seen, int16_t x, int16_t y)
{
    int16_t unseen = 0;

    for (int16_t dx = (int16_t)(x - 1); x + 1 >= dx; ++dx)
        for (int16_t cy = (int16_t)(y - 1); y + 1 >= cy; ++cy)
            if (dx >= 0 && cy >= 0 && dx < 0x70 && cy < 0x9c && !((seen[(uint16_t)(cy * 0x70 + dx)] >> 5) & 1))
                ++unseen;
    return unseen;
}

/* 1.02 57ea:177f (ai_score_nearby_destinations): the best square to scout within five of army `army` (22-byte
   records; home city index byte +9, flags word +0xc bit 12 = embarked, type +4). Only squares on the map (x below
   0x70, y below 0x9c) count. Priority (0) is set; city squares (terrain class 10, `classes` of the cell byte
   in `tiles`, 0xe0 bytes a row) not of the current side call 57ea:1bab and temple squares (class 11) 57ea:1c9d
   (both original) which may set the priority and a nearby target. City, temple and sea-class-10 squares are not
   candidates. Others need unseen neighbours (`seen`, bit 5 clear, at least two), skip road-less class-5 squares
   unless the scan status ds:0x5dfc is 2, and need a move cost (word table ds:0x1274) then. The score is a 1d10
   roll, twice the distance (1a8b:0acc, original) from the army, the distance from home, ten per unseen square and
   a bonus (200 for water when the army is at sea, i.e. embarked or rolled 0 in a port city; else 100 off class
   5 plus 200 on a road, none on water); at sea the bonus also adds ten times the home distance up to 50. The
   highest score above 0, the first of equals, goes to outX and outY; returns 1 when there is one. */
int16_t w2c_findRuinAllySearchBlock(W2cRandom *r, int16_t army, int16_t *outX, int16_t *outY, int16_t *priority,
                                    int16_t *nearX, int16_t *nearY, const uint8_t *armies, const uint8_t *cities,
                                    const uint8_t *tiles, const uint8_t *classes, const uint8_t *side,
                                    const uint8_t *scan, const uint8_t *seen, const uint8_t *moveCost)
{
    const uint8_t *me = armies + (uint16_t)(army * 0x16);
    int16_t x = (int16_t)word16(me, 0), y = (int16_t)word16(me, 2);
    uint16_t home = (uint16_t)((int8_t)me[9] * 0x41);
    int16_t homeX = (int16_t)word16(cities, (uint16_t)(2 + home)), homeY = (int16_t)word16(cities, (uint16_t)(4 + home));
    int16_t best = 0, found = 0, sea = (word16(me, 0xc) & 0x1000) != 0;
    uint16_t cell;

    *priority = 0;
    cell = (uint16_t)(y * 0xe0 + x * 2);
    if (W2C_ROLL(r, 1, 4, -1) == 0 && classes[tiles[cell]] == 10 && W2C_CALL(w2c_inPortCityBlocks)(x, y) != 0 &&
        me[4] != 0x1c)
        sea = 1;
    for (int16_t cx = (int16_t)(x - 5); x + 5 > cx; ++cx) {
        for (int16_t cy = (int16_t)(y - 5); y + 5 > cy; ++cy) {
            int16_t terrain, bonus = 0, unseen, fromMe, fromHome, score;
            uint8_t mark;
            if (cx < 0 || cy < 0 || cx >= 0x70 || cy >= 0x9c)
                continue;
            cell = (uint16_t)(cy * 0xe0 + cx * 2);
            terrain = classes[tiles[cell]];
            if (terrain == 10 && (tiles[(uint16_t)(cell + 1)] & 0xf) != word16(side, 0))
                W2C_CALL(w2c_markTargetNearFlaggedTileBlocksaa4)(army, cx, cy, priority, nearX, nearY);
            if (classes[tiles[cell]] == 11)
                W2C_CALL(w2c_findFlaggedNeighbourBlocksaa4)(army, cx, cy, priority, nearX, nearY);
            if (classes[tiles[cell]] == 10)
                continue;
            mark = seen[(uint16_t)(cy * 0x70 + cx)];
            if (word16(scan, 2) != 2 && (mark & 0x1f) == 0 && !(word16(scan, 0) & 1) && classes[tiles[cell]] == 5)
                continue;
            if (mark & 0x20)
                continue;
            terrain = (int8_t)classes[tiles[cell]];
            if (word16(scan, 2) != 2 && word16(moveCost, (uint16_t)(terrain * 2)) == 0)
                continue;
            unseen = countUnseen(seen, cx, cy);
            if (unseen < 2)
                continue;
            if (sea) {
                if (terrain == 2 || terrain == 3)
                    bonus = 0xc8;
            } else if (terrain != 2 && terrain != 3) {
                if (terrain != 5)
                    bonus = 0x64;
                if (mark & 0x1f)
                    bonus = (int16_t)(bonus + 0xc8);
            }
            fromMe = W2C_CALL(w2c_mapDistanceBlocksaa4)(cx, cy, x, y);
            fromHome = W2C_CALL(w2c_mapDistanceBlocksaa4)(cx, cy, homeX, homeY);
            score = (int16_t)(W2C_ROLL(r, 1, 10, 0) + fromMe * 2 + fromHome + unseen * 10 + bonus);
            if (sea && bonus != 0)
                score = (int16_t)(score + (fromHome > 0x32 ? 0x32 : fromHome) * 10);
            if (best < score) {
                best = score;
                *outX = cx;
                *outY = cy;
                found = 1;
            }
        }
    }
    return found;
}
