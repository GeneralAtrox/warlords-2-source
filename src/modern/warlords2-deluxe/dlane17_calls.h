#ifndef W2D_DLANE17_CALLS_H
#define W2D_DLANE17_CALLS_H

#include "block_hooks.h"

/* 1762:173b */
W2D_CALLEE(void, w2d_l17_updateArmy, (const uint8_t *a));
/* 7582:0cd6 */
W2D_CALLEE(void, w2d_l17_refreshHidden, (void));
/* 6fc5:024a */
W2D_CALLEE(int16_t, w2d_l17_neutralLinks, (int16_t a, uint8_t *b, const uint8_t *c));
/* 654d:0699 */
W2D_CALLEE(uint32_t, w2d_l17_sidePlan, (int16_t a));
/* 654d:06bc */
W2D_CALLEE(void, w2d_l17_mapRoutes, (void));
/* 1f05:0310 */
W2D_CALLEE(void, w2d_l17_readPlan, (int16_t a, uint32_t b, int16_t c));
/* 1f05:0481 */
W2D_CALLEE(void, w2d_l17_writePlan, (int16_t a, uint32_t b, int16_t c));
/* 98d6:0469 */
W2D_CALLEE(void, w2d_l17_clearPaths, (void));
/* 98d6:25e8 */
W2D_CALLEE(void, w2d_l17_scan, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
/* 73a3:1ac6 */
W2D_CALLEE(int16_t, w2d_l17_alternate, (int16_t a, int16_t b, int16_t c));
/* 73a3:1833 */
W2D_CALLEE(int16_t, w2d_l17_predict, (int16_t a, int16_t b));
/* 1bb7:0676 */
W2D_CALLEE(int16_t, w2d_l17_aiDice, (int16_t a, int16_t b, int16_t c));
/* a817:0c6a */
W2D_CALLEE(int16_t, w2d_l17_roadTerrain, (int16_t a, int16_t b));
/* 7582:0d1a */
W2D_CALLEE(void, w2d_l17_revealCity, (int16_t a));
/* a7d1:02b9 */
W2D_CALLEE(void, w2d_l17_clampPoint, (int16_t *a, int16_t *b));
/* b918:0046 */
W2D_CALLEE(void, w2d_l17_valley, (int16_t a));
/* b918:04d2 */
W2D_CALLEE(void, w2d_l17_valleyPeaks, (void));
/* b918:059e */
W2D_CALLEE(void, w2d_l17_valleyHills, (void));
/* 8c5b:0301 */
W2D_CALLEE(void, w2d_l17_surroundPeaks, (void));
/* a716:005f */
W2D_CALLEE(void, w2d_l17_river, (int16_t a, int16_t b, int16_t c));
/* a716:0673 */
W2D_CALLEE(void, w2d_l17_tidyRivers, (void));
/* 7ab4:0f6a */
W2D_CALLEE(void, w2d_l17_shore, (void));
/* 8c5b:0030 */
W2D_CALLEE(void, w2d_l17_tidyPeaks, (void));
/* a7d1:020f */
W2D_CALLEE(void, w2d_l17_prepare, (void));
/* 31de:0716 */
W2D_CALLEE(void, w2d_l17_lockFrame, (int16_t a));
/* 1605:07e9 */
W2D_CALLEE(int16_t, w2d_l17_openData, (int16_t a, uint32_t b, int16_t c));
/* 1f05:0310 */
W2D_CALLEE(void, w2d_l17_readData, (int16_t a, uint32_t b, uint16_t c));
/* 1f05:0300 */
W2D_CALLEE(void, w2d_l17_closeData, (int16_t a));
/* a7d1:0158 */
W2D_CALLEE(void, w2d_l17_buildMap, (int16_t a));
/* bec9:0000 */
W2D_CALLEE(void, w2d_l17_mapMessage, (uint32_t a, uint32_t b));
/* a7d1:0429 */
W2D_CALLEE(void, w2d_l17_progress, (int16_t a));
/* 951c:1265 */
W2D_CALLEE(void, w2d_l17_initMap, (void));
/* a7d1:027a */
W2D_CALLEE(void, w2d_l17_clearTerrain, (void));
/* 88d6:0000 */
W2D_CALLEE(uint8_t, w2d_l17_useGeomorphs, (void));
/* 88d6:0160 */
W2D_CALLEE(void, w2d_l17_geomorphs, (int16_t a));
/* 7ab4:0018 */
W2D_CALLEE(void, w2d_l17_coasts, (int16_t a));
/* 8c5b:0000 */
W2D_CALLEE(void, w2d_l17_mountains, (void));
/* b918:0000 */
W2D_CALLEE(void, w2d_l17_valleys, (void));
/* a716:0000 */
W2D_CALLEE(void, w2d_l17_rivers, (void));
/* 87a1:0000 */
W2D_CALLEE(void, w2d_l17_forests, (void));
/* 9690:0000 */
W2D_CALLEE(void, w2d_l17_marshes, (void));
/* a42a:0000 */
W2D_CALLEE(void, w2d_l17_cities, (void));
/* a42a:003f */
W2D_CALLEE(void, w2d_l17_structures, (void));
/* 98d6:0000 */
W2D_CALLEE(void, w2d_l17_moveCost, (void));
/* a817:0000 */
W2D_CALLEE(void, w2d_l17_roads, (void));
/* 951c:0014 */
W2D_CALLEE(void, w2d_l17_finishMap, (void));
/* 19c6:0114 */
W2D_CALLEE(void, w2d_l17_blit, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
/* 1000:5506 */
W2D_CALLEE(void, w2d_l17_formatPercent, (uint8_t *a, uint32_t b, int16_t c));
/* 295e:059f */
W2D_CALLEE(void, w2d_l17_progressText, (int16_t a, const uint8_t *b));
/* 26a9:0005 */
W2D_CALLEE(void, w2d_l17_refresh, (void));
/* a7d1:0214 */
W2D_CALLEE(void, w2d_l17_drawProgress, (int16_t a));
/* a42a:06c7 */
W2D_CALLEE(void, w2d_l17_capitals, (void));
/* addd:0014 */
W2D_CALLEE(void, w2d_l17_sideNames, (void));
/* addd:0069 */
W2D_CALLEE(void, w2d_l17_gold, (void));
/* a42a:02e4 */
W2D_CALLEE(void, w2d_l17_collectCities, (void));
/* 9d28:12db */
W2D_CALLEE(void, w2d_l17_initUnits, (void));
/* 7d09:0000 */
W2D_CALLEE(void, w2d_l17_attributes, (void));
/* a42a:038b */
W2D_CALLEE(void, w2d_l17_placeCity, (int16_t a));
/* 7d9b:0023 */
W2D_CALLEE(void, w2d_l17_dipGrid, (void));
/* 1b94:0211 */
W2D_CALLEE(void, w2d_l17_notify, (void));
/* 1e2b:0271 */
W2D_CALLEE(void, w2d_l17_clearBox, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 1cf2:0b33 */
W2D_CALLEE(void, w2d_l17_eraseButton, (int16_t a));
/* 7d9b:03f1 */
W2D_CALLEE(void, w2d_l17_dipPanel, (void));
/* 91a2:2f0b */
W2D_CALLEE(int16_t, w2d_l17_cityTotal, (void));
/* 73a3:1103 */
W2D_CALLEE(void, w2d_l17_restoreRally, (int16_t a, int16_t b));
/* 1762:17d9 */
W2D_CALLEE(void, w2d_l17_updateCity, (int16_t a));
/* 73a3:1044 */
W2D_CALLEE(int16_t, w2d_l17_startProduction, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 73a3:1d4c */
W2D_CALLEE(int16_t, w2d_l17_replaceSlot, (int16_t a));
/* 9d28:1138 */
W2D_CALLEE(void, w2d_l17_openUnits, (void));
/* 9d28:149d */
W2D_CALLEE(int16_t, w2d_l17_getPrice, (int16_t a, uint8_t *b, uint8_t *c, uint8_t *d, uint8_t *e, uint8_t *f));
/* 9d28:138d */
W2D_CALLEE(void, w2d_l17_buyUnit, (int16_t a, int16_t b, int16_t c));
/* 9d28:1662 */
W2D_CALLEE(void, w2d_l17_syncCity, (int16_t a));
/* 9d28:12d6 */
W2D_CALLEE(void, w2d_l17_closeUnits, (void));
/* 89e7:11f6 */
W2D_CALLEE(int16_t, w2d_l17_chooseAlly, (int16_t a));
/* 9d28:15c0 */
W2D_CALLEE(void, w2d_l17_unitStats, (int16_t a, uint8_t *b));
/* 81e1:047e */
W2D_CALLEE(int16_t, w2d_l17_getCity, (int16_t a, int16_t b));
/* a817:0cbd */
W2D_CALLEE(int16_t, w2d_l17_cityExit, (int16_t a, int16_t b, uint8_t *c));
/* a817:0e1e */
W2D_CALLEE(int16_t, w2d_l17_runRoad, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f));
/* a817:0277 */
W2D_CALLEE(void, w2d_l17_ports, (const uint8_t *a));
/* a817:06ba */
W2D_CALLEE(int16_t, w2d_l17_nearestCrossing, (const uint8_t *a, int16_t b, int16_t c));
/* b18b:0804 */
W2D_CALLEE(void, w2d_l17_findScenario, (const uint8_t *a));
/* 1000:2825 */
W2D_CALLEE(void, w2d_l17_makeDirectory, (const uint8_t *a));
/* 1f05:02e9 */
W2D_CALLEE(int16_t, w2d_l17_createFile, (const uint8_t *a, uint16_t b));
/* 1f05:0481 */
W2D_CALLEE(void, w2d_l17_writeName, (int16_t a, const uint8_t *b, uint16_t nb));
/* a304:0e78 */
W2D_CALLEE(void, w2d_l17_generateScenario, (void));
/* 1e2b:0000 */
W2D_CALLEE(void, w2d_l17_openDialog, (int16_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f));
/* 32a2:0141 */
W2D_CALLEE(uint32_t, w2d_l17_text, (int16_t a, int16_t b, int16_t c));
/* a95a:00d5 */
W2D_CALLEE(void, w2d_l17_showLabels, (uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g));
/* a7d1:0000 */
W2D_CALLEE(void, w2d_l17_generate, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f));
/* 80ea:025f */
W2D_CALLEE(void, w2d_l17_reindex, (void));
/* 1e2b:0205 */
W2D_CALLEE(void, w2d_l17_closeDialog, (void));
/* a42a:0a53 */
W2D_CALLEE(void, w2d_l17_paintCapital, (const uint8_t *a, int16_t b));
/* 9d28:153c */
W2D_CALLEE(void, w2d_l17_readUnit, (int16_t a, uint8_t *b, uint8_t *c, uint8_t *d, uint8_t *e));
/* a42a:11c7 */
W2D_CALLEE(int16_t, w2d_l17_cityValue, (int16_t a));
/* a42a:123c */
W2D_CALLEE(void, w2d_l17_describeCity, (int16_t a, int16_t b));
/* a42a:1776 */
W2D_CALLEE(void, w2d_l17_production, (int16_t a, int16_t b));
/* a42a:1ca6 */
W2D_CALLEE(void, w2d_l17_allies, (void));
/* a42a:1dbf */
W2D_CALLEE(void, w2d_l17_capitalUnits, (void));
/* 98d6:177c */
W2D_CALLEE(void, w2d_l17_setTerrain, (int16_t a, int16_t b));
/* a95a:00c7 */
W2D_CALLEE(void, w2d_l17_routeProgress, (int16_t a));
/* 73a3:084a */
W2D_CALLEE(int16_t, w2d_l17_rankRoutes, (int16_t a, uint8_t *b, uint8_t *c));
/* 7582:0bee */
W2D_CALLEE(int16_t, w2d_l17_approach, (int16_t a, uint8_t *b, uint8_t *c, int16_t d));
/* 98d6:265c */
W2D_CALLEE(void, w2d_l17_unlock, (void));
/* 98d6:0139 */
W2D_CALLEE(int16_t, w2d_l17_testMove, (const uint8_t *a));
/* a7d1:0440 */
W2D_CALLEE(void, w2d_l17_relock, (void));
/* a817:10ac */
W2D_CALLEE(void, w2d_l17_markNear, (uint32_t a, int16_t b, int16_t c));
/* 1000:3a4a */
W2D_CALLEE(uint32_t, w2d_l17_allocateRoads, (uint32_t a));
/* 951c:0000 */
W2D_CALLEE(void, w2d_l17_initRoads, (void));
/* a817:018d */
W2D_CALLEE(void, w2d_l17_crossings, (uint32_t a));
/* a817:0f75 */
W2D_CALLEE(int16_t, w2d_l17_pickPair, (uint32_t a, uint8_t *b, uint8_t *c));
/* a817:0d7c */
W2D_CALLEE(void, w2d_l17_connect, (uint32_t a, int16_t b, int16_t c));
/* 1000:3936 */
W2D_CALLEE(void, w2d_l17_releaseRoads, (uint32_t a));
/* 295e:059f */
W2D_CALLEE(void, w2d_l17_setLabel, (int16_t a, uint32_t b));
/* 253f:02ea */
W2D_CALLEE(void, w2d_l17_color, (int16_t a));
/* 22a6:0356 */
W2D_CALLEE(void, w2d_l17_vertical, (int16_t a, int16_t b, int16_t c));
/* 22a6:02f8 */
W2D_CALLEE(void, w2d_l17_horizontal, (int16_t a, int16_t b, int16_t c));
/* bb3d:0ed2 */
W2D_CALLEE(void, w2d_l17_banner, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
/* 267f:017f */
W2D_CALLEE(void, w2d_l17_shadow, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f));
/* 267f:0004 */
W2D_CALLEE(void, w2d_l17_rect, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 200e:024c */
W2D_CALLEE(void, w2d_l17_drawText, (int16_t a, int16_t b, int16_t c, uint32_t d, int16_t e, int16_t f, int16_t g, int16_t h, int16_t i));
/* 7d9b:0a42 */
W2D_CALLEE(void, w2d_l17_dipSummary, (uint8_t *a, uint8_t *b, uint8_t *c));
/* 1cf2:068b */
W2D_CALLEE(void, w2d_l17_button, (int16_t a, int16_t b));

#endif
