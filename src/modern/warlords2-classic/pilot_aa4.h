#ifndef WARLORDS2_CLASSIC_PILOT_AA4_H
#define WARLORDS2_CLASSIC_PILOT_AA4_H
#include <stdint.h>

#include "block_hooks.h"
#include "path_cache.h"
#include "pilot_i.h"
#include "pilot_n.h"
#include "pilot_r.h"
#include "pilot_v.h"
#include "pilot_xh.h"
#include "pilot_z.h"
#include "random.h"

/* Round 6, agent aa, group 4: block forms of the computer's garrison, rescue and ruin routines (57ea, 59bf,
   5ad0, 5ca7, 5db9). Globals are passed as pointers to blocks with the original byte layout; memory handles and
   original callees follow block_hooks.h. `ai` is the block the far pointer at ds:0x40ee points at, `armies` the
   block at 2e1d:0x8880 (22-byte records), `cities` the block at 3c04:0x157b (word count, then 0x41-byte
   records), `tiles` the map cells at 2e1d:0 (0xe0 bytes per row, two bytes per cell) and `classes` the terrain
   class table at 3c04:0x710. */

/* 1.02 5db9:0656: copies a city's six neighbour numbers and six distances out of the shared AI data block. */
W2C_CALLEE(int16_t, w2c_cityNeighboursBlocksaa4, (int16_t city, uint16_t match, uint8_t *list, uint8_t *distances));
/* 1.02 67cc:16cd: drops a dead hero's items at x, y. */
W2C_CALLEE(void, w2c_dropDeadHeroItemsBlocksaa4, (uint8_t *army, int16_t x, int16_t y));
/* 1.02 5ca7:10a1: redraws the map around x, y when the view shows it. */
W2C_CALLEE(void, w2c_redrawArmyTileBlocksaa4, (int16_t x, int16_t y));

int16_t w2c_cityApproachCostBlock(int16_t city, int16_t *outX, int16_t *outY, const uint8_t *weights,
                                  int16_t longRange, const uint8_t *cities, const uint8_t *directions);
int16_t w2c_wantedGarrisonBlock(int16_t city, const uint8_t *side, const uint8_t *cities, const uint8_t *diplomacy,
                                const uint8_t *classes, const uint8_t *tiles, uint8_t *scratch,
                                uint8_t **links, uint8_t **locked);
int16_t w2c_rankGarrisonBlock(int16_t city, int16_t count, int16_t *input, int16_t *sorted,
                              const uint8_t *frontTable, const uint8_t *ai, const uint8_t *units,
                              const uint8_t *armies);
int16_t w2c_chooseRescueCityBlock(int16_t partySize, const uint8_t *pathReady, uint8_t **pathHandle,
                                  uint8_t **pathPointer, const uint8_t *cities, const uint8_t *side,
                                  const uint8_t *classes, const uint8_t *tiles, const uint8_t *diplomacy,
                                  const uint8_t *ai, const uint8_t *directions);
void w2c_disbandComputerArmyBlock(int16_t index, int16_t redraw, uint8_t *armies);
void w2c_reviewGarrisonsBlock(const uint8_t *side, const uint8_t *cities, const uint8_t *ai);

/* 1.02 57ea:00b5 (ai_neutral_targets): one pass of neutral-target dispatch; nonzero when it processed targets. */
W2C_CALLEE(int16_t, w2c_neutralTargetsBlocksaa4, (int16_t pass, uint8_t *reservations));
/* 1.02 59bf:084d (ai_data_init): initialises the side block the far pointer at ds:0x40ee points at. */
W2C_CALLEE(void, w2c_initComputerPlayerBlocksaa4, (int16_t player));

/* 1.02 57ea:0981: the distance from x, y to the nearest class-10 city of `side` (the owner filter). */
W2C_CALLEE(int16_t, w2c_nearestCityDistanceBlocksaa4, (int16_t x, int16_t y, int16_t side));
/* 1.02 5ca7:015e (remove_unit): the original of w2c_disbandComputerArmyBlock. */
W2C_CALLEE(void, w2c_disbandComputerArmyBlocksaa4, (int16_t index, int16_t redraw));
/* 1.02 5ca7:00ca: removes every army of an eight-word list (-1 for none); with `redraw` the map is refreshed. */
W2C_CALLEE(void, w2c_disbandStackBlocksaa4, (int16_t *list, int16_t redraw));
/* 1.02 623c:12c9: fills `list` with the current side's armies on x, y whose moves byte is at least minMoves. */
W2C_CALLEE(int16_t, w2c_collectStackAtTileBlocksaa4, (int16_t x, int16_t y, int16_t *list, int16_t minMoves));
/* 1.02 5ad0:0f3c: the original of w2c_chooseRescueCityBlock. */
W2C_CALLEE(int16_t, w2c_chooseRescueCityBlocksaa4, (int16_t partySize));

/* 1.02 57ea:177f: searches for a scouting target of army `army`; see w2c_findRuinAllySearchBlock. */
W2C_CALLEE(int16_t, w2c_findRuinAllySearchBlocksaa4, (int16_t army, int16_t *x, int16_t *y, int16_t *priority,
                                                      int16_t *nearX, int16_t *nearY));
