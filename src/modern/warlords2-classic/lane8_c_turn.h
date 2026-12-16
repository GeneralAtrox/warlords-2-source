#ifndef WARLORDS2_CLASSIC_LANE8_C_TURN_H
#define WARLORDS2_CLASSIC_LANE8_C_TURN_H

#include "lane8_c_move.h"

/* Lane 8 batch c: the start of a side's turn on screen (8cc6:0259), WARLORD2.EXE 1.02. Block-form, as
 * lane8_c.h. The original callees are listed with their entries. */
W2C_CALLEE(void, w2c_l8cApplyDiplomacyOffers, (void));                       /* 484e:0db3 */
W2C_CALLEE(void, w2c_l8cLoadSideExploration, (void));                        /* 8611:0d39 */
W2C_CALLEE(void, w2c_l8cFillVisibilityGaps, (void));                         /* 8611:1558 */
W2C_CALLEE(void, w2c_l8cRebuildFog, (int16_t side));                         /* 834b:2200 */
W2C_CALLEE(void, w2c_l8cDrawStrategicMap, (int16_t a, int16_t b, int16_t c, int16_t d)); /* 834b:0000 */
W2C_CALLEE(void, w2c_l8cDrawArmyPanel, (void));                              /* 8065:0aeb */
W2C_CALLEE(void, w2c_l8cFortifyStationary, (void));                          /* 8c07:0000 */
W2C_CALLEE(void, w2c_l8cDrawTurnStrip, (int16_t a, int16_t b));              /* 8cc6:0952 */
W2C_CALLEE(void, w2c_l8cCentreViewAt, (int16_t x, int16_t y));               /* 8611:0629 */
W2C_CALLEE(void, w2c_l8cMouseHide, (void));                                  /* 22bf:07a5 */
W2C_CALLEE(void, w2c_l8cMouseShow, (void));                                  /* 22bf:0757 */
W2C_CALLEE(void, w2c_l8cDialogOpen, (int16_t dialog));                       /* 54f6:0000 */
W2C_CALLEE(void, w2c_l8cDialogClose, (void));                                /* 54f6:069c */
W2C_CALLEE(void, w2c_l8cSetFont, (int16_t a, int16_t b, int16_t c, int16_t d)); /* 78a8:06ae */
W2C_CALLEE(void, w2c_l8cTextCentred, (int16_t x, int16_t y, const uint8_t *text)); /* 7ecb:00d6 */
W2C_CALLEE(int16_t, w2c_l8cGameTurn, (void));                                /* 8065:225b */
W2C_CALLEE(void, w2c_l8cFormatTurn, (uint8_t *text, const uint8_t *format, int16_t turn)); /* 1000:4944 */
W2C_CALLEE(void, w2c_l8cPlayTurnSound, (void));                              /* 7dda:0b93 */
W2C_CALLEE(void, w2c_l8cFlushKeys, (void));                                  /* 7ecb:01f1 */
W2C_CALLEE(void, w2c_l8cWaitForClick, (void));                               /* 7ecb:0142 */
W2C_CALLEE(void, w2c_l8cSampleWait, (void));                                 /* 255e:0736 */
W2C_CALLEE(void, w2c_l8cMemoryTrim, (void));                                 /* 7ecb:0a1b */
W2C_CALLEE(void, w2c_l8cSinkUnsupported, (int16_t x, int16_t y));            /* 1b62:0ea0 */
W2C_CALLEE(void, w2c_l8cCheckQuest, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e)); /* 4976:1ded */
W2C_CALLEE(void, w2c_l8cPlayAdvisorSpeech, (int16_t cue));                   /* 7dda:026f */
W2C_CALLEE(void, w2c_l8cHumanProduction, (int16_t flag));                    /* 8cc6:04bd */

/* The sides record offsets used (DS 0x0 on): names (0x14 each), human flags (0xd0, words), the current side
 * (0x110), the fog flag (0x124), alive flags (0x137, words), moved flags (0x147, words), the turn flag
 * (0x159) and each side's view square (0x189, 0x18b; 0x14 each). */
enum { W2C_L8C_SIDES_BYTES = 0x230 };

/* 8cc6:0259: a side's turn begins: flags and income, the map, panels and view for the side `side`, the
 * "turn n" banner with its dialog until a key or click, then the tactical view, quests, speech and the
 * production phase. `sides` is the block at DS 0x0, `format` the text at DS 0x3263. */
void w2c_runSideTurnAnnouncementsAndUi(int16_t side, uint8_t *sides, uint8_t *w166a, uint8_t *w16a6,
                                       uint8_t *w3254, uint8_t *w325e, const uint8_t *format, uint8_t *anim);

#endif
