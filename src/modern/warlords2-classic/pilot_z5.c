#include "image_bridge.h"
#include <string.h>
#include "pilot_z.h"
#include "pilot_z5.h"
#include "pilot_zw.h"

/* Original callees (they run as the original code in a check). 623c:103d (best_production_for): the army type
   of the city's four slots with the best score for `kind`; with query set it only reports it. 7087:0000
   (city_slot_of_type): the first of the city's four slots holding `type`, else 0. 66d4:08b4
   (hero_flight_items): how many of the hero's carried items are of type 5. */
W2C_CALLEE_HOOK(int16_t, w2c_bestProductionForBlocks, (int16_t city, int16_t kind, int16_t time, int16_t query))
W2C_CALLEE_HOOK(int16_t, w2c_citySlotOfTypeBlocks, (int16_t city, int16_t type))
W2C_CALLEE_HOOK(int16_t, w2c_heroFlightItemsBlocks, (uint8_t *hero))

/* 1.02 5f19:0a7a (is_city_eligible_for_assignment): runs the live w2c_canSupplyPlan on the AI record. */
int16_t w2c_canSupplyPlanBlock(int16_t city, int16_t third, const uint8_t *ai)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    w2c_bridgeAiPlayerIn(g, 0, ai);
    return (int16_t)w2c_canSupplyPlan(&g->b->turn, city, third);
}

/* 1.02 623c:1a4d (check_best_production_slot): runs the live w2c_armySlotForPlan for the side at 3c04:0x110 (the AI
   record is that side's, ds:0x40ee) with the unit table at ds:0x45c4 and the enhanced words at 3c04:0xf0. */
int16_t w2c_armySlotForPlanBlock(int16_t edition, int16_t city, int16_t *slot, const uint8_t *cities, const uint8_t *ai,
                                 const uint8_t *types, const uint8_t *side, const uint8_t *enhanced)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int me = zSWord(side, 0) & 7;
    w2c_bridgeAiCitiesIn(g, cities, 100);
    memcpy(g->b->traits, types, 60);
    w2c_bridgeWordsIn(g->b->turn.enhanced, enhanced, 8);
    w2c_bridgeAiPlayerIn(g, me, ai);
    g->b->rules.current_side = (int16_t)me;
    g->b->rules.edition = (W2cSearchEdition)edition;
    return (int16_t)w2c_armySlotForPlan(&g->b->turn, city, slot);
}

/* 1.02 5f19:0b72 (select_cities_for_ai_record): runs the live w2c_selectPlanSuppliers for plan `plan` of the side at
   3c04:0x110 (the AI record is that side's); the enhanced words are at 3c04:0xf0. */
void w2c_selectPlanSuppliersBlock(int16_t plan, uint8_t *ai, const uint8_t *cities, const uint8_t *side,
                                  const uint8_t *types, const uint8_t *enhanced)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int me = zSWord(side, 0) & 7;
    w2c_bridgeAiCitiesIn(g, cities, 100);
    memcpy(g->b->traits, types, 60);
    w2c_bridgeWordsIn(g->b->turn.enhanced, enhanced, 8);
    w2c_bridgeAiPlayerIn(g, me, ai);
    g->b->rules.current_side = (int16_t)me;
    w2c_selectPlanSuppliers(&g->b->turn, plan);
    w2c_bridgeAiPlayerOut(g, me, ai);
}

/* 1.02 6087:065d (collect_ai_heroes): runs the live w2c_collectComputerHeroes. `out` holds the four six-word lists
   (army index, city, site, flight flag) and ai word +0xe the count. The item records (29 bytes from 3c04:0xce9)
   give the flight items a hero carries; the carried-item list the check leaves behind (count at ds:0x482e, ids at
   0x4bfc, 32-byte names at 0x483c) is part of the result. */
void w2c_collectComputerHeroesBlock(uint8_t *out, uint8_t *ai, const uint8_t *armyCount, uint8_t *armies,
                                    const uint8_t *map, const uint8_t *cls, const uint8_t *cities,
                                    const uint8_t *sites, const uint8_t *side, const uint8_t *items, uint8_t *itemCount,
                                    uint8_t *itemIds, uint8_t *itemNames)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    W2cAIHeroes heroes;
    w2c_bridgeAiCitiesIn(g, cities, 100);
    w2c_bridgeSitesIn(g->b, sites);
    w2c_bridgeArmiesIn(g->b, zSWord(armyCount, 0), armies);
    w2c_bridgeItemsIn(g->b, items + 9);
    w2c_bridgeTilesIn(g->b, map, 384);
    memcpy(g->b->classes, cls, 16);
    w2c_bridgeAiPlayerIn(g, zSWord(side, 0) & 7, ai);
    g->b->rules.current_side = zSWord(side, 0) & 7;
    w2c_bridgeWordsIn(heroes.index, out, 24);
    w2c_bridgeWordsIn(&g->b->turn.economy.carried_count, itemCount, 1);
    w2c_bridgeWordsIn(g->b->turn.economy.carried, itemIds, 30);
    memcpy(g->b->turn.economy.carried_names, itemNames, sizeof(g->b->turn.economy.carried_names));
    w2c_collectComputerHeroes(&g->b->turn, &heroes);
    w2c_bridgeAiPlayerOut(g, zSWord(side, 0) & 7, ai);
    w2c_bridgeWordsOut(out, heroes.index, 24);
    w2c_bridgeWordsOut(itemCount, &g->b->turn.economy.carried_count, 1);
    w2c_bridgeWordsOut(itemIds, g->b->turn.economy.carried, 30);
    memcpy(itemNames, g->b->turn.economy.carried_names, sizeof(g->b->turn.economy.carried_names));
}
