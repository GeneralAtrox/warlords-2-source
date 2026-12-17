#ifndef W2D_DLANE9_CALLS_H
#define W2D_DLANE9_CALLS_H

#include "block_hooks.h"

/* The original routines the Lane 9 report, combat and history dialogs call (W2.EXE 2.2.4).
 * Text that a routine returns, and any other far address the caller only passes on, is its 32-bit far value. */
#define L9_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L9_DATA(offset) L9_FAR(0x4573, offset)
#define L9_GAME(offset) L9_FAR(0x3ba8, offset)

/* Dialog toolkit */
W2D_CALLEE(void, w2d_l9_openDialog, (int16_t id, uint32_t phase, uint32_t draw, uint32_t event, uint32_t legal,
    uint32_t cursor));                                                          /* 1e2b:0000 */
W2D_CALLEE(void, w2d_l9_closeDialog, (void));                                   /* 1e2b:0205 */
W2D_CALLEE(void, w2d_l9_restoreArea, (int16_t x, int16_t y, int16_t right, int16_t bottom)); /* 1e2b:0271 */
W2D_CALLEE(void, w2d_l9_dropShadow, (int16_t id));                              /* b15b:0000 */
W2D_CALLEE(void, w2d_l9_setButton, (int16_t id, int16_t state));                /* 1cf2:068b */
W2D_CALLEE(void, w2d_l9_refresh, (void));                                       /* 26a9:0005 */
W2D_CALLEE(void, w2d_l9_notifyView, (void));                                    /* 1b94:0211 */
W2D_CALLEE(int16_t, w2d_l9_viewId, (void));                                     /* 1b94:0222 */
W2D_CALLEE(void, w2d_l9_inspectDialog, (int16_t dialog, int16_t *event));       /* 1605:1556 */
W2D_CALLEE(void, w2d_l9_enableArea, (int16_t id));                              /* 24da:041b */
W2D_CALLEE(void, w2d_l9_disableArea, (int16_t id));                             /* 24da:043f */
W2D_CALLEE(int16_t, w2d_l9_areaAt, (int16_t x, int16_t y));                     /* 24da:0463 */
W2D_CALLEE(void, w2d_l9_setCursor, (int16_t id));                               /* 23f9:0045 */
W2D_CALLEE(void, w2d_l9_mouseButtons, (int16_t *left, int16_t *right));         /* 23f9:002e */
W2D_CALLEE(int16_t, w2d_l9_getKey, (void));                                     /* 214b:00c6 */
W2D_CALLEE(int16_t, w2d_l9_eventPump, (void));                                  /* 1eba:03a1 */
W2D_CALLEE(void, w2d_l9_pollEvents, (void));                                    /* 1eba:0024 */
W2D_CALLEE(void, w2d_l9_flushEvents, (void));                                   /* 1eba:035c */
W2D_CALLEE(void, w2d_l9_wait, (int16_t ticks));                                 /* 2b31:005e */
W2D_CALLEE(uint8_t, w2d_l9_waitOrEvent, (int16_t ticks));                       /* 2b31:0071 */
W2D_CALLEE(void, w2d_l9_listWidth, (int16_t id, int16_t width));                /* 2175:0e24 */
W2D_CALLEE(void, w2d_l9_listReset, (int16_t id));                               /* 2175:0614 */
W2D_CALLEE(void, w2d_l9_listAppend, (int16_t id, uint8_t *text));               /* 2175:0823 */
W2D_CALLEE(void, w2d_l9_listFinish, (int16_t id, uint32_t text));               /* 2175:06f6 */
W2D_CALLEE(void, w2d_l9_listSelect, (int16_t id, int16_t row));                 /* 2175:0bbd */
W2D_CALLEE(void, w2d_l9_popup, (int16_t x, int16_t y, int16_t mode));           /* 643e:0d47 */
W2D_CALLEE(void, w2d_l9_popupLines, (uint8_t *title, uint8_t *text));           /* 643e:0d1d */
W2D_CALLEE(void, w2d_l9_popupNotice, (uint32_t title, uint32_t text));          /* 643e:0d1d */
W2D_CALLEE(void, w2d_l9_message, (uint32_t first, uint32_t second));            /* bec9:0000 */

/* Text */
W2D_CALLEE(uint32_t, w2d_l9_text, (int16_t file, int16_t group, int16_t index)); /* 32a2:0141 */
W2D_CALLEE(void, w2d_l9_setText, (int16_t id, uint32_t text));                  /* 295e:059f */
W2D_CALLEE(void, w2d_l9_setLine, (int16_t id, uint8_t *text));                  /* 295e:059f */
W2D_CALLEE(void, w2d_l9_formatText, (int16_t id, uint32_t format));             /* 295e:07c9 */
W2D_CALLEE(void, w2d_l9_formatLine, (int16_t id, uint8_t *format));             /* 295e:07c9 */
W2D_CALLEE(void, w2d_l9_formatName, (int16_t id, uint32_t format, uint8_t *name)); /* 295e:07c9 */
W2D_CALLEE(void, w2d_l9_formatPlace, (int16_t id, uint32_t format, uint32_t place, uint8_t *outcome)); /* 295e:07c9 */
W2D_CALLEE(void, w2d_l9_formatPage, (int16_t id, uint32_t format, int16_t page, int16_t pages)); /* 295e:07c9 */
W2D_CALLEE(void, w2d_l9_drawText, (int16_t font, int16_t x, int16_t y, uint32_t text, int16_t face, int16_t edge,
    int16_t shadow, int16_t style, int16_t align));                             /* 200e:024c */
