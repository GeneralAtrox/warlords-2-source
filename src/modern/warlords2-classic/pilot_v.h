#ifndef WARLORDS2_CLASSIC_PILOT_V_H
#define WARLORDS2_CLASSIC_PILOT_V_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Round 4, agent v. Globals are passed as pointers to blocks with the original byte layout; original callees
   follow block_hooks.h. The random-map workspace is the block the far pointer at 451b:002a (DGROUP 0x3f8a)
   points at; the mini-map flag, terrain flags and colours are passed as in w2c_drawMiniMapCell. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments. */
W2C_CALLEE(int16_t, w2c_inPortCityBlocks, (int16_t x, int16_t y));
W2C_CALLEE(int16_t, w2c_visibleNearArmyBlocks, (int16_t x, int16_t y));
W2C_CALLEE(void, w2c_issueCityOrderBlocks, (int16_t *party, int16_t kind, int16_t index, int16_t flag));
W2C_CALLEE(int16_t, w2c_visitRuinAfterMarchBlocks, (int16_t hero, int16_t city));

void w2c_redrawWholeMiniMap(const uint8_t *miniMapOn, const uint8_t *terrain, const uint8_t *workspace);
void w2c_setPlayerMapCoordinates(W2cRandom *r, int16_t player, uint8_t *workspace, const uint8_t *miniMapOn,
                                 const uint8_t *terrain);
void w2c_scatterSeedTilesOnLand(W2cRandom *r, uint8_t *workspace, const uint8_t *miniMapOn,
                                const uint8_t *terrain);
void w2c_fillTerrainFourGaps(W2cRandom *r, int16_t callerDi, uint8_t *workspace, const uint8_t *miniMapOn,
                             const uint8_t *terrain);
void w2c_markTargetNearFlaggedTile(int16_t army, int16_t x, int16_t y, int16_t *state, int16_t *outX,
                                   int16_t *outY, const uint8_t *armies, const uint8_t *flags,
                                   const uint8_t *distanceMode);
int16_t w2c_aiSendHeroParty(int16_t *party, uint8_t *armies, const uint8_t *tiles, const uint8_t *currentSide,
                            const uint8_t *capableTypes, const uint8_t *classTable, const uint8_t *cityBlock,
                            const uint8_t *armyCount, const uint8_t *sites, const uint8_t *scenario,
                            uint8_t **leader);
#endif
