#include <string.h>

#include "pilot_ab2.h"
#include "pilot_e.h"
#include "pilot_y.h"
#include "pilot_z.h"
#include "startup.h"
#include "image_bridge.h"
#include "city_conquest.h"

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* Half the absolute price (record word +30) of the unit type held in production slot `slot` of the city record. */
static int16_t slotValue(const uint8_t *unitRecords, const uint8_t *record, uint16_t slot)
{
    uint8_t row[W2C_TYPE_BYTES] = {0};
    int16_t unit = (int8_t)record[(uint16_t)(slot + 22)];
    int16_t price, magnitude;
    w2c_armytypeLookup(unitRecords, unit, row);
    price = (int16_t)rd(row, 30);
    magnitude = (int16_t)((uint16_t)(price ^ (price >> 15)) - (uint16_t)(price >> 15));
    return (int16_t)(magnitude / 2);
}

/* 1.02 63fa:07d0 (city_sack_value): the sum of half the absolute price of every unit in the city's production slots
   after the first (slots 1 to count-1, cityProductionCount counting from the slot bytes at record +22); 0 for fewer
   than two units. Runs the live w2c_citySackValue on the 80 city records. */
int16_t w2c_citySackValueBlock(const uint8_t *unitRecords, const uint8_t *cities, int16_t city)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *turn = w2c_bridgeCombatTurn(b, unitRecords);
    w2c_bridgeCombatCitiesIn(b, NULL, cities, 80);
    return w2c_citySackValue(turn, city);
}

/* 1.02 63fa:0834 (city_pillage_value): half the absolute price of the last unit in the city's production slots
   (slot count-1); 0 when it has none. Runs the live w2c_cityPillageValue on the 80 city records. */
int16_t w2c_cityPillageValueBlock(const uint8_t *unitRecords, const uint8_t *cities, int16_t city)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cTurn *turn = w2c_bridgeCombatTurn(b, unitRecords);
    w2c_bridgeCombatCitiesIn(b, NULL, cities, 80);
    return w2c_cityPillageValue(turn, city);
}

/* 1.02 6536:07ad (guardian_fight_hero_dies): true when the guardian kills the hero in the ruin whose site record is
   `site` (guardian strength byte +0x1a, indexing the word table at 3c04:0x1007). The hero's carried items
   (heroBattleItems lists them with 796c:03d9 and adds the amounts of type 1) and his strength (+8), plus three for
   every army on his square (armies counted from the last down), less the guardian's number, five times over, plus
   90, is the figure a 1d100 roll must beat. `hero` is the far pointer at ds:0x5e5e. */
int16_t w2c_guardianKillsHeroBlock(W2cRandom *r, const uint8_t *site, uint8_t *hero, uint8_t *itemCount,
                                   uint8_t *itemIds, uint8_t *items, const uint8_t *armyCount,
                                   const uint8_t *armies, const uint8_t *strengthTable)
{
    (void)r;
    int16_t carried = w2c_heroBattleItemsBlock(hero, itemCount, itemIds, items);
    int16_t onSquare = 0, roll, limit;
    uint16_t n = rd(armyCount, 0);
    while (n != 0) {
        const uint8_t *a;
        n--;
        a = armies + (uint16_t)(n * 0x16);
        if (rd(a, 0) == rd(hero, 0) && rd(a, 2) == rd(hero, 2))
            onSquare++;
    }
    roll = W2C_ROLL(r, 1, 100, 0);
    limit = (int16_t)(onSquare * 3 +
                      ((int16_t)((int8_t)hero[8] + carried) - (int16_t)rd(strengthTable, (uint16_t)((int8_t)site[0x1a] * 2))) * 5 +
                      0x5a);
    return roll > limit ? 1 : 0;
}

/* 1.02 66d4:09f2 (update_site_map_colors): sets the first byte of each site's map tile (x word +0, y word +2, tile at
   y*0xe0 + x*2) to a colour: 0xb for a ruin-type site (+0x18 == 1); otherwise 0xa when the site's owner word (+0x1b)
   is set and either bit `player` of its seen mask (+0x1d) is set or the drawing flag (3c04:0x11e) is clear, 9 when
   it is set otherwise, 0xc when it is not. With the drawing flag set the colour file is loaded first, each tile is
   redrawn (834b:2785) and the drawing is finished (834b:2bb6). */
