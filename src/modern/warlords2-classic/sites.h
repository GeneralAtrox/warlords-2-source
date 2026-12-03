#ifndef WARLORDS2_CLASSIC_SITES_H
#define WARLORDS2_CLASSIC_SITES_H
#include "startup.h"
#include "random.h"
#include <stddef.h>

typedef struct {
    W2cSite *sites;
    W2cItem *items;
    uint8_t *contents, *guards;
    const uint8_t *item_file;
    size_t item_bytes;
    W2cRandom *random;
} W2cSiteSetup;

int16_t w2c_selectedTemple(const W2cTurn *turn);
int16_t w2c_blessArmiesAtTemple(W2cTurn *turn, int16_t site);
int16_t w2c_itemReserved(const W2cItem *item);
void w2c_markRichSites(W2cTurn *turn, W2cSiteSetup *sites);
int w2c_loadItemPool(W2cSiteSetup *sites, int16_t reserved);
void w2c_rankSiteGuardians(const uint8_t *types, uint8_t *rich, uint8_t *distant, uint8_t *nearby, int16_t nr,
                           int16_t nd, int16_t nn);
int w2c_setupRandomSites(W2cStartup *startup, W2cSiteSetup *sites);
#endif
