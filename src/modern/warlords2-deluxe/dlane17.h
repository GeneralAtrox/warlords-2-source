#ifndef W2D_DLANE17_H
#define W2D_DLANE17_H

#include "dlane17_calls.h"

void w2d_rmClearTerrain(uint8_t *ws, uint8_t *flags);
void w2d_rmRandomSideNames(uint32_t *seed, const uint8_t *ws, uint8_t *names);
void w2d_rmRandomGold(uint32_t *seed, uint8_t *accounts);
void w2d_rmReadCityTiles(uint32_t *seed, const uint8_t *tiles, uint8_t *table);
int16_t w2d_rmFindCityInArea(int16_t area, uint32_t *seed, const uint8_t *table);
int16_t w2d_rmRandomCityValue(int16_t index, uint32_t *seed, const uint8_t *cities, const uint8_t *flags);
int16_t w2d_rmPickRoadStart(int16_t x, int16_t y, int16_t *point, uint32_t *seed, const int16_t *offsets);
int16_t w2d_rmPickRoadPair(uint8_t *work, int16_t *from, int16_t *to, uint32_t *seed, const int16_t *count, const uint8_t *cities);
void w2d_setTestGroup(const int16_t *list, const uint8_t *armies, uint8_t *mode, uint8_t *group);
int16_t w2d_collectAiGroup(int16_t x, int16_t y, int16_t *out, int16_t minimum, const uint8_t *side, const int16_t *count, const uint8_t *armies, uint8_t *mode, uint8_t *group);
int16_t w2d_collectAssignedGroup(int16_t x, int16_t y, int16_t *out, int16_t task, int16_t id, int16_t minimum, const uint8_t *side, const int16_t *count, const uint8_t *armies, uint8_t *mode, uint8_t *group);
void w2d_setAiDestination(uint8_t *army, int16_t kind, int16_t id, const uint8_t *state);
void w2d_updateHiddenCityFlag(int16_t city, uint8_t *plan, const uint8_t *cities, const uint8_t *flags);
void w2d_updateHiddenStatus(const int16_t *hidden, const int16_t *count, uint8_t *plan);
void w2d_updateCitySearchStatus(const int16_t *count, uint8_t *plan, uint8_t *links);
void w2d_saveStrategyPlans(int16_t file, const uint32_t *routes);
void w2d_loadStrategyPlans(int16_t file, const uint32_t *routes);
int16_t w2d_scanGarrisonTarget(int16_t x, int16_t y, const int16_t *scan);
int16_t w2d_chooseGarrisonTarget(int16_t city, int16_t x, int16_t y, const uint8_t *state, const int16_t *army, const int16_t *scan);
void w2d_rmPrepareMap(void);
void w2d_rmRiverEnd(void);
void w2d_rmRiverClose(void);
void w2d_finishAiMove(void);
void w2d_finishAiRegions(void);
void w2d_rmRandomPointAround(int16_t *x, int16_t *y, int16_t spread, int16_t snap, uint32_t *seed);
void w2d_rmCreateRandomValley(int16_t big, uint8_t *ws, uint32_t *seed);
void w2d_rmCreateValleys(const uint8_t *ws);
void w2d_rmCreateRandomRiver(int16_t big, int16_t stop, int16_t channel, uint8_t *ws, uint32_t *seed);
void w2d_rmCreateRivers(const uint8_t *ws);
void w2d_rmTidyRivers(uint8_t *ws, uint32_t *seed);
uint8_t w2d_rmGenerateMap(int16_t water, int16_t hills, int16_t cities, int16_t forest, int16_t method, int16_t option, uint8_t *active, uint8_t **handle, int16_t *setting, const uint8_t *frame);
void w2d_rmCreateRandomMap(int16_t method);
void w2d_rmDrawProgress(int16_t percent);
void w2d_rmProgress(int16_t percent, const int16_t *handle);
void w2d_rmLockFrame(const int16_t *handle);
void w2d_rmSetupRandomSides(void);
void w2d_rmSetupRandomCities(int16_t *count, const uint8_t *ws);
void w2d_showDiplomacyReport(const int16_t *enabled, uint8_t *mode);
void w2d_clearDiplomacyReport(void);
int16_t w2d_startAiProduction(int16_t city, int16_t type, int16_t rally, int16_t order, uint8_t *state);
int16_t w2d_chooseAiProduction(int16_t city, int16_t mode, int16_t rally, int16_t query, const uint8_t *state, const uint8_t *traits);
int16_t w2d_weakestProductionSlot(int16_t city, const uint8_t *state, const uint8_t *traits);
void w2d_buyAiProduction(int16_t city, uint8_t *state, const uint8_t *traits, uint8_t *plan, uint8_t *stats);
void w2d_rmAddAllyProduction(uint8_t *cities, int16_t *count, uint32_t *seed, uint8_t *stats);
void w2d_rmAddCapitalProduction(uint8_t *state, const uint8_t *traits, uint32_t *seed, uint8_t *stats);
void w2d_rmSetupCity(int16_t number, int16_t *count, uint8_t *cities, uint8_t *ws, const int16_t *corner, uint32_t *seed);
int16_t w2d_rmFindSite(int16_t type, int16_t *px, int16_t *py, int16_t *region, uint8_t *ws, uint32_t *seed);
int16_t w2d_rmConnectCities(uint32_t table, int16_t from, int16_t to, const uint8_t *cities, uint8_t *points);
int16_t w2d_rmChooseBridge(int16_t *work, int16_t n, const int16_t *count, const uint8_t *cities, uint32_t *seed);
int16_t w2d_rmChoosePort(int16_t *work, const int16_t *count, const uint8_t *cities, uint32_t *seed);
void w2d_rmCreateBridges(int16_t *work, uint8_t *tiles, uint8_t *flags, uint8_t *ws, const int16_t *count, const uint8_t *cities, uint32_t *seed);
void w2d_rmPrepareCrossings(int16_t *work, uint8_t *tiles, uint8_t *flags, uint8_t *ws, const int16_t *count, const uint8_t *cities, uint32_t *seed);
void w2d_rmCreatePorts(int16_t *work, uint8_t *tiles, uint8_t *ws, const int16_t *count, const uint8_t *cities, uint32_t *seed);
void w2d_rmNameCity(int16_t index, uint8_t *cities, const uint8_t *kind, const uint8_t *ws, uint32_t *seed);
void w2d_rmDescribeCity(int16_t index, int16_t level, uint8_t *cities, const uint8_t *kind, uint8_t *ws, uint32_t *seed);
void w2d_rmSetupRandomRuins(uint8_t *sites, uint8_t *ws, int16_t *region, uint32_t *seed);
void w2d_rmSetupCapitals(uint8_t *sides, int16_t *count, uint8_t *cities, uint32_t *seed);
void w2d_rmCreateScenario(const uint8_t *input, uint8_t *cfg, uint8_t *path);
void w2d_rmGenerateScenario(const uint8_t *cfg, const int16_t *file, uint8_t *terrain, uint8_t *scenario, uint8_t *selection, const uint8_t *title);
void w2d_rmSetProduction(int16_t index, int16_t level, uint8_t *cities, const uint8_t *kind, const int16_t *option, const uint8_t *traits, uint8_t *ws, uint32_t *seed);
void w2d_rmPopulateCities(int16_t *count, uint8_t *cities, uint8_t *kind, uint8_t *ws, const int16_t *option);
void w2d_buildCityRoutes(int16_t *side, const int16_t *count, uint8_t *cities, uint8_t *tiles, uint8_t *routes);
int16_t w2d_rankCityRoutes(int16_t origin, uint8_t *list, uint8_t *cost, const int16_t *count, const uint8_t *cities, uint8_t *scratch);
int16_t w2d_rmRunRoad(uint32_t table, int16_t x, int16_t y, int16_t tx, int16_t ty, int16_t stop, uint8_t *flags, uint8_t *ws, const uint8_t *path, uint8_t *request);
void w2d_rmCreateRoads(uint8_t *flags, uint8_t *ws, uint8_t *tiles, uint32_t *link, uint8_t *table, uint8_t *pair, uint32_t *seed);
void w2d_drawDiplomacyReport(const int16_t *opened, const int16_t *file, const int16_t *active, const uint8_t *relations, uint8_t *summary);
void w2d_evaluateCityPostures(int16_t side, uint8_t *state, const uint8_t *traits, uint8_t *tiles, uint8_t *plan, const uint8_t *routes);

#endif
