#ifndef WARLORDS2_CLASSIC_LANE8_A_CALLS_H
#define WARLORDS2_CLASSIC_LANE8_A_CALLS_H

#include "lane4_calls.h"

/* Original routines the Lane 8 batch a signpost, raze and stack code calls (WARLORD2.EXE 1.02).
 * DS-relative texts are passed as their far values, L8A_DS(offset). */
#define L8A_DS(offset) (0x31250000u | (uint16_t)(offset))

/* Hooks defined in lane8_a_calls.c. */
W2C_CALLEE(void, w2c_l8aDrawSignpostDialog, (int16_t linesOnly));  /* 540d:02d7 */
W2C_CALLEE(void, w2c_l8aSetSignpostLooks, (void));                 /* 540d:03ae */
W2C_CALLEE(void, w2c_l8aSetRect, (uint64_t *rect, int16_t x, int16_t y, int16_t width, int16_t height)); /* 216d:002e */
/* 7b4c:0088 messageBox with the third or the fourth line in the caller's own buffer. */
W2C_CALLEE(void, w2c_l8aMessageBoxLine3, (uint32_t title, uint32_t first, uint32_t second, const uint8_t *third,
    uint32_t fourth, uint32_t yes, uint32_t no));
W2C_CALLEE(void, w2c_l8aMessageBoxLine4, (uint32_t title, uint32_t first, uint32_t second, uint32_t third,
    const uint8_t *fourth, uint32_t yes, uint32_t no));
W2C_CALLEE(void, w2c_l8aConvertToRuins, (int16_t x, int16_t y, int16_t unused));     /* 649c:00fe */
W2C_CALLEE(int16_t, w2c_l8aMakeCityRuins, (int16_t x, int16_t y, int16_t flag));     /* 649c:016b makeCityRuins */
W2C_CALLEE(int16_t, w2c_l8aNearMidnight, (void));       /* 7ecb:0a7c: 1 from 23:59:59 on */
W2C_CALLEE(int16_t, w2c_l8aBiosTimeOfDay, (int16_t command, uint8_t *ticks));        /* 1000:1bcf _bios_timeofday */
W2C_CALLEE(void, w2c_l8aJoinTileGroups, (void));        /* 89e0:0a55 */

/* Hooks other files define (the same declarations as theirs). */
W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));       /* 7ecb:02bf */
W2C_CALLEE(void, w2c_cityDialogShowBlocksab4, (int16_t mode, int16_t x, int16_t y));           /* 7204:0000 */
W2C_CALLEE(void, w2c_oneLineWaitBoxL2b, (const uint8_t *text));                                /* 8065:10fb */
W2C_CALLEE(void, w2c_mousePositionBlocksaa2, (uint32_t *position));                            /* 22bf:0af4 */
W2C_CALLEE(uint32_t, w2c_armiesAtTileBlocksab4, (int16_t x, int16_t y, int16_t *count));       /* 1b62:007d */
W2C_CALLEE(void, w2c_selectArmyGroupBlocks, (uint8_t *army));                                  /* 8c07:06eb */
W2C_CALLEE(void, w2c_drawGroupPanelBlocksab7, (void));                                         /* 89e0:0356 */
W2C_CALLEE(void, w2c_refreshCommandButtonsBlocksab7, (void));                                  /* 8065:0174 */
W2C_CALLEE(int16_t, w2c_cityAtTileBlocks, (int16_t x, int16_t y));                             /* 828e:044a */
W2C_CALLEE(void, w2c_dropDeadHeroItemsBlocksab3c, (uint8_t *army, int16_t x, int16_t y));      /* 67cc:16cd */
W2C_CALLEE(void, w2c_releaseArmyBlocksab4, (uint8_t *army));                                   /* 1b62:03be */

#endif
