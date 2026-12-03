#ifndef WARLORDS2_DELUXE_SCENARIO_H
#define WARLORDS2_DELUXE_SCENARIO_H
#include <stdint.h>
#include <stdio.h>
#include "strategy.h"

typedef struct {
    uint8_t *state, *tiles, *roads;
    uint8_t units[29][62];
    char title[21], prefix[9], terrain[9], army_set[9], item_prefix[9];
    W2DComputerPlan *plans;
    uint32_t runtime_seed;
} W2DScenario;

/* Reads the selected local scenario through the new-game file path. */
int w2d_openScenario(const char *install, const char *folder, W2DScenario *scenario);
int w2d_assetDirectoryName(char name[9], const char *input, size_t length);
FILE *w2d_openGameAsset(const char *install, const char *group, const char *dir,
                        const char *name, const char *ext);
int w2d_readAssetSetName(FILE *file, char *name, size_t limit);
FILE *w2d_openMapArmySet(const char *install, const char *scenario, const uint8_t *state,
                         char terrain[9], char army_set[9]);
FILE *w2d_openScenarioCatalog(const char *install);
int w2d_readScenarioDescriptor(FILE *catalog, int index, uint8_t descriptor[84]);
FILE *w2d_openScenarioItemPool(const char *install, const W2DScenario *s);
FILE *w2d_openScenarioHeroNames(const char *install, const char *prefix, int side);
int w2d_readScenarioRoutes(const char *install, const W2DScenario *s, uint8_t routes[1200]);
int w2d_initializeScenarioStrategy(W2DScenario *scenario, uint32_t clock_seconds);
void w2d_freeScenario(W2DScenario *scenario);
void w2d_resetScenarioCities(uint8_t *state);
int w2d_acceptScenarioSides(W2DScenario *scenario, const uint8_t options[11]);
#endif
