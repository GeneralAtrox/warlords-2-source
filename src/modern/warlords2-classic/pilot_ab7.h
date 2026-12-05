#ifndef WARLORDS2_CLASSIC_PILOT_AB7_H
#define WARLORDS2_CLASSIC_PILOT_AB7_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_a.h"

/* Round 6, agent ab, batch 7: the army-group panel (89e0), the army-selection commands (8c07) and the start of a
   turn (8cc6). Globals are passed as pointers to blocks with the original byte layout; memory handles and
   original callees follow block_hooks.h. The far pointers into the army records (ds:0x5e62, the lists at
   ds:0x5e3e and ds:0x6862) point into the army block at 2e1d:0x8880; `armies` is that block. */

/* Callees without a block-form rebuild yet, reached with the original's own arguments. */
W2C_CALLEE(void, w2c_arrangeGroupPortraitsBlocksab7, (int16_t flag));      /* 89e0:17e7 */
W2C_CALLEE(void, w2c_drawGroupPanelBlocksab7, (void));                     /* 89e0:0356 */
W2C_CALLEE(void, w2c_refreshCommandButtonsBlocksab7, (void));              /* 8065:0174 */
W2C_CALLEE(void, w2c_stackMovementModeBlocksab7, (void));                  /* 1c8c:0529 */
W2C_CALLEE(uint8_t, w2c_freeArmyGroupIdBlocksab7, (void));                 /* 1b62:0cde */
W2C_CALLEE(void, w2c_showStackBlocksab7, (int16_t x, int16_t y));          /* 8611:0238 */
W2C_CALLEE(void, w2c_showStackGroupBlocksab7, (int16_t x, int16_t y));     /* 828e:0b27 */
W2C_CALLEE(void, w2c_showStackSingleBlocksab7, (int16_t x, int16_t y));    /* 828e:0afd */
W2C_CALLEE(void, w2c_redrawBoardBlocksab7, (void));                        /* 8611:006c */

W2C_CALLEE(void, w2c_pollInputBlocksab7, (void));                          /* 177b:003d */
W2C_CALLEE(int16_t, w2c_armiesSunkBlocksab7, (int16_t x, int16_t y));      /* 1b62:0ea0 */
W2C_CALLEE(void, w2c_clearSelectionMarksBlocksab7, (void));                /* 89e0:0000 (8961:07f0) */
W2C_CALLEE(void, w2c_hideStackMarkerBlocksab7, (void));                    /* 828e:0af3 */
W2C_CALLEE(void, w2c_refreshSelectionBlocksab7, (int16_t flag));           /* 8c07:0955 */
W2C_CALLEE(int16_t, w2c_hiddenNeighbourMaskBlocksab7, (int16_t x, int16_t y, int16_t flag)); /* 8611:1055 */
W2C_CALLEE(void, w2c_centreOnStackBlocksab7, (void));                      /* 8611:05b4 */
W2C_CALLEE(void, w2c_soundChordBlocksab7, (void));                         /* 7dda:0b5f */
W2C_CALLEE(void, w2c_soundDingBlocksab7, (void));                          /* 7dda:0b79 */
W2C_CALLEE(uint32_t, w2c_getFileStringBlocksab7, (uint32_t id));           /* 7ecb:0505 */
W2C_CALLEE(void, w2c_showMessageBlocksab7, (uint32_t text));               /* 8065:168d */

/* 89e0:000a, 89e0:0910, 89e0:0963, 89e0:0a55, 89e0:0a99. state is the block at ds:0x5dfe (selected count, the
   list of selected armies at +0x40), panel the block at ds:0x6842 (selected words, group words at +0x10, the far
   pointers of the tile's armies at +0x20), twoMarked ds:0x2bda, word2eaa ds:0x2eaa. */
void w2c_applyGroupPortraitsBlock(int16_t flag, uint8_t **leader, uint8_t *armies, uint8_t *panel,
                                  const uint8_t *count, uint8_t *state, uint8_t *twoMarked,
                                  const uint8_t *word2eaa);