W2D_CALLEE(void, w2d_l9_drawLine, (int16_t font, int16_t x, int16_t y, uint8_t *text, int16_t face, int16_t edge,
    int16_t shadow, int16_t style, int16_t align));                             /* 200e:024c */
W2D_CALLEE(int16_t, w2d_l9_textWidth, (uint32_t text, int16_t font));           /* 200e:0919 */
/* 1000:5506 sprintf with a format from the text file or the data segment */
W2D_CALLEE(void, w2d_l9_sprintfTurn, (uint8_t *to, uint32_t format, int16_t turn));
W2D_CALLEE(void, w2d_l9_sprintf1, (uint8_t *to, uint32_t format, const uint8_t *a));
W2D_CALLEE(void, w2d_l9_sprintfPlayer, (uint8_t *to, uint32_t format, uint32_t player));
W2D_CALLEE(void, w2d_l9_sprintfPair, (uint8_t *to, uint32_t format, uint32_t a, uint32_t b));
W2D_CALLEE(void, w2d_l9_sprintfText, (uint8_t *to, uint32_t format, const uint8_t *a, uint32_t b));
W2D_CALLEE(void, w2d_l9_sprintfValue, (uint8_t *to, uint32_t format, int16_t turn, int16_t value));
W2D_CALLEE(void, w2d_l9_sprintfEntry, (uint8_t *to, uint32_t format, int16_t turn, uint32_t text));

/* Drawing */
W2D_CALLEE(void, w2d_l9_sprite, (int16_t picture, int16_t sx, int16_t sy, int16_t width, int16_t height, int16_t x,
    int16_t y));                                                                /* 19c6:0114 */
W2D_CALLEE(void, w2d_l9_setColor, (int16_t color));                             /* 253f:02ea */
W2D_CALLEE(void, w2d_l9_line, (int16_t x, int16_t y, int16_t right, int16_t bottom)); /* 22a6:012f */
W2D_CALLEE(void, w2d_l9_column, (int16_t x, int16_t y, int16_t height));        /* 22a6:0356 */
W2D_CALLEE(void, w2d_l9_row, (int16_t x, int16_t y, int16_t width));            /* 22a6:02f8 */
W2D_CALLEE(int16_t, w2d_l9_getPixel, (int16_t x, int16_t y));                   /* 22a6:0004 */
W2D_CALLEE(void, w2d_l9_setPixel, (int16_t x, int16_t y));                      /* 22a6:0053 */
W2D_CALLEE(void, w2d_l9_box, (int16_t x, int16_t y, int16_t right, int16_t bottom)); /* 267f:0004 */
W2D_CALLEE(void, w2d_l9_fill, (int16_t x, int16_t y, int16_t right, int16_t bottom)); /* 267f:0063 */
W2D_CALLEE(void, w2d_l9_bevel, (int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t light,
    int16_t dark)); /* 267f:017f */
/* bb3d:0bb1 unit, side, bitmap, x, y, shades and, in h, the hero's medals */
W2D_CALLEE(void, w2d_l9_drawArmy, (int16_t unit, int16_t side, int16_t bitmap, int16_t x, int16_t y, int16_t a,
    int16_t b, int16_t c, int16_t d, int16_t medal, int16_t e, int16_t f));
W2D_CALLEE(void, w2d_l9_drawShield, (int16_t side, int16_t size, int16_t bitmap, int16_t x, int16_t y)); /* bb3d:0ed2 */
W2D_CALLEE(void, w2d_l9_drawStrategicMap, (int16_t a, int16_t b, int16_t c, int16_t d)); /* b21f:0000 */
W2D_CALLEE(void, w2d_l9_drawStrategicMarks, (int16_t a, int16_t b));            /* b21f:07bf */
W2D_CALLEE(void, w2d_l9_drawStrategicCities, (int16_t a, int16_t b, uint32_t owners)); /* b21f:164e */

