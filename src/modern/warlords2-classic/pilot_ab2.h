#ifndef WARLORDS2_CLASSIC_PILOT_AB2_H
#define WARLORDS2_CLASSIC_PILOT_AB2_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_r.h"

/* Round 6, agent ab2: block forms of older rebuilds (city sack, pillage and raze, ruins, temples, site tiles and
   the item pool). Globals are pointers to blocks with the original byte layout (army 0x16 bytes from 2e1d:0x8880,
   city 0x41 from 3c04:0x157d with its count at 0x157b, site 0x1f from 3c04:0x811 with its count at 0x80f, item 0x1d
   from 3c04:0xce9, side 0x14 from 3c04:0x185); callees without a block form run as originals. */

/* Original callees (hooks in pilot_ab2h.c). */
W2C_CALLEE(int16_t, w2c_sprintfNameBlocksab2, (uint8_t *buffer, const uint8_t *format, const uint8_t *name));
W2C_CALLEE(void, w2c_showMessageBlocksab2, (const uint8_t *message));
W2C_CALLEE(void, w2c_flushDialogBlocksab2, (void));
W2C_CALLEE(void, w2c_refreshAfterCityBlocksab2, (void));
W2C_CALLEE(void, w2c_redrawSyncBlocksab2, (int16_t a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_autoUiLootBlocksab2, (int16_t kind));
W2C_CALLEE(void, w2c_loadMapColorFileBlocksab2, (void));
W2C_CALLEE(void, w2c_drawSiteTileBlocksab2, (int16_t a, int16_t x, int16_t y));
W2C_CALLEE(void, w2c_finishSiteTilesBlocksab2, (void));

W2C_CALLEE(uint32_t, w2c_getStringBlocksab2, (int16_t id, int16_t index));
W2C_CALLEE(int16_t, w2c_sprintfPlainBlocksab2, (uint8_t *buffer, uint32_t format));
W2C_CALLEE(int16_t, w2c_sprintfCountBlocksab2, (uint8_t *buffer, uint32_t format, int16_t count));
W2C_CALLEE(void, w2c_showMessageTitleBlocksab2, (const uint8_t *message, uint32_t title));
W2C_CALLEE(void, w2c_addHeroExperienceBlocksab2, (uint8_t *hero, int16_t points));

W2C_CALLEE(void, w2c_prepareRuinSearchBlocksab2, (void));
W2C_CALLEE(void, w2c_logEventBlocksab2, (int16_t side, int16_t kind, int16_t a, int16_t b, const uint8_t *name));
W2C_CALLEE(void, w2c_dropHeroItemsBlocksab2, (uint8_t *hero, int16_t x, int16_t y));
W2C_CALLEE(void, w2c_refreshMapOwnersBlocksab2, (void));
W2C_CALLEE(uint32_t, w2c_typeNameBlocksab2, (int16_t type));
W2C_CALLEE(int16_t, w2c_sprintfArmiesManyBlocksab2, (uint8_t *dest, uint32_t format, int16_t count, uint32_t typeName, const uint8_t *heroName));
W2C_CALLEE(int16_t, w2c_sprintfArmiesOneBlocksab2, (uint8_t *dest, uint32_t format, uint32_t typeName, const uint8_t *heroName));
W2C_CALLEE(int16_t, w2c_sprintfGoldBlocksab2, (uint8_t *dest, uint32_t format, const uint8_t *heroName, int16_t gold));
W2C_CALLEE(int16_t, w2c_sprintfNamesBlocksab2, (uint8_t *dest, uint32_t format, const uint8_t *first, const uint8_t *second));
W2C_CALLEE(void, w2c_hideCursorBlocksab2, (void));
W2C_CALLEE(void, w2c_showCursorBlocksab2, (void));
W2C_CALLEE(void, w2c_centerMapBlocksab2, (int16_t x, int16_t y, int16_t flag));
W2C_CALLEE(void, w2c_ruinIntroBlocksab2, (int16_t site));
W2C_CALLEE(void, w2c_soundDramaticBlocksab2, (int16_t kind));
W2C_CALLEE(void, w2c_ruinMessageBlocksab2, (const uint8_t *message));
W2C_CALLEE(void, w2c_ruinTextBlocksab2, (uint32_t text));
W2C_CALLEE(void, w2c_ruinPauseBlocksab2, (int16_t a, int16_t b));
W2C_CALLEE(void, w2c_ruinContinueBlocksab2, (int16_t flag));

W2C_CALLEE(void, w2c_aiSageVisitBlocksab2, (int16_t site));
W2C_CALLEE(void, w2c_sageVisitBlocksab2, (int16_t site));
W2C_CALLEE(void, w2c_autoUiTempleBlocksab2, (void));
W2C_CALLEE(void, w2c_blessTempleBlocksab2, (int16_t site));
W2C_CALLEE(void, w2c_ruinSearchBlocksab2, (uint8_t *site, int16_t x, int16_t y));

int16_t w2c_citySackValueBlock(const uint8_t *unitRecords, const uint8_t *cities, int16_t city);
int16_t w2c_cityPillageValueBlock(const uint8_t *unitRecords, const uint8_t *cities, int16_t city);
int16_t w2c_guardianKillsHeroBlock(W2cRandom *r, const uint8_t *site, uint8_t *hero, uint8_t *itemCount,
                                   uint8_t *itemIds, uint8_t *items, const uint8_t *armyCount,
                                   const uint8_t *armies, const uint8_t *strengthTable);
void w2c_updateSiteTilesBlock(int16_t player, const uint8_t *drawFlag, const uint8_t *siteCount,
                              const uint8_t *sites, uint8_t *tiles);
void w2c_razeCityBlock(W2cRandom *r, const uint8_t *selected, uint8_t *busy, const uint8_t *format,
                       const uint8_t *cityCount, uint8_t *cities, uint8_t *tiles, const uint8_t *side,
                       uint8_t *sideWords, uint8_t *scratch);
void w2c_sackCityBlock(int16_t edition, W2cRandom *r, const uint8_t *selected, uint8_t *busy, const uint8_t *side,
                       const uint8_t *sideTypes, uint8_t *sides, uint8_t *sideWords, uint8_t *loot,
                       const uint8_t *unitRecords, uint8_t *cities);
void w2c_pillageCityBlock(int16_t edition, W2cRandom *r, const uint8_t *selected, uint8_t *busy, const uint8_t *side,
                          const uint8_t *sideTypes, uint8_t *sides, uint8_t *sideWords, uint8_t *loot,
                          const uint8_t *unitRecords, uint8_t *cities);
void w2c_blessArmiesAtTempleBlock(int16_t temple, const uint8_t *twoMarked, const uint8_t *siteCount,
                                  const uint8_t *sites, uint8_t *leader, uint8_t *a0, uint8_t *a1, uint8_t *a2,
                                  uint8_t *a3, uint8_t *a4, uint8_t *a5, uint8_t *a6, uint8_t *a7,
                                  uint8_t *message, const uint8_t *side, const uint8_t *sideTypes,
                                  const uint8_t *humanOverride);
void w2c_searchRuinBlock(W2cRandom *r, uint8_t *site, int16_t x, int16_t y, uint8_t *heroSlot, const uint8_t *side,
                         const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *siteBlock,
                         uint8_t *tiles, uint8_t *items, const uint8_t *names, const uint8_t *monsterNames,
                         uint8_t *sides, uint8_t *stats, uint8_t *itemCount, uint8_t *itemIds, uint8_t *message,
                         uint8_t *armies, uint8_t *armyCount, const uint8_t *strengthTable, uint8_t *scratch);
void w2c_selectedTempleBlock(uint8_t *leader, uint8_t *hero, uint8_t *lastX, uint8_t *lastY, uint8_t *tiles,
                             const uint8_t *classes, const uint8_t *siteBlock, const uint8_t *names,
                             const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride);
#endif
