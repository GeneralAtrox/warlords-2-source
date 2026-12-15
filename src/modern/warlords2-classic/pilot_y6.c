#include "pilot_y.h"
#include "image_bridge.h"

W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 7563:08c7 (FUN_7563_08c7): `index` >= 0: site record `index` (0x1d bytes from 3c04:0xcff) gets state 3 and,
   when `rec` is the army record number s of the army block (the last such s, scanning from the army count down), s in
   its word +1. For an index below 8 the tile (words +0, +2 of `rec`) loses bit 6 of its seen byte. */
void w2c_pickUpHeroItemBlock(const uint8_t *rec, int16_t index, const uint8_t *armies, const uint8_t *armyCount,
                             uint8_t *sites, uint8_t *seen)
{
    if (index < 0)
        return;
    sites[(uint16_t)(index * 0x1d)] = 3;
    for (int16_t si = (int16_t)rd(armyCount, 0); si-- > 0;)
        if (rec == armies + si * 0x16) {
            wr(sites, (uint16_t)(index * 0x1d + 1), (uint16_t)si);
            break;
        }
    if (index < 8)
        seen[(uint16_t)(rd(rec, 2) * 0x70 + rd(rec, 0))] &= 0xbf;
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

/* 1.02 5f19:0aed (FUN_5f19_0aed): each of the current side's cities (owner byte +0x15 against word 3c04:0x110)
   whose AI state (byte +0x56 + city of the AI block, far pointer ds:0x40ee) is 6 gets state 8 and its vector flag
   word +0x31 cleared; then each of plans 3..0 whose word at +0x24c + plan * 0x5c is nonzero is handed to
   selectPlanSuppliers (5f19:0b72), an original callee. */
void w2c_refreshPlanSuppliersBlock(const uint8_t *cityCount, uint8_t *cities, const uint8_t *side, uint8_t *ai)
{
    for (int16_t cx = (int16_t)rd(cityCount, 0); cx-- > 0;) {
        uint8_t *c = cities + (uint16_t)(cx * 0x41);
        if ((int8_t)c[0x15] != (int16_t)rd(side, 0))
            continue;
        if (ai[0x56 + cx] != 6)
            continue;
        ai[0x56 + cx] = 8;
        wr(c, 0x31, 0);
    }
    for (int16_t si = 3; si >= 0; --si)
        if (rd(ai, (uint16_t)(0x24c + si * 0x5c)) != 0)
            W2C_CALL(w2c_selectPlanSuppliersBlocksy)(si);
}

/* 1.02 6bd8:00cc (setup_garrisons): for each city (from the last) standing on a city tile: a neutral one (owner 15)
   gets a production for the level picked by dice(1, 4, turn - 2) capped at 3 (level 3 for other owners; no level at
   turn 0, which makes the garrison army at once): bestProductionFor mode word [0xd60 + level * 2], then its first
   production type becomes that of the slot found for it and produceGarrison runs. A city with no production (or turn
   0) gets an army of type 11 for side 15 at its tile with strength byte +8 = 1. bestProductionFor's fourth word is
   the caller's saved DI in the original; taken as 0. */
void w2c_setupGarrisonsBlock(const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles, const uint8_t *classes,
                             const uint8_t *turn, const uint8_t *modes, uint8_t *armies, uint8_t *armyCount,
                             const uint8_t *side, const uint8_t *sides, const uint8_t *enhanced,
                             const uint8_t *traits, const uint8_t *timeWeight, const uint8_t *strengthWeight,
                             const uint8_t *movementWeight)
{
    for (int16_t di = (int16_t)rd(cityCount, 0); di-- > 0;) {
        uint8_t *c = cities + (uint16_t)(di * 0x41);
        if (classes[tiles[(uint16_t)((int16_t)rd(c, 2) * 0xe0 + rd(c, 0) * 2)]] != 0xa)
            continue;
        int16_t makeArmy = 0, level = 3;
        if (c[0x15] == 0xf) {
            if (rd(turn, 0) == 0) {
                makeArmy = 1;
            } else if ((int16_t)rd(turn, 0) >= 1) {
                level = W2C_CALL(w2c_diceBlocks)(1, 4, (int16_t)(rd(turn, 0) - 2));
                if (level > 3)
                    level = 3;
            }
        }
        if (!makeArmy) {
            if (w2c_bestProductionForBlock(di, (int16_t)rd(modes, (uint16_t)(level * 2)), -1, 0, cities, side, sides,
                                           enhanced, traits, timeWeight, strengthWeight, movementWeight)) {
                int16_t slot = w2c_citySlotOfTypeBlock(di, (int8_t)c[0x2c], cities);
                c[0x2c] = c[0x16 + slot];
                w2c_produceGarrisonBlock(di, cities, armies, armyCount, side, enhanced, tiles);
            } else {
                makeArmy = 1;
            }
        }
        if (makeArmy) {
            uint8_t *rec = w2c_allocateArmyBlock(armies, armyCount, side);
            if (rec != NULL) {
                rec[5] = 0xf;
                rec[4] = 0xb;
                wr(rec, 0, rd(c, 0));
                wr(rec, 2, rd(c, 2));
                rec[8] = 1;
            }
        }
    }
}