void w2c_selectGroupPortraitBlock(int16_t slot, uint8_t **leader, uint8_t *armies, uint8_t *panel,
                                  const uint8_t *count, uint8_t *state, uint8_t *twoMarked,
                                  const uint8_t *word2eaa);
void w2c_toggleGroupArmyBlock(int16_t slot, uint8_t **leader, uint8_t *armies, uint8_t *panel,
                              const uint8_t *count, uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa);
void w2c_joinTileGroupsBlock(uint8_t **leader, uint8_t *armies, uint8_t *panel, const uint8_t *count,
                             uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa);
void w2c_splitTileGroupsBlock(uint8_t **leader, uint8_t *armies, uint8_t *panel, const uint8_t *count,
                              uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa);

/* 8c07 (army selection). army is the record the call names; the far pointers of ds:0x5e62 (leader) and the list
   at state+0x40 are as above. side is 3c04:0x110, armyCount 3c04:0x181, sideTypes 3c04:0xd0 (8 words),
   humanOverride ds:0x836, word159 3c04:0x159, word3254 ds:0x3254, tileTable ds:0x2d56, types 3c04:0x60b. */
int16_t w2c_selectArmyGroupBlock(uint8_t *army, uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                 const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *word159,
                                 const uint8_t *word3254, const uint8_t *tileTable, const uint8_t *types,
                                 uint8_t **leader, uint8_t *state, uint8_t *twoMarked);
int16_t w2c_markSelectedArmiesDoneBlock(uint8_t **leader, uint8_t *armies, const uint8_t *twoMarked,
                                        const uint8_t *list, uint8_t *word2ea6);
int16_t w2c_selectNextArmyBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *word159,
                                const uint8_t *word3254, const uint8_t *tileTable, const uint8_t *types,
                                uint8_t **leader, uint8_t *state, uint8_t *twoMarked, uint8_t *pos,
                                uint8_t *tutorialFlag, uint8_t *tutorialBits, const uint8_t *cities,
                                const uint8_t *dx, const uint8_t *dy, const uint8_t *tiles,
                                const uint8_t *classes);
int16_t w2c_defendSelectedArmiesBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                      const uint8_t *sideTypes, const uint8_t *humanOverride,
                                      const uint8_t *word159, const uint8_t *word3254, const uint8_t *tileTable,
                                      const uint8_t *types, uint8_t **leader, uint8_t *state, uint8_t *twoMarked,
                                      uint8_t *pos, uint8_t *tutorialFlag, uint8_t *tutorialBits,
                                      const uint8_t *cities, const uint8_t *dx, const uint8_t *dy,
                                      const uint8_t *tiles, const uint8_t *classes);
int16_t w2c_skipArmyGroupBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                               const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *word159,
                               const uint8_t *word3254, const uint8_t *tileTable, const uint8_t *types,
                               uint8_t **leader, uint8_t *state, uint8_t *twoMarked, uint8_t *pos,
                               uint8_t *tutorialFlag, uint8_t *tutorialBits, const uint8_t *cities,
                               const uint8_t *dx, const uint8_t *dy, const uint8_t *tiles,
                               const uint8_t *classes, uint8_t *word2ea6);
