#ifndef WARLORDS2_CLASSIC_LANE8_C_MOVE_H
#define WARLORDS2_CLASSIC_LANE8_C_MOVE_H

#include "lane8_c.h"

/* Lane 8 batch c: army group selection and movement helpers of the tactical front end (1c8c, 8c07, 8cc6,
 * 1555), WARLORD2.EXE 1.02. Block-form, as lane8_c.h. */

/* Original callees. */
W2C_CALLEE(void, w2c_l8cCentreOnSelected, (void));                      /* 8611:0565 */
W2C_CALLEE(void, w2c_l8cStepSelectedGroup, (int16_t direction));        /* 1c8c:041f */
W2C_CALLEE(uint32_t, w2c_l8cNextComputerArmy, (void));                  /* 8c07:05c4 */
W2C_CALLEE(void, w2c_l8cSelectArmyGroup, (uint32_t army));              /* 8c07:06eb */
W2C_CALLEE(void, w2c_l8cChord, (void));                                 /* 7dda:0b5f */
W2C_CALLEE(void, w2c_l8cDing, (void));                                  /* 7dda:0b79 */
W2C_CALLEE(void, w2c_l8cDrawStackInfoPanel, (void));                    /* 89e0:0356 */
W2C_CALLEE(void, w2c_l8cRefreshCommandButtons, (void));                 /* 8065:0174 */
W2C_CALLEE(void, w2c_l8cDrawTactical, (void));                          /* 8611:006c */
W2C_CALLEE(int16_t, w2c_l8cMoveStep, (int16_t *x, int16_t *y, int16_t direction)); /* 1a8b:0b4d */
W2C_CALLEE(void, w2c_l8cSideProduction, (void));                        /* 6f8c:0000 */
W2C_CALLEE(void, w2c_l8cCountCities, (void));                           /* 828e:03f9 */
W2C_CALLEE(void, w2c_l8cRecalcIncome, (void));                          /* 828e:0372 */
W2C_CALLEE(void, w2c_l8cComputeUpkeep, (void));                         /* 828e:02bf */
W2C_CALLEE(void, w2c_l8cClearSingleGroups, (void));                     /* 1b62:0d85 */
W2C_CALLEE(void, w2c_l8cResetMovement, (void));                         /* 8cc6:05fb */
W2C_CALLEE(void, w2c_l8cApplyIncome, (void));                           /* 8cc6:0827 */
W2C_CALLEE(void, w2c_l8cResetOrderFlags, (void));                       /* 8c07:0113 */

/* 1c8c:0912: ds:0x5e00 set to the lowest movement (the signed byte at +7 of an army record) among the
 * `count` listed armies whose flag word is set, or 100. The list holds far pointers into the army records
 * (offsets from 0x8880 at `armies`). */
void w2c_calcMinimumGroupMoves(uint8_t *minMoves, const uint8_t *armies, const uint8_t *list, const uint8_t *flags,
                               int16_t count);
/* 1c8c:0197: a keypad digit; 5 centres the view, the others step the selected group in one of eight
 * directions ('8' up, clockwise: 0 to 7). */
void w2c_handleKeypadDirectionMove(int16_t key);
/* 8c07:0341: the first computer army of the side selected, with the chord when none, else the ding; then the
 * stack panel and command buttons refreshed. Always 1. */
int16_t w2c_selectFirstAvailableSideArmy(uint8_t *anim, uint8_t *leader);
/* 8cc6:022c. */
void w2c_runSideStartOfTurnRules(void);
/* 1555:13e4: the path of a move walked square by square from its start, the tactical view following the
 * cursor (ds:0x3c04:0x17d, 0x17f) and the cursor animation run at each. `path` holds the move's path bytes
 * at the far pointer of `mv`+0xc (offsets from `pathBase`). */
void w2c_andTrackIt(const uint8_t *mv, const uint8_t *path, uint16_t pathBase, uint8_t *view, uint8_t *anim);

#endif
