#include "pilot_y.h"
#include <string.h>
#include "image_bridge.h"
#include "startup.h"
#include "turn.h"
#include "hero_inventory.h"

W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 7563:08c7 (FUN_7563_08c7): the live w2c_pickUpHeroItem. sites is the item table from its location byte
   (3c04:0xcff, records of 0x1d bytes: location +0, carrier word +1); rec the holder's far pointer, an army record
   of the block when it lies on one; seen the overlay at 29d9:0. */
void w2c_pickUpHeroItemBlock(const uint8_t *rec, int16_t index, const uint8_t *armies, const uint8_t *armyCount,
                             uint8_t *sites, uint8_t *seen)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cSelectedArmy other;
    const W2cSelectedArmy *holder = &other;
    uintptr_t at = (uintptr_t)rec - (uintptr_t)armies;
    memset(&other, 0, sizeof(other));
    other.position.x = (int16_t)rd(rec, 0);
    other.position.y = (int16_t)rd(rec, 2);
    w2c_bridgeFullArmiesIn(b, (int16_t)rd(armyCount, 0), armies);
    if ((uintptr_t)rec >= (uintptr_t)armies && at < 1000u * W2C_BRIDGE_ARMY && at % W2C_BRIDGE_ARMY == 0)
        holder = &b->armies[at / W2C_BRIDGE_ARMY];
    for (int i = 0; i < 10; ++i) {
        b->items[i].location = (int8_t)sites[i * 0x1d];
        b->items[i].carrier = (int16_t)rd(sites, (uint32_t)(i * 0x1d + 1));
    }
    w2c_bridgeNewWorld(b, NULL, seen, NULL);
    w2c_pickUpHeroItem(&b->turn, holder, index);
    if (index < 0)
        return;
    sites[(uint16_t)(index * 0x1d)] = (uint8_t)b->items[index].location;
    wr(sites, (uint16_t)(index * 0x1d + 1), (uint16_t)b->items[index].carrier);
}

/* 1.02 66d4:091e (mark_rich_sites): site records (0x1f bytes from 3c04:0x829) get flag word +3 = 0 and word +5 = 0xff
   for all sites (count word 3c04:0x80f); then count * 3 / 10 sites chosen by dice(1, count, -1) among those not of type 1
   and not yet flagged get +3 = 1, and +5 = 0 when the word 3c04:0x11e is set. */
void w2c_markRichSitesBlock(W2cRandom *r, const uint8_t *siteCount, uint8_t *sites, const uint8_t *flag)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cSiteSetup setup = {0};
    int16_t count = (int16_t)rd(siteCount, 0);
    int16_t n = count < 0 ? 0 : count > W2C_GAME_SITES ? W2C_GAME_SITES : count;

    for (int16_t si = 0; si < n; ++si) {
        b->sites[si].type = sites[si * 0x1f];
        b->sites[si].rich = rd(sites, (uint16_t)(si * 0x1f + 3));
        b->sites[si].revealed_to = rd(sites, (uint16_t)(si * 0x1f + 5));
    }
    b->world.site_count = count;
    b->turn.hide_sites = (int16_t)rd(flag, 0);
    setup.sites = b->sites;
    setup.random = r;
    w2c_markRichSites(&b->turn, &setup);
    for (int16_t si = 0; si < n; ++si) {
        wr(sites, (uint16_t)(si * 0x1f + 3), b->sites[si].rich);
        wr(sites, (uint16_t)(si * 0x1f + 5), b->sites[si].revealed_to);
    }
}

W2C_CALLEE(void, w2c_selectPlanSuppliersBlocksy, (int16_t plan));

/* 1.02 5f19:0aed (FUN_5f19_0aed): runs the live w2c_refreshPlanSuppliers for the side at 3c04:0x110 (the AI record
   is that side's). The city records start at 3c04:0x157d; the unit table is at ds:0x45c4 and the enhanced words at
   3c04:0xf0, which the supplier choice reads. */
void w2c_refreshPlanSuppliersBlock(const uint8_t *cityCount, uint8_t *cities, const uint8_t *side, uint8_t *ai,
                                   const uint8_t *types, const uint8_t *enhanced)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int me = (int)rd(side, 0) & 7;
    int count = (int)rd(cityCount, 0);
    w2c_bridgeAiCitiesRaw(g, cities, 100);
    g->b->rules.city_count = (int16_t)(count > 100 ? 100 : count);
    memcpy(g->b->traits, types, 60);
    w2c_bridgeWordsIn(g->b->turn.enhanced, enhanced, 8);
    w2c_bridgeAiPlayerIn(g, me, ai);
    g->b->rules.current_side = (int16_t)me;
    w2c_refreshPlanSuppliers(&g->b->turn);
    w2c_bridgeAiPlayerOut(g, me, ai);
    w2c_bridgeAiCitiesRawOut(g, cities);
}

/* The original dice (7ecb:02bf) on the same random state, as the live start-up rolls. */
static int16_t garrisonDie(void *context, int16_t faces, int16_t adjustment)
{
    (void)context;
    return W2C_CALL(w2c_diceBlocks)(1, faces, adjustment);
}

/* 1.02 6bd8:00cc (setup_garrisons): the live w2c_setupGarrisons on the cities (3c04:0x157b), map tiles and classes,
   the whole army block (2e1d:0x8880, 1000 records; count 3c04:0x181), the current side (0x110), the side golds
   (0x185), the enhanced words (0xf0), unit traits (ds:0x45c4), the neutral level (0x11a) and the round (0x135).
   The mode table (ds:0xd60) and the three weight tables are constants of the live code. */
void w2c_setupGarrisonsBlock(const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles, const uint8_t *classes,
                             const uint8_t *turn, const uint8_t *modes, uint8_t *armies, uint8_t *armyCount,
                             const uint8_t *side, const uint8_t *sides, const uint8_t *enhanced,
                             const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                             const uint8_t *movementWeight, const uint8_t *round)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cStartup s;
    (void)modes;
    (void)timeWeight;
    (void)strengthWeight;
    (void)movementWeight;
    w2c_bridgeCitiesRawIn(b, w2c_bridgeWord(cityCount, 0), cities);
    w2c_bridgeTilesIn(b, tiles, W2C_GAME_CELLS);
    w2c_bridgeClassesIn(b, classes);
    w2c_bridgeArmiesIn(b, 1000, armies);
    b->world.army_count = w2c_bridgeWord(armyCount, 0);
    b->rules.current_side = w2c_bridgeWord(side, 0);
    w2c_bridgeSidesIn(b, sides);
    w2c_bridgeWords8(b->turn.enhanced, enhanced);
    memcpy(b->traits, traits, sizeof b->traits);
    b->turn.neutral_level = w2c_bridgeWord(turn, 0);
    b->turn.round = (uint16_t)w2c_bridgeWord(round, 0);
    memset(&s, 0, sizeof s);
    s.turn = &b->turn;
    s.cities = b->cities;
    s.defence = b->defence;
    s.die = garrisonDie;
    w2c_setupGarrisons(&s);
    w2c_bridgeCitiesRawOut(b, b->rules.city_count, cities);
    w2c_bridgeTilesOut(b, tiles, W2C_GAME_CELLS);
    w2c_bridgeArmiesOut(b, 1000, armies);
    w2c_bridgePut(armyCount, 0, b->world.army_count);
}
