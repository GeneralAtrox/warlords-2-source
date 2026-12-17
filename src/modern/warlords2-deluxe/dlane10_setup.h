#ifndef W2D_LANE10_SETUP_H
#define W2D_LANE10_SETUP_H

#include "dlane10_calls.h"

/* Far addresses passed unchanged to another DOS call retain their 16:16 representation. */
#define L10_DS(off) (0x45730000u + (uint16_t)(off))
#define L10_GAME(off) (0x3ba80000u + (uint16_t)(off))

int16_t w2d_openArmyIndex(const uint8_t *mounted, uint8_t *path);
uint8_t w2d_readArmyIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path);
int16_t w2d_nextArmyIndex(int16_t fd, uint8_t *record);
int16_t w2d_openCityIndex(const uint8_t *mounted, uint8_t *path);
uint8_t w2d_readCityIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path);
int16_t w2d_nextCityIndex(int16_t fd, uint8_t *record);
int16_t w2d_openShieldIndex(const uint8_t *mounted, uint8_t *path);
uint8_t w2d_readShieldIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path);
int16_t w2d_nextShieldIndex(int16_t fd, uint8_t *record);
int16_t w2d_openTerrainIndex(const uint8_t *mounted, uint8_t *path);
uint8_t w2d_readTerrainIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path);
int16_t w2d_nextTerrainIndex(int16_t fd, uint8_t *record);
int16_t w2d_openScenarioIndex(const uint8_t *mounted, uint8_t *path);
uint8_t w2d_readScenarioIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path);
int16_t w2d_nextScenarioIndex(int16_t fd, uint8_t *record);
uint8_t w2d_readStartupIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path);
void w2d_mergeArmyIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows);
void w2d_mergeCityIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows);
void w2d_mergeShieldIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows);
void w2d_mergeTerrainIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows);
void w2d_mergeScenarioIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows);
void w2d_chooseArmySet(uint32_t target, uint32_t *selection, int16_t *fd);
uint8_t w2d_listArmySet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection);
void w2d_selectArmySet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection);
void w2d_chooseCitySet(uint32_t target, uint32_t *selection, int16_t *fd);
uint8_t w2d_listCitySet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection);
void w2d_selectCitySet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection);
void w2d_chooseShieldSet(uint32_t target, uint32_t *selection, int16_t *fd);
uint8_t w2d_listShieldSet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection);
void w2d_selectShieldSet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection);
void w2d_chooseTerrainSet(uint32_t target, uint32_t *selection, int16_t *fd);
uint8_t w2d_listTerrainSet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection);
void w2d_selectTerrainSet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection);
void w2d_sceninfCursor(void);
void w2d_sceninfPrePost(int16_t phase, const int16_t *dialog);
void w2d_newscenCursor(void);
void w2d_newscenPrePost(int16_t phase);
void w2d_newscenDraw(void);
void w2d_setupCursor(const uint8_t *busy);
void w2d_setupPrePost(int16_t phase);
void w2d_setupDraw(void);
void w2d_startupCursor(const uint8_t *busy);
void w2d_startupPrePost(int16_t phase);
void w2d_openNewscen(int16_t *index, uint8_t *record, uint8_t *current);
void w2d_drawScenarioStats(const int16_t *index, uint8_t *record, uint8_t *text);
void w2d_newscenLegal(const int16_t *index);
void w2d_selectScenarioRow(int16_t row, int16_t *index);
void w2d_acceptScenarioRow(const int16_t *index, const uint8_t *network, uint8_t *record, uint8_t *excluded);
int16_t w2d_newscenEvent(const int16_t *event);
void w2d_openVersionInfo(int16_t *dialog, const int16_t *build, uint8_t *text);
void w2d_openSceninf(int16_t *dialog, uint8_t *text, uint8_t *folder, uint8_t *info, int16_t *loaded);
void w2d_sceninfLegal(void);
int16_t w2d_sceninfEvent(const int16_t *event);
void w2d_drawScenarioSets(uint8_t *rows, uint8_t *codes);
void w2d_setOptions(int16_t preset, uint8_t *options, const uint8_t *table);
uint8_t w2d_matchOptions(int16_t preset, const uint8_t *options, const uint8_t *table);
void w2d_loadOptions(uint8_t *options, const int16_t *bank, const uint8_t *network,
                     const int16_t *present, int16_t *mode, int16_t *control, int16_t *enhance,
                     int16_t *greatest, int16_t *data, int16_t *flag);
void w2d_saveOptions(uint8_t *options, const int16_t *bank, const uint8_t *network,
                     const int16_t *present, const int16_t *mode, const int16_t *control,
                     const int16_t *enhance, uint8_t *greatest, int16_t *data);
int16_t w2d_setupDifficulty(const uint8_t *options, const int16_t *present,
                            const int16_t *mode, const int16_t *control);