void w2c_updateSiteTilesBlock(int16_t player, const uint8_t *drawFlag, const uint8_t *siteCount,
                              const uint8_t *sites, uint8_t *tiles)
{
    int16_t i;
    if (rd(drawFlag, 0) != 0)
        W2C_CALL(w2c_loadMapColorFileBlocksab2)();
    for (i = 0; (int16_t)rd(siteCount, 0) > i; i++) {
        const uint8_t *s = sites + (uint16_t)(i * 0x1f);
        uint16_t colour, at;
        if (s[0x18] == 1) {
            colour = 0xb;
        } else if ((rd(s, 0x1b) != 0 && (rd(s, 0x1d) & (uint16_t)(1u << ((uint8_t)player & 0x1f))) != 0) ||
                   (rd(s, 0x1b) != 0 && rd(drawFlag, 0) == 0)) {
            colour = 0xa;
        } else {
            colour = rd(s, 0x1b) != 0 ? 9 : 0xc;
        }
        at = (uint16_t)(rd(s, 2) * 0xe0 + rd(s, 0) * 2);
        tiles[at] = (uint8_t)colour;
        if (rd(drawFlag, 0) != 0)
            W2C_CALL(w2c_drawSiteTileBlocksab2)(0, (int16_t)rd(s, 0), (int16_t)rd(s, 2));
    }
    if (rd(drawFlag, 0) != 0)
        W2C_CALL(w2c_finishSiteTilesBlocksab2)();
}

/* Adds a number to the side word at 3c04:0x10e3 + 2 * current side. */
static void addSideWord(uint8_t *sideWords, const uint8_t *side, int16_t amount)
{
    uint16_t at = (uint16_t)(rd(side, 0) * 2);
    wr(sideWords, at, (uint16_t)(rd(sideWords, at) + (uint16_t)amount));
}

/* 1.02 63fa:029f (city_raze): shows "<name> is in ruins!", turns the city selected at ds:0xa3c into ruins (649c:016b
   with its position), clears the busy word at ds:0xa3e and adds 1d15 + 10 to the current side's word at
   3c04:0x10e3, then runs quest check 2. `scratch` takes the message the original builds on its stack; it is put back. */
void w2c_razeCityBlock(W2cRandom *r, const uint8_t *selected, uint8_t *busy, const uint8_t *format,
                       const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles, const uint8_t *side,
                       uint8_t *sideWords, uint8_t *scratch)
{
    (void)r;
    uint8_t saved[80];
    const uint8_t *record = cities + (uint16_t)(rd(selected, 0) * 0x41);
    memcpy(saved, scratch, sizeof saved);
    W2C_CALL(w2c_sprintfNameBlocksab2)(scratch, format, record + 4);
    W2C_CALL(w2c_showMessageBlocksab2)(scratch);
    memcpy(scratch, saved, sizeof saved);
    W2C_CALL(w2c_flushDialogBlocksab2)();
    record = cities + (uint16_t)(rd(selected, 0) * 0x41);
    w2c_makeCityRuinsBlock((int16_t)rd(record, 0), (int16_t)rd(record, 2), cityCount, cities, tiles);
    W2C_CALL(w2c_refreshAfterCityBlocksab2)();
    W2C_CALL(w2c_redrawSyncBlocksab2)(1, 1, 0);
    wr(busy, 0, 0);
    addSideWord(sideWords, side, (int16_t)(W2C_ROLL(r, 1, 15, 0) + 10));
    W2C_CALL(w2c_checkQuestBlocks)(2, 0, 0, 0, 0);
}

/* 1.02 63fa:035e (city_sack) runs the live w2c_sackCity on the city selected at ds:0xa3c (the capture word at
   ds:0xa3e is the live capture_pending; the side types at 3c04:0xd0 the live levels). */
void w2c_sackCityBlock(int16_t edition, W2cRandom *r, const uint8_t *selected, uint8_t *busy, const uint8_t *side,
                       const uint8_t *sideTypes, uint8_t *sides, uint8_t *sideWords, uint8_t *loot, const uint8_t *unitRecords,
                       uint8_t *cities)
{
    W2cBridge *b = w2c_bridgeLootIn(r, side, sides, sideWords, unitRecords, cities, 80, NULL, loot);
    W2cTurn *t = &b->turn;
    b->rules.edition = (W2cSearchEdition)edition;
    w2c_bridgeWords8(t->levels, sideTypes);
    t->computer->combat->capture_pending = (int16_t)rd(busy, 0);
    w2c_sackCity(t, (int16_t)rd(selected, 0));
    wr(busy, 0, (uint16_t)t->computer->combat->capture_pending);
    w2c_bridgeLootOut(b, sides, sideWords, cities, 80, loot);
}

/* 1.02 63fa:046b (city_pillage) runs the live w2c_pillageCity the same way. */
void w2c_pillageCityBlock(int16_t edition, W2cRandom *r, const uint8_t *selected, uint8_t *busy, const uint8_t *side,
                          const uint8_t *sideTypes, uint8_t *sides, uint8_t *sideWords, uint8_t *loot, const uint8_t *unitRecords,
                          uint8_t *cities)
{
    W2cBridge *b = w2c_bridgeLootIn(r, side, sides, sideWords, unitRecords, cities, 80, NULL, loot);
    W2cTurn *t = &b->turn;
    b->rules.edition = (W2cSearchEdition)edition;
    w2c_bridgeWords8(t->levels, sideTypes);
    t->computer->combat->capture_pending = (int16_t)rd(busy, 0);
    w2c_pillageCity(t, (int16_t)rd(selected, 0));
    wr(busy, 0, (uint16_t)t->computer->combat->capture_pending);
    w2c_bridgeLootOut(b, sides, sideWords, cities, 80, loot);
}
