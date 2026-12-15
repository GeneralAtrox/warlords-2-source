#include "image_bridge_g5.h"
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

/* 1.02 5f19:0a7a (is_city_eligible_for_assignment): 0 when a plan record (0x5c bytes from ai+0x24c, the first
   word nonzero, city at +4) already names the city. Otherwise the city can supply when its status byte
   (ai+0x56+city) is 8 or 5, or 6 when `third` is set. The record count is the word at ai+0x24a. */
int16_t w2c_canSupplyPlanBlock(int16_t city, int16_t third, const uint8_t *ai)
{
    uint16_t n = zWord(ai, 0x24a);
    uint8_t status;
    while (n != 0) {
        uint16_t rec = (uint16_t)(--n * 0x5c);
        if (zWord(ai, (uint16_t)(rec + 0x24c)) != 0 && zWord(ai, (uint16_t)(rec + 0x250)) == (uint16_t)city)
            return 0;
    }
    status = ai[(uint16_t)(city + 0x56)];
    if (status == 8 || status == 5)
        return 1;
    return third != 0 && status == 6;
}

/* 1.02 623c:1a4d (check_best_production_slot): asks for the city's best slot (kind 3, query only), stores its
   slot number in *slot and says whether that slot's production time (record byte +0x1e, plus 2 when the army
   type's flag at +5 in the type table is 1) is long enough for the AI word at ai+2: above 11 it needs 3,
   above 7 it needs 2. */
int16_t w2c_armySlotForPlanBlock(int16_t city, int16_t *slot, const uint8_t *cities, const uint8_t *ai,
                                 const uint8_t *types)
{
    int16_t best, time, w;
    uint16_t at;
    best = W2C_CALL(w2c_bestProductionForBlocks)(city, 3, -1, 1);
    if (best == -1)
        return 0;
    *slot = W2C_CALL(w2c_citySlotOfTypeBlocks)(city, best);
    at = (uint16_t)(city * 0x41 + *slot);
    time = (int8_t)cities[(uint16_t)(at + 0x20)];
    if (types[(int16_t)((int8_t)cities[(uint16_t)(at + 0x18)] * 6) + 5] == 1)
        time = (int16_t)(time + 2);
    w = zSWord(ai, 2);
    if (w > 11 && time < 3)
        return 0;
    if (w > 7 && time < 2)
        return 0;
    return 1;
}

/* 1.02 5f19:0b72 (select_cities_for_ai_record): fills the four supplier words (ai + plan*0x5c + 0x252) of a
   plan with the current side's cities, last city first, that can supply it (status check, plan flag word at
   +0x2a6 against the city's byte at ai+0x11e+city, an army slot for it, strength byte +0x22+slot at least the
   plan's need: 12, 16 or the word at +0x2a4). A city takes a free word, else replaces the word with the lowest
   production time when its own is not lower. The cities chosen get status 6. */
void w2c_selectPlanSuppliersBlock(int16_t plan, uint8_t *ai, const uint8_t *cities, const uint8_t *side,
                                  const uint8_t *types)
{
    uint16_t rec = (uint16_t)(plan * 0x5c), dest = (uint16_t)(rec + 0x252);
    uint16_t flags = zWord(ai, (uint16_t)(rec + 0x2a6)), n;
    int16_t need, scores[4], k;
    if (flags & 0x10)
        need = 0xc;
    else if (flags & 8)
        need = 0x10;
    else
        need = zSWord(ai, (uint16_t)(rec + 0x2a4));
    for (k = 3; k >= 0; k--) {
        scores[k] = -1;
        zPut(ai, (uint16_t)(dest + 2 * k), -1);
    }
    n = zWord(cities, 0);
    while (n != 0) {
        int16_t c = (int16_t)--n, slot, pick = -1, low = 100, time;
        uint16_t at;
        uint8_t st;
        if ((int8_t)cities[(uint16_t)(2 + c * 0x41 + 0x15)] != zSWord(side, 0))
            continue;
        if (w2c_canSupplyPlanBlock(c, 0, ai) == 0)
            continue;
        st = ai[(uint16_t)(c + 0x11e)];
        if ((flags & 0x10) && !(st & 8))
            continue;
        if ((flags & 8) && !(st & 0x80))
            continue;
        if ((flags & 0x20) && !(st & 0x40))
            continue;
        if (!(flags & 0x38) && (st & 0xc8))
            continue;
        if (w2c_armySlotForPlanBlock(c, &slot, cities, ai, types) == 0)
            continue;
        at = (uint16_t)(c * 0x41 + slot);
        if ((int8_t)cities[(uint16_t)(at + 0x24)] < need)
            continue;
        for (k = 0; k < 4; k++) {
            if (zWord(ai, (uint16_t)(dest + 2 * k)) == 0xffff) {
                pick = k;
                break;
            }
            if (scores[k] < low) {
                low = scores[k];
                pick = k;
            }
        }
        if (pick == -1)
            continue;
        time = (int8_t)cities[(uint16_t)(at + 0x20)];
        if (zWord(ai, (uint16_t)(dest + 2 * pick)) != 0xffff && time < low)
            continue;
        zPut(ai, (uint16_t)(dest + 2 * pick), c);
        scores[pick] = time;
    }
    for (k = 0; k < 4; k++) {
        uint16_t who = zWord(ai, (uint16_t)(dest + 2 * k));
        if (who != 0xffff)
            ai[(uint16_t)(who + 0x56)] = 6;
    }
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
    W2cG5 *g = w2c_g5Reset();
    W2cAIHeroes heroes;
    w2c_g5CitiesIn(g, cities, 100);
    w2c_bridgeSitesIn(g->b, sites);
    w2c_bridgeArmiesIn(g->b, zSWord(armyCount, 0), armies);
    w2c_bridgeItemsIn(g->b, items + 9);
    w2c_g5MapWords(g, map, 384);
    memcpy(g->b->classes, cls, 16);
    w2c_g5PlayerIn(g, zSWord(side, 0) & 7, ai);
    g->b->rules.current_side = zSWord(side, 0) & 7;
    w2c_g5WordsIn(heroes.index, out, 24);
    w2c_g5WordsIn(&g->b->turn.economy.carried_count, itemCount, 1);
    w2c_g5WordsIn(g->b->turn.economy.carried, itemIds, 30);
    memcpy(g->b->turn.economy.carried_names, itemNames, sizeof(g->b->turn.economy.carried_names));
    w2c_collectComputerHeroes(&g->b->turn, &heroes);
    w2c_g5PlayerOut(g, zSWord(side, 0) & 7, ai);
    w2c_g5WordsOut(out, heroes.index, 24);
    w2c_g5WordsOut(itemCount, &g->b->turn.economy.carried_count, 1);
    w2c_g5WordsOut(itemIds, g->b->turn.economy.carried, 30);
    memcpy(itemNames, g->b->turn.economy.carried_names, sizeof(g->b->turn.economy.carried_names));
}