/* 8cc6 callees (turn start and the human production phase). */
W2C_CALLEE(void, w2c_turnStep0d39Blocksab7, (void));                       /* 8611:0d39 */
W2C_CALLEE(void, w2c_turnStep1558Blocksab7, (void));                       /* 8611:1558 */
W2C_CALLEE(void, w2c_turnStep2200Blocksab7, (int16_t side));               /* 834b:2200 */
W2C_CALLEE(void, w2c_turnStep0000Blocksab7, (uint32_t a, uint32_t b));     /* 834b:0000 */
W2C_CALLEE(void, w2c_formatTurnTitleBlocksab7, (uint8_t *dest, const uint8_t *format, const uint8_t *name)); /* 1000:4944 sprintf */
W2C_CALLEE(void, w2c_showTurnTitleBlocksab7, (const uint8_t *text, int16_t flag)); /* 8065:11d1 */
W2C_CALLEE(void, w2c_step1291Blocksab7, (void));                           /* 8065:1291 */
W2C_CALLEE(void, w2c_step131bBlocksab7, (int16_t value));                  /* 8065:131b */
W2C_CALLEE(void, w2c_diplomacyApplyBlocksab7, (void));                     /* 484e:0db3 */
W2C_CALLEE(void, w2c_step03f9Blocksab7, (void));                           /* 828e:03f9 */
W2C_CALLEE(void, w2c_drawTurnStripBlocksab7, (uint32_t flag));             /* 8cc6:0952 */
W2C_CALLEE(int16_t, w2c_heroOfferCheckBlocksab7, (void));                  /* 7563:0000 */
W2C_CALLEE(void, w2c_heroOfferShowBlocksab7, (void));                      /* 7563:0301 */
W2C_CALLEE(void, w2c_heroCheckPromotionsBlocksab7, (void));                /* 7563:0579 */
W2C_CALLEE(void, w2c_applyIncomeBlocksab7, (void));                        /* 8cc6:0827 */
W2C_CALLEE(int16_t, w2c_cityProductionTurnBlocksab7, (void));              /* 6f8c:0000 */
W2C_CALLEE(void, w2c_step0d85Blocksab7, (void));                           /* 1b62:0d85 */
W2C_CALLEE(void, w2c_resetMovementBlocksab7, (void));                      /* 8cc6:05fb */
W2C_CALLEE(void, w2c_fortifyStationaryBlocksab7, (void));                  /* 8c07:0000 */
W2C_CALLEE(void, w2c_step0113Blocksab7, (void));                           /* 8c07:0113 */
W2C_CALLEE(void, w2c_aiTurnBlocksab7, (int16_t flag));                     /* 5db9:0000 */
W2C_CALLEE(void, w2c_step0e68Blocksab7, (void));                           /* 8611:0e68 */
W2C_CALLEE(int16_t, w2c_gameTurnBlocksab7, (void));                        /* 8065:225b */
W2C_CALLEE(void, w2c_stage1fbdBlocksab7, (void));                          /* 8065:1fbd */
W2C_CALLEE(void, w2c_stage1f68Blocksab7, (void));                          /* 8065:1f68 */
W2C_CALLEE(void, w2c_musicCueBlocksab7, (int16_t cue));                    /* 7dda:0000 */
W2C_CALLEE(void, w2c_heroEmergesBlocksab7, (void));                        /* 7563:0d5c */
W2C_CALLEE(void, w2c_cityDialogShowBlocksab7, (int16_t mode, int16_t x, int16_t y)); /* 7204:0000 */
W2C_CALLEE(void, w2c_productionDialogBlocksab7, (void));                   /* 6f8c:06bd */
W2C_CALLEE(void, w2c_checkQuestBlocksab7, (int16_t kind, int16_t a, int16_t b, int16_t c, int16_t d)); /* 4976:1ded */

/* 8cc6:0000 (start_of_turn). side is the argument; w147, w137, sideTypes (0xd0), w5dea are 8-word tables, names
   the 20-byte side names at 3c04:0, format ds:0x3260; leader ds:0x5e62 and marked ds:0x5e5e are 4 bytes each,
   list ds:0x5e3e 32 bytes. */
void w2c_startOfTurnBlock(int16_t side, const uint8_t *w147, uint8_t *w159, const uint8_t *w137,
                          const uint8_t *sideTypes, const uint8_t *w124, uint8_t *w3254, const uint8_t *w5dea,
                          const uint8_t *format, const uint8_t *names, uint8_t *leader, uint8_t *marked,
                          uint8_t *list);
/* 8cc6:04bd (show_turn_tutorial_events): stage 0..3 decides how much of the turn-start sequence runs. */
void w2c_humanProductionPhaseBlock(int16_t stage, const uint8_t *side, const uint8_t *w15b, const uint8_t *w157,
                                   const uint8_t *w15d, const uint8_t *w15f, const uint8_t *w12e,
                                   uint8_t *bits134, const uint8_t *cityPos);
#endif