/* 1.02 57ea:10a8: sends the scout `army` against an assault city near x, y; nonzero when it does. */
W2C_CALLEE(int16_t, w2c_findScoutAssaultBlocksaa4, (int16_t army, int16_t x, int16_t y));
/* 1.02 57ea:12eb: the scout `army` visits a temple near x, y; nonzero when it does. */
W2C_CALLEE(int16_t, w2c_visitScoutTempleBlocksaa4, (int16_t army, int16_t x, int16_t y));
/* 1.02 57ea:1581: marches the scout `army` towards x, y. */
W2C_CALLEE(void, w2c_marchScoutBlocksaa4, (int16_t army, int16_t x, int16_t y));
/* 1.02 57ea:164e: picks a city site for the flier `army`, giving x and y; nonzero when found. */
W2C_CALLEE(int16_t, w2c_pickNearbyCitySiteBlocksaa4, (int16_t army, int16_t *x, int16_t *y));
/* 1.02 57ea:0935: the first neutral city not reserved (100-byte table) for `city`; 255 for none. */
W2C_CALLEE(int16_t, w2c_unreservedNeutralBlocksaa4, (int16_t city, uint8_t *reservations));

/* 1.02 57ea:1bab: for a city square near the army, may set the search priority to 1 and a nearby target. */
W2C_CALLEE(void, w2c_markTargetNearFlaggedTileBlocksaa4, (int16_t army, int16_t x, int16_t y, int16_t *priority,
                                                          int16_t *nearX, int16_t *nearY));
/* 1.02 57ea:1c9d: for a temple square near the army, may set the search priority to 2 and a nearby target. */
W2C_CALLEE(void, w2c_findFlaggedNeighbourBlocksaa4, (int16_t army, int16_t x, int16_t y, int16_t *priority,
                                                     int16_t *nearX, int16_t *nearY));
/* 1.02 1a8b:0acc: the map distance between two squares. */
W2C_CALLEE(int16_t, w2c_mapDistanceBlocksaa4, (int16_t x1, int16_t y1, int16_t x2, int16_t y2));

int16_t w2c_findRuinAllySearchBlock(W2cRandom *r, int16_t army, int16_t *outX, int16_t *outY, int16_t *priority,
                                    int16_t *nearX, int16_t *nearY, const uint8_t *armies, const uint8_t *cities,
                                    const uint8_t *tiles, const uint8_t *classes, const uint8_t *side,
                                    const uint8_t *scan, const uint8_t *seen, const uint8_t *moveCost);
/* Original callees of w2c_positionCityGarrisonBlock. */
W2C_CALLEE(void, w2c_assignPlansAtTileBlocksaa4, (int16_t x, int16_t y));                     /* 6087:0427 */
W2C_CALLEE(void, w2c_redistributeItemsBlocksaa4, (int16_t *heroes));                          /* 6087:17db */
W2C_CALLEE(int16_t, w2c_nearestArmyDistanceBlocksaa4, (int16_t x, int16_t y, int16_t flag)); /* 57ea:0a3e */
W2C_CALLEE(void, w2c_scoutFromCityBlocksaa4, (int16_t index, int16_t flag));                 /* 57ea:0e4b */
W2C_CALLEE(int16_t, w2c_wantedGarrisonBlocksaa4, (int16_t city));                            /* 5ca7:0a3d */
W2C_CALLEE(int16_t, w2c_rankGarrisonBlocksaa4, (int16_t city, int16_t count, int16_t *input, int16_t *sorted)); /* 5ca7:0b5c */

/* 1.02 5ca7:023f: puts the armies on and around a city's top-left square in order and disbands the surplus. */
int16_t w2c_positionCityGarrisonBlock(W2cRandom *r, int16_t city, int16_t force, uint8_t **ai, uint8_t *armies,
                                      uint8_t *tiles, const uint8_t *cities, const uint8_t *armyCount,
                                      const uint8_t *side, const uint8_t *units, const uint8_t *gold,
                                      const uint8_t *economy, const uint8_t *hidden, const uint8_t *distribute,
                                      const uint8_t *offsets, uint8_t **selected, uint8_t *scratch);
void w2c_sendRuinScoutBlock(int16_t army, int16_t city, uint8_t *armies, const uint8_t *cities, const uint8_t *units,
                            int16_t *scratch);
void w2c_sendStrandedArmyHomeBlock(int16_t index, const uint8_t *side, const uint8_t *armies, const uint8_t *units,
                                   const uint8_t *hero, const uint8_t *scan, const uint8_t *leader, int16_t *list);

/* 1.02 7715:006a: reads the computer card file of `side` (0x67 bytes) into `buffer`. */
W2C_CALLEE(void, w2c_loadComputerCardBlocksaa4, (int16_t side, uint8_t *buffer));

void w2c_applyComputerCardBlock(W2cRandom *r, int16_t mode, int16_t side, uint8_t *ai, const uint8_t *loaded,
                                const uint8_t *levels, uint8_t *grades, uint8_t *card);
void w2c_dispatchNeutralExpeditionsBlock57ea0000(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies,
                                                 const uint8_t *cityCount, uint8_t *scratch);
void w2c_initComputerPlayersBlock(uint8_t *allocated, uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3,
                                  uint8_t **h4, uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai);
void w2c_recordDefenderBattleBlock(int16_t x, int16_t y, const uint8_t *defenderPointers,
                                   const uint8_t *attackerPointer, const uint8_t *armies, const uint8_t *tiles,
                                   const uint8_t *classes, const uint8_t *deadFlags, const uint8_t *defenderCount,
                                   const uint8_t *currentSide, const uint8_t *keepLock, uint8_t *allocated,
                                   uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4,
                                   uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai, uint8_t **lockResult);
#endif
