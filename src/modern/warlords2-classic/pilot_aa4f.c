#include "pilot_aa4.h"
#include "image_bridge.h"
#include "sites.h"
#include <string.h>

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
    W2cAiImage *g = w2c_bridgeAiReset();
    W2cBridge *b = g->b;
    W2cPoint frontier = {*outX, *outY}, target = {*nearX, *nearY};
    uint8_t table[256] = {0};
    int16_t costs[12];
    int found;
    memcpy(table, classes, 8); /* the map bytes are 0..7 */
    w2c_bridgeArmiesIn(b, 3, armies);
    w2c_bridgeAiCitiesIn(g, cities, 6);
    w2c_bridgeTilesIn(b, tiles, 14 * W2C_MAP_WIDTH);
    w2c_bridgeClassesIn(b, table);
    w2c_bridgeVisibilityIn(b, seen);
    w2c_bridgeWordsIn(costs, moveCost, 12);
    b->movement.map.move_cost = costs;
    b->rules.current_side = w2c_bridgeWord(side, 0);
    b->selection.bonus = w2c_bridgeWord(scan, 0);
    b->selection.status = w2c_bridgeWord(scan, 2);
    g->ai.random = r;
    found = w2c_findRuinAllySearch(&b->turn, army, &frontier, priority, &target);
    *outX = frontier.x;
    *outY = frontier.y;
    *nearX = target.x;
    *nearY = target.y;
    return (int16_t)found;
}
