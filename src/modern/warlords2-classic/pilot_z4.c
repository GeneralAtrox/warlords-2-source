#include "image_bridge_g5.h"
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

/* 1.02 59bf:0b95 (ai_update_city_visibility): runs the live w2c_checkCitySeen on the city table, the map flag bytes
   at 29d9:0 and the AI block (the current side's, here side 0). */
void w2c_checkCitySeenBlock(int16_t city, const uint8_t *cities, const uint8_t *seen, uint8_t *ai)
{
    W2cG5 *g = w2c_g5Reset();
    w2c_g5CitiesIn(g, cities, 8);
    w2c_g5PlayerIn(g, 0, ai);
    g->b->rules.visibility = seen;
    w2c_checkCitySeen(&g->b->turn, city);
    w2c_g5PlayerOut(g, 0, ai);
}

/* 1.02 59bf:0b55 (ai_recheck_city_visibility): runs the live w2c_clearSeenCityFlags; the word at 3c04:0x124 is the
   hidden-map switch. */
void w2c_clearSeenCityFlagsBlock(const uint8_t *enabled, const uint8_t *cities, const uint8_t *seen, uint8_t *ai)
{
    W2cG5 *g = w2c_g5Reset();
    w2c_g5CitiesIn(g, cities, 8);
    w2c_g5PlayerIn(g, 0, ai);
    g->b->rules.visibility = seen;
    g->b->rules.hidden_map = zWord(enabled, 0) != 0;
    w2c_clearSeenCityFlags(&g->b->turn);
    w2c_g5PlayerOut(g, 0, ai);
}

/* 1.02 59bf:09cf (ai_mark_flier_cities): runs the live w2c_markFlyingCities on the cities, the tile words at 2e1d:0,
   the class table, the unit table at ds:0x45c4 (first byte of six per type) and the AI block. */
void w2c_markFlyingCitiesBlock(const uint8_t *cities, const uint8_t *terrain, const uint8_t *classes,
                               const uint8_t *unitTable, uint8_t *ai)
{
    W2cG5 *g = w2c_g5Reset();
    w2c_g5CitiesIn(g, cities, 8);
    w2c_g5MapWords(g, terrain, 1024);
    w2c_bridgeClassesIn(g->b, classes);
    memcpy(g->b->traits, unitTable, 100);
    w2c_g5PlayerIn(g, 0, ai);
    w2c_markFlyingCities(&g->b->turn);
    w2c_g5PlayerOut(g, 0, ai);
}

/* 1.02 57ea:02ff (update_neutral_city_status): runs the live w2c_reviewHiddenProduction for the side whose number is
   at 3c04:0x110. The live record set holds sides 0..7 only, so the side becomes 0 and the other owners (not
   neutral, which stays 15) become 7: the function only asks whether an owner is the side or neutral. The neighbour
   links come from ds:0x40ea; scratch (the original's result buffer) is not needed. */
void w2c_reviewHiddenProductionBlock(const uint8_t *side, const uint8_t *cities, uint8_t *ai, uint8_t *scratch,
                                     const uint8_t *terrain, const uint8_t *classes, const uint8_t *links)
{
    W2cG5 *g = w2c_g5Reset();
    (void)scratch;
    w2c_g5CitiesIn(g, cities, 8);
    for (int i = 0; i < g->b->rules.city_count && i < W2C_GAME_CITIES; ++i)
        g->b->cities[i].owner = g->b->cities[i].owner == (uint8_t)side[0] ? 0 : g->b->cities[i].owner == 15 ? 15 : 7;
    w2c_g5LinksIn(g, links);
    w2c_g5MapWords(g, terrain, 1024);
    w2c_bridgeClassesIn(g->b, classes);
    w2c_g5PlayerIn(g, 0, ai);
    w2c_reviewHiddenProduction(&g->b->turn);
    w2c_g5PlayerOut(g, 0, ai);
}

/* 1.02 59bf:0c1c (ai_phase_update_hide): runs the live w2c_updateHiddenCityPlans; the neighbour links come from
   ds:0x40ea. scratch (the original's result buffer) is not needed. */
void w2c_updateHiddenCityPlansBlock(const uint8_t *enabled, const uint8_t *cities, const uint8_t *seen, uint8_t *ai,
                                    uint8_t *scratch, const uint8_t *terrain, const uint8_t *classes,
                                    const uint8_t *links)
{
    W2cG5 *g = w2c_g5Reset();
    (void)scratch;
    w2c_g5CitiesIn(g, cities, 8);
    w2c_g5LinksIn(g, links);
    w2c_g5MapWords(g, terrain, 1024);
    w2c_bridgeClassesIn(g->b, classes);
    w2c_g5PlayerIn(g, 0, ai);
    g->b->rules.visibility = seen;
    g->b->rules.hidden_map = zWord(enabled, 0) != 0;
    w2c_updateHiddenCityPlans(&g->b->turn);
    w2c_g5PlayerOut(g, 0, ai);
}

/* 1.02 59bf:0000 (ai_phase_evaluate): runs the live w2c_evaluateComputerCities for `side` on the AI block (side 0's
   record stands for the current side); the neighbour links come from ds:0x40ea. */
void w2c_evaluateComputerCitiesBlock(int16_t side, const uint8_t *enabled, const uint8_t *cities,
                                     const uint8_t *terrain, const uint8_t *classes, const uint8_t *unitTable,
                                     const uint8_t *seen, uint8_t *ai, const uint8_t *links)
{
    W2cG5 *g = w2c_g5Reset();
    w2c_g5CitiesIn(g, cities, 8);
    w2c_g5LinksIn(g, links);
    w2c_g5MapWords(g, terrain, 1024);
    w2c_bridgeClassesIn(g->b, classes);
    memcpy(g->b->traits, unitTable, 100);
    w2c_g5PlayerIn(g, 0, ai);
    g->b->rules.visibility = seen;
    g->b->rules.hidden_map = zWord(enabled, 0) != 0;
    w2c_evaluateComputerCities(&g->b->turn, side);
    w2c_g5PlayerOut(g, 0, ai);
}

/* 1.02 5db9:0386 (ai_turn_setup): runs the live w2c_prepareComputerCities; the turn number is the original's
   8065:225b (game_turn, an original callee), the word at 3c04:0x124 the hidden-map switch and 0x128 the distribute
   switch. The per-side table at ds:0x40f2 gets the side's policy word. */
void w2c_prepareComputerCitiesBlock(const uint8_t *side, const uint8_t *enabled, const uint8_t *enabled2,
                                    const uint8_t *cities, uint8_t *ai, uint8_t *turnTable)
{
    W2cG5 *g = w2c_g5Reset();
    int16_t me = zSWord(side, 0);
    w2c_g5CitiesIn(g, cities, 8);
    w2c_g5PlayerIn(g, me, ai);
    g->b->rules.current_side = me;
    g->b->rules.hidden_map = zWord(enabled, 0) != 0;
    g->ai.distribute_cities = zSWord(enabled2, 0);
    g->b->turn.round = (uint16_t)W2C_CALL(w2c_gameTurnNumberBlocks)();
    w2c_prepareComputerCities(&g->b->turn);
    w2c_g5PlayerOut(g, me, ai);
    zPut(turnTable, (uint16_t)(me * 2), g->ai.side_policy[me]);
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
