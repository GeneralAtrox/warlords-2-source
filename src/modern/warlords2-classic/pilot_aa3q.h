#ifndef WARLORDS2_CLASSIC_PILOT_AA3Q_H
#define WARLORDS2_CLASSIC_PILOT_AA3Q_H
#include <stdint.h>
#include "random.h"

#include "block_hooks.h"

/* Round 6, group aa3 (sub-agent aa3q): block forms of the temple quest routines (assign, check, temple dialog).
   Globals are passed as pointers to blocks with the original byte layout; original callees follow block_hooks.h. */

void w2c_assignTempleQuestBlock(const uint8_t *rules, const uint8_t *relations, W2cRandom *random,
                                int16_t urgent, const uint8_t *side, uint8_t *quests, const uint8_t *hero,
                                const uint8_t *names, const uint8_t *choices, const uint8_t *count,
                                const uint8_t *armies, const uint8_t *items, uint8_t *sites, const uint8_t *ended,
                                const uint8_t *active, const uint8_t *ncities, const uint8_t *cities,
                                const uint8_t *tiles, const uint8_t *classes);
int16_t w2c_checkQuestBlock(int16_t event, int16_t unused, int16_t value, int32_t extra, const uint8_t *side,
                            uint8_t *quests, const uint8_t *armies, const uint8_t *cities, const uint8_t *tiles,
                            const uint8_t *classes, const uint8_t *active, uint8_t *items, const uint8_t *battle,
                            uint8_t *rewardNote);
void w2c_canRequestTempleQuestBlock(const uint8_t *side, const uint8_t *quests, const uint8_t *enabled,
                                    const uint8_t *heroCell, const uint8_t *stack, const uint8_t *sites,
                                    uint8_t *buffer, uint8_t *menuFlag);

/* Callees without a block-form rebuild, run as the original with the original's own arguments. A far pointer the
   original only passes along (a string from get_string) travels as int32_t. Names end in aa3q. */
W2C_CALLEE(int16_t, w2c_diceBlocksaa3q, (int16_t count, int16_t faces, int16_t adjustment));
W2C_CALLEE(void, w2c_questHistoryBlocksaa3q, (int16_t side, int16_t kind, int32_t value, const uint8_t *name));
W2C_CALLEE(int16_t, w2c_armyIndexBlocksaa3q, (const uint8_t *army));
W2C_CALLEE(int16_t, w2c_itemPlaceBlocksaa3q, (int16_t item, int16_t *x, int16_t *y));
W2C_CALLEE(int16_t, w2c_itemReservedBlocksaa3q, (int16_t w0, int16_t w1, int16_t w2, int16_t w3, int16_t w4,
                                                 int16_t w5, int16_t w6, int16_t w7, int16_t w8, int16_t w9,
                                                 int16_t w10, int16_t w11, int16_t w12, int16_t w13, int16_t w14));
W2C_CALLEE(void, w2c_revealQuestSiteBlocksaa3q, (int16_t side, int16_t x, int16_t y));
W2C_CALLEE(int16_t, w2c_siteAtBlocksaa3q, (int16_t x, int16_t y));
W2C_CALLEE(void, w2c_redrawSiteTileBlocksaa3q, (int16_t reload, int16_t x, int16_t y));
W2C_CALLEE(void, w2c_updateSiteTilesBlocksaa3q, (int16_t side));
W2C_CALLEE(int16_t, w2c_randomMagicalTypeBlocksaa3q, (void));
W2C_CALLEE(int16_t, w2c_mapDistanceBlocksaa3q, (int16_t x1, int16_t y1, int16_t x2, int16_t y2));

W2C_CALLEE(int16_t, w2c_isComputerTurnBlocksaa3q, (void));
W2C_CALLEE(uint32_t, w2c_getStringBlocksaa3q, (int16_t id, int16_t index));
W2C_CALLEE(void, w2c_questMessageBlocksaa3q, (int32_t first, int32_t second));
W2C_CALLEE(int16_t, w2c_cityAtBlocksaa3q, (int16_t x, int16_t y));
W2C_CALLEE(int16_t, w2c_chooseQuestRewardBlocksaa3q, (int16_t *amount));
W2C_CALLEE(void, w2c_giveQuestRewardBlocksaa3q, (int16_t type, int16_t amount));
W2C_CALLEE(void, w2c_musicCueBlocksaa3q, (int16_t cue));
W2C_CALLEE(void, w2c_questRewardDialogBlocksaa3q, (int16_t type, int16_t amount));

W2C_CALLEE(void, w2c_dialogSaveBlocksaa3q, (void));
W2C_CALLEE(void, w2c_dialogScreenBlocksaa3q, (int16_t screen));
W2C_CALLEE(void, w2c_dialogFrameBlocksaa3q, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(int16_t, w2c_sprintfBlocksaa3q, (uint8_t *dest, int32_t format, const uint8_t *name));
W2C_CALLEE(void, w2c_drawTextBlocksaa3q, (int16_t x, int16_t y, const uint8_t *text));
W2C_CALLEE(void, w2c_drawStringBlocksaa3q, (int16_t x, int16_t y, int32_t text));
W2C_CALLEE(void, w2c_dialogFinishBlocksaa3q, (int16_t mode));
W2C_CALLEE(void, w2c_menuItemBlocksaa3q, (int16_t item, int16_t state));
W2C_CALLEE(void, w2c_dialogRestoreBlocksaa3q, (void));
#endif