/* Game and files */
W2D_CALLEE(int16_t, w2d_l9_turn, (void));                                       /* 91a2:2f0b */
W2D_CALLEE(void, w2d_l9_screenCapture, (void));                                 /* 91a2:0e07 */
W2D_CALLEE(void, w2d_l9_redrawMain, (int16_t a, int16_t b, int16_t c));         /* 91a2:0126 */
W2D_CALLEE(int16_t, w2d_l9_cityAt, (int16_t x, int16_t y));                     /* 81e1:047e */
W2D_CALLEE(int16_t, w2d_l9_nearestCity, (int16_t x, int16_t y, int16_t side, int16_t any)); /* 81e1:0538 */
W2D_CALLEE(void, w2d_l9_countCities, (void));                                   /* 81e1:0428 */
W2D_CALLEE(void, w2d_l9_winning, (uint8_t *scores));                            /* a619:0962 */
W2D_CALLEE(void, w2d_l9_openRankings, (void));                                  /* b743:0000 */
W2D_CALLEE(int16_t, w2d_l9_commNumber, (void));                                 /* 1def:0060 */
W2D_CALLEE(void, w2d_l9_sendEvents, (int16_t side));                            /* 1762:1997 */
W2D_CALLEE(void, w2d_l9_playEffect, (int16_t effect));                          /* ae5a:016a */
W2D_CALLEE(void, w2d_l9_playCombat, (void));                                    /* ae5a:01ac */
W2D_CALLEE(void, w2d_l9_stopEffects, (int16_t wait));                           /* 1a7f:0ddd */
W2D_CALLEE(int16_t, w2d_l9_openFile, (uint32_t name, uint16_t mode));           /* 1f05:02e9 */
W2D_CALLEE(void, w2d_l9_closeFile, (int16_t file));                             /* 1f05:0300 */
W2D_CALLEE(void, w2d_l9_readFile, (int16_t file, uint8_t *to, int16_t size));   /* 1f05:0310 */
W2D_CALLEE(void, w2d_l9_writeFile, (int16_t file, uint8_t *from, int16_t size)); /* 1f05:0481 */
W2D_CALLEE(void, w2d_l9_seekFile, (int16_t file, int32_t to, int16_t from));    /* 1f05:0498 */

/* Lane 9 routines another Lane 9 routine calls; the live C is the w2d_ function named beside each */
W2D_CALLEE(void, w2d_l9_countEventHeroes, (void));                              /* 7d1a:01c7 w2d_countEventHeroes */
W2D_CALLEE(void, w2d_l9_eventHeroName, (int16_t index));                        /* 7d1a:02a2 w2d_eventHeroName */
W2D_CALLEE(void, w2d_l9_drawRptevt, (void));                                    /* 7d1a:0330 w2d_drawRptevt */
W2D_CALLEE(void, w2d_l9_combatAnimation, (int16_t x, int16_t y, uint8_t pause)); /* 85b8:0000 */
W2D_CALLEE(void, w2d_l9_openCombat, (void));                                    /* 85b8:0446 w2d_openCombat */
W2D_CALLEE(uint8_t, w2d_l9_initFrpt, (void));                                   /* 880f:0847 w2d_initFrpt */
W2D_CALLEE(void, w2d_l9_openFrpt, (void));                                      /* 880f:0000 w2d_openFrpt */
W2D_CALLEE(void, w2d_l9_firstFrpt, (void));                                     /* 880f:0899 w2d_firstFrpt */
W2D_CALLEE(void, w2d_l9_drawFrpt, (void));                                      /* 880f:02ad w2d_drawFrpt */
W2D_CALLEE(void, w2d_l9_drawFrptIcons, (void));                                 /* 880f:08ed w2d_drawFrptIcons */
W2D_CALLEE(int16_t, w2d_l9_frptAt, (int16_t index));                            /* 880f:0b36 w2d_frptAt */
W2D_CALLEE(int16_t, w2d_l9_findClosestFight, (int16_t x, int16_t y));           /* 880f:0b95 w2d_findClosestFight */
W2D_CALLEE(void, w2d_l9_drawReport, (uint8_t all, uint8_t turn));               /* 8d32:0080 w2d_drawReport */
W2D_CALLEE(void, w2d_l9_drawReportGraph, (void));                               /* 8d32:0320 w2d_drawReportGraph */
W2D_CALLEE(void, w2d_l9_setReportMode, (int16_t mode));                         /* 8d32:0880 w2d_setReportMode */
W2D_CALLEE(void, w2d_l9_setReportTurn, (int16_t value, uint8_t place));         /* 8d32:08b6 w2d_setReportTurn */
W2D_CALLEE(void, w2d_l9_closeReport, (void));                                   /* 8d32:0983 w2d_closeReport */
W2D_CALLEE(uint8_t, w2d_l9_loadHistory, (void));                                /* 8d32:0e54 w2d_loadHistory */
W2D_CALLEE(void, w2d_l9_freeHistory, (void));                                   /* 8d32:0eff w2d_freeHistory */
W2D_CALLEE(uint32_t, w2d_l9_cityOwners, (int16_t turn));                        /* 8d32:0f66 w2d_getCityHistory */
W2D_CALLEE(void, w2d_l9_initEvents, (void));                                    /* 8d32:10b5 w2d_initEventRecords */
W2D_CALLEE(int16_t, w2d_l9_collectEvents, (uint8_t *events, uint8_t *size));    /* 8d32:11de */
W2D_CALLEE(uint32_t, w2d_l9_eventText, (uint8_t type, int16_t a, int16_t b, uint8_t *name)); /* 8d32:13da */
W2D_CALLEE(void, w2d_l9_drawReportEvents, (void));                              /* 8d32:16a8 w2d_drawReportEvents */
W2D_CALLEE(void, w2d_l9_drawTimeline, (uint8_t all));                           /* 8d32:1867 w2d_drawTimeline */

#endif
