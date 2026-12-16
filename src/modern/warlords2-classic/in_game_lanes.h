#ifndef WARLORDS2_CLASSIC_IN_GAME_LANES_H
#define WARLORDS2_CLASSIC_IN_GAME_LANES_H

#include <stdint.h>

/* Lane 1 exports (define W2C_LANE1_IMPL in lane1.cmake) */
void w2c_generateRandomWorld(int16_t p1, int16_t p2, int16_t p3, int16_t p4); /* 4bed:0000 */
void w2c_updateRandomMapProgress(int16_t percent);                              /* 4bed:01ff */

/* Lane 2 exports (define W2C_LANE2_IMPL in lane2.cmake) */
void w2c_lockArmyTypeTable(void);                                               /* 7087:1128 */
int16_t w2c_getArmyTypeStatsAndPrice(int16_t type_id, int16_t *turns, int16_t *cost,
                                     int16_t *str, int16_t *moves, int16_t *price); /* 7087:138f */
void w2c_getArmyTypeStats(int16_t type_id, int16_t *turns, int16_t *cost,
                          int16_t *str, int16_t *moves);                        /* 7087:142c */
const char *w2c_getArmyTypeName(int16_t type_id);                               /* 7087:14f4 */
void w2c_saveSideAiWorkspaces(int fd);                                          /* 623c:0da9 */
void w2c_loadRandomHeroName(void);                                              /* 7563:0c67 */
void w2c_recruitHero(const char *name, int16_t female);                         /* 7563:031b */
void w2c_drawCityMarker4x4(int16_t city, int16_t color);                        /* 828e:07bf */
void w2c_drawSiteMarker4x4(int16_t site, int16_t color);                        /* 828e:0806 */
void w2c_drawCityHighlightBox8x8(int16_t city, int16_t color);                  /* 828e:0837 */
void w2c_drawSiteHighlightBox8x8(int16_t site, int16_t color);                  /* 828e:0868 */

/* Lane 3 exports (define W2C_LANE3_IMPL in lane3.cmake) */
void w2c_openCityCaptureDialog(const char *t1, const char *t2, int16_t side, int16_t city); /* 63fa:0000 */
void w2c_redrawGameScreenAfterDialog(int16_t draw_tac, int16_t draw_strat, int16_t center); /* 8065:011f */
void w2c_showOneLineWaitBox(const char *text);                                  /* 8065:10fb */
void w2c_showTwoLineWaitBox(const char *line1, const char *line2);              /* 8065:1160 */
void w2c_showSevenLineInfoDialog(const char *title, const char *l1, const char *l2,
                                 const char *l3, const char *l4, const char *l5, const char *l6); /* 8065:1471 */
void w2c_showPagedHelpDocument(const char *path);                               /* 8065:168d */
void w2c_drawArmySpriteWithSideColor(int16_t side, int16_t type, int16_t x, int16_t y, int16_t mask); /* 8611:08be */

/* Lane 4 exports (define W2C_LANE4_IMPL in lane4.cmake) */
void w2c_playMusicCue(int16_t cue);                                             /* 7dda:0000 */
void w2c_playCasualtySound(int16_t kind);                                       /* 7dda:0181 */
void w2c_playWarSound(void);                                                    /* 7dda:0206 */
void w2c_openInGameSidesDialog(int16_t from_game);                              /* 64d2:0000 */

#endif