void w2d_msgSetupOptions(const uint8_t *input, uint8_t *options, const int16_t *depth);
void w2d_msgSetupEnhance(int16_t side, int16_t value, int16_t *enhance);
void w2d_msgSetupSideName(int16_t side, uint8_t *name, uint8_t *names, uint8_t *dirty);
void w2d_msgSetupGreatest(int16_t on, int16_t *greatest, int16_t *mode, int16_t *control,
                          const uint8_t *network, const int16_t *depth);
void w2d_msgSetupLevel(int16_t player, int16_t side, int16_t level, int16_t *mode,
                       int16_t *control, uint8_t *owners, const int16_t *depth);
void w2d_animateSetupLevel(int16_t side, int16_t startLevel, int16_t to, int16_t *x, int16_t *y);
void w2d_initSetupPanels(const int16_t *present);
void w2d_drawSetup(const int16_t *depth, const int16_t *present, const int16_t *mode,
                   const int16_t *control, const int16_t *enhance, const uint8_t *owners,
                   uint8_t *dirty, int16_t *lastMode, int16_t *lastControl, uint8_t *lastEnhance);
void w2d_openSetup(uint8_t fresh, uint8_t read, int16_t kind, uint8_t *pending,
                   uint8_t *ready, const int16_t *tutorial, const uint8_t *preset,
                   uint8_t *options, const int16_t *bank, const int16_t *pal);
void w2d_msgSetupBegin(int16_t player, uint8_t *pending, uint8_t *host);
void w2d_beginScenario(uint8_t *state, const uint8_t *options, uint8_t *saveName, const uint8_t *network);
uint8_t w2d_readScenarioLayers(uint8_t *path, uint8_t *message);
void w2d_openSetupScreen(uint8_t *dirty, int16_t *lastMode, int16_t *lastControl,
                         uint8_t *lastEnhance, uint8_t *busy, const uint8_t *network);
void w2d_openStartup(uint8_t fresh, uint8_t *active, uint8_t *chosen, uint8_t *first,
                     uint8_t *owners, uint8_t *record, uint8_t *current, uint8_t *preferred,
                     const uint8_t *network, uint8_t *busy, uint32_t *cd, uint32_t *local);
int16_t w2d_startupCommand(int16_t item);
int16_t w2d_startupEvent(int16_t *event, uint8_t *busy, const uint8_t *network,
                         uint8_t *saveName, uint8_t *name);
void w2d_startupLegal(const uint8_t *network, uint8_t *folder);
void w2d_drawStartupTitle(uint8_t *title, uint8_t *text);
void w2d_loadStartupPreview(uint8_t *path);
void w2d_drawStartupQuote(const uint8_t *network, uint8_t *file);
void w2d_startScenario(const int16_t *depth, uint8_t *startup);
void w2d_changeScenario(int16_t index, uint8_t *record, uint8_t *current, const uint8_t *network);
void w2d_findScenario(uint8_t *name, uint8_t *current, uint8_t *record);
void w2d_setupLegal(const uint8_t *pending, const uint8_t *network, const int16_t *mail,
                    const int16_t *greatest, const int16_t *present, const int16_t *control,
                    const int16_t *mode, const int16_t *enhance, const uint8_t *owners);
int16_t w2d_setupEvent(int16_t *event, uint8_t *busy, const uint8_t *network, int16_t *mail,
                       const int16_t *present, const int16_t *mode, const int16_t *control,
                       const int16_t *enhance, const uint8_t *owners, uint8_t *names,
                       uint8_t *dirty, int16_t *lastMode, int16_t *lastControl, uint8_t *lastEnhance,
                       int16_t *message, int16_t *value, int16_t *rename);
uint8_t w2d_resolveTerrainCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, const int16_t *type);
uint8_t w2d_resolveArmyCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, uint8_t *terrain);
uint8_t w2d_resolveCityCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, uint8_t *terrain);
uint8_t w2d_resolveShieldCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, uint8_t *terrain);
void w2d_revealOuterWater(const int16_t *hidden, const uint8_t *tiles,
                          const uint8_t *classes, uint8_t *visible,
                          uint8_t **scratch, uint32_t *frame);
void w2d_rebuildScenarioIndex(uint8_t **scratch, uint32_t *frame, int16_t *count,
                              uint32_t *times);
int16_t w2d_scanScenarioDir(uint8_t *base, uint8_t *pattern, uint8_t *find, uint8_t *path);
void w2d_appendScenarioRow(uint8_t *path, uint8_t *records, int16_t *count);
void w2d_swapScenarioRows(int32_t left, int32_t right, uint8_t *records);
int16_t w2d_compareScenarioRows(int32_t left, int32_t right, uint8_t *records,
                                uint8_t *leftName, uint8_t *rightName);
int32_t w2d_partitionScenarioRows(int32_t low, int32_t high);
void w2d_sortScenarioRows(int32_t low, int32_t high);
uint8_t w2d_loadScenario(uint8_t progress, const uint8_t *install, const uint8_t *folder,
                         uint8_t *state, const int16_t *bank, int16_t *loaded,
                         uint8_t *path, uint8_t *message);

#endif
