#ifndef W2D_DLANE3_CALLS_H
#define W2D_DLANE3_CALLS_H

#include "block_hooks.h"

/* The original routines the Lane 3 popups, army list, city dialog and map animations call (W2.EXE 2.2.4).
 * Text that a routine returns, and any other far address the caller only passes on, is its 32-bit far value. */

/* 1000:5506 sprintf with the caller's text */
W2D_CALLEE(void, w2d_l3_formatName, (uint8_t *to, uint32_t format, const uint8_t *text));
/* 1000:5506 sprintf with one number */
W2D_CALLEE(void, w2d_l3_formatNumber, (uint8_t *to, uint32_t format, int16_t value));
/* 1000:5506 sprintf with two texts */
W2D_CALLEE(void, w2d_l3_formatPair, (uint8_t *to, uint32_t format, uint32_t a, uint32_t b));
W2D_CALLEE(void, w2d_l3_formatPlain, (uint8_t *to, uint32_t format));  /* 1000:5506 sprintf with nothing to fill in */
/* 1000:5506 sprintf with one text */
W2D_CALLEE(void, w2d_l3_formatText, (uint8_t *to, uint32_t format, uint32_t text));
W2D_CALLEE(void, w2d_l3_appendText, (uint8_t *to, uint32_t more));  /* 1000:55c3 strcat */
W2D_CALLEE(void, w2d_l3_copyText, (uint8_t *to, uint32_t from));  /* 1000:5632 strcpy */
/* 1605:07e9 opens a game file of a kind for reading; below 0 it failed */
W2D_CALLEE(int16_t, w2d_l3_openFile, (int16_t a, const uint8_t *b, uint16_t c));
/* 1605:107c what a click on a square does */
W2D_CALLEE(int16_t, w2d_l3_clickKind, (int16_t a, int16_t b, int16_t c));
/* 1605:1556 what the right button tells about a dialog */
W2D_CALLEE(void, w2d_l3_inspectDialog, (int16_t dialog, uint8_t *event));
W2D_CALLEE(void, w2d_l3_cityRenamed, (int16_t a));  /* 1762:17d9 tells the other computer a city's name */
/* 1762:23f5 notes what a side did to a city */
W2D_CALLEE(void, w2d_l3_cityEvent, (int16_t a, int16_t b, int16_t c));
/* 19c6:0088 part of a picture: picture, x, y, width, height, to x, y */
W2D_CALLEE(void, w2d_l3_part, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
/* 19c6:0114 masked part of a picture */
W2D_CALLEE(void, w2d_l3_sprite, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
/* 19c6:02d9 masked part of a picture in a shade */
W2D_CALLEE(void, w2d_l3_shadedSprite, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f,
    int16_t g, int16_t h));
W2D_CALLEE(void, w2d_l3_notifyView, (void));  /* 1b94:0211 w2d_notifyView: runs the view's legal handler */
W2D_CALLEE(int16_t, w2d_l3_viewId, (void));  /* 1b94:0222 w2d_viewIdentifier: the view on top */
W2D_CALLEE(int16_t, w2d_l3_dice, (int16_t a, int16_t b, int16_t c));  /* 1bb7:0676 w2d_xDice */
W2D_CALLEE(void, w2d_l3_setButton, (int16_t a, int16_t b));  /* 1cf2:068b w2d_xSetButton */
W2D_CALLEE(void, w2d_l3_hideButton, (int16_t a));  /* 1cf2:0b33 w2d_xDisableButton */
/* 1e2b:0000 _xOpenDialog: dialog, then its handlers as in openAt */
W2D_CALLEE(void, w2d_l3_openDialog, (int16_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f));
/* 1e2b:0030 opens dialog a at (b, c): its pre/post, draw, event, legal and cursor handlers */
W2D_CALLEE(void, w2d_l3_openAt, (int16_t a, int16_t b, int16_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g,
    uint32_t h));
W2D_CALLEE(void, w2d_l3_closeDialog, (void));  /* 1e2b:0205 closes the dialog on top */
/* 1e2b:0271 puts the dialog's background back: left, top, right, bottom */
W2D_CALLEE(void, w2d_l3_restoreArea, (int16_t a, int16_t b, int16_t c, int16_t d));
W2D_CALLEE(void, w2d_l3_exitGame, (void));  /* 1eba:0465 leaves the game */
W2D_CALLEE(void, w2d_l3_closeFile, (int16_t a));  /* 1f05:0300 _xFileClose */
W2D_CALLEE(void, w2d_l3_readFile, (int16_t a, uint8_t *b, uint16_t nb));  /* 1f05:0310 reads from a file */
/* 200e:024c text in a font at x, y with its colours */
W2D_CALLEE(void, w2d_l3_textAt, (int16_t a, int16_t b, int16_t c, uint32_t d, int16_t e, int16_t f, int16_t g,
    int16_t h, int16_t i));
/* 200e:024c text from the caller's buffer */
W2D_CALLEE(void, w2d_l3_textAtOwn, (int16_t a, int16_t b, int16_t c, const uint8_t *d, int16_t e, int16_t f,
    int16_t g, int16_t h, int16_t i));
W2D_CALLEE(void, w2d_l3_cursor, (int16_t a));  /* 23f9:0045 sets the mouse pointer */
W2D_CALLEE(void, w2d_l3_cursorPop, (void));  /* 23f9:00a4 after a dialog closed */
W2D_CALLEE(void, w2d_l3_cursorPush, (void));  /* 23f9:00c3 before a dialog opens */
W2D_CALLEE(void, w2d_l3_enableArea, (int16_t a));  /* 24da:041b enables a mouse area */
W2D_CALLEE(void, w2d_l3_disableArea, (int16_t a));  /* 24da:043f disables a mouse area */
W2D_CALLEE(int16_t, w2d_l3_areaAt, (int16_t a, int16_t b));  /* 24da:0463 the mouse area at x, y */
W2D_CALLEE(void, w2d_l3_penColour, (int16_t a));  /* 253f:02ea sets the drawing colour */
W2D_CALLEE(void, w2d_l3_box, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 267f:0004 a box */
W2D_CALLEE(void, w2d_l3_fillBox, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 267f:0063 a filled box */
/* 267f:017f a box in two colours */
W2D_CALLEE(void, w2d_l3_sunkBox, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f));
W2D_CALLEE(void, w2d_l3_refresh, (void));  /* 26a9:0005 redraws what changed (W3 xRefresh) */
/* 26a9:00f3 redraws one rectangle */
W2D_CALLEE(void, w2d_l3_refreshRect, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 278c:0b4a sets a scroll bar's range: bar, first, last */
W2D_CALLEE(void, w2d_l3_scrollRange, (int16_t a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_scrollPage, (int16_t a, int16_t b));  /* 278c:0ca9 sets a scroll bar's page */
W2D_CALLEE(void, w2d_l3_setText, (int16_t a, uint32_t b));  /* 295e:059f sets a dialog text (W3 xSetStrv) */
/* 295e:059f sets a dialog text (the trace logs its address) */
W2D_CALLEE(void, w2d_l3_setTextAt, (int16_t a, uint32_t b));
/* 295e:059f sets a dialog text from the caller's buffer */
W2D_CALLEE(void, w2d_l3_setTextOwn, (int16_t a, const uint8_t *b));
/* 32a2:0141 text of a string file: its handle, group and number */
W2D_CALLEE(uint32_t, w2d_l3_text, (int16_t a, int16_t b, int16_t c));
/* 76ab:0087 w2d_collectArmiesAt: lists the armies on a square at ds:0x8008 */
W2D_CALLEE(void, w2d_l3_collectArmies, (int16_t a, int16_t b, int16_t *c));
/* 76ab:068e selects the armies on a square */
W2D_CALLEE(void, w2d_l3_selectStack, (int16_t a, int16_t b, int16_t c));
/* 76ab:0c76 puts the listed armies in their fighting order */
W2D_CALLEE(void, w2d_l3_sortArmies, (int16_t a, int16_t b));
/* 77f6:0000 w2d_openCityDialog: mode, x, y */
W2D_CALLEE(void, w2d_l3_openCityDialog, (int16_t a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_drawCityDialog, (int16_t a));  /* 77f6:02f6 w2d_drawCityDialog: whether to open it */
W2D_CALLEE(uint8_t, w2d_l3_inView, (int16_t a, int16_t b));  /* 7cd3:0309 whether a square is in the map view */
/* 7ee9:1075 the name and description of a kind of terrain, 50 bytes each */
W2D_CALLEE(void, w2d_l3_terrainText, (int16_t a, uint8_t *b, uint8_t *c));
W2D_CALLEE(int16_t, w2d_l3_getCityAt, (int16_t a, int16_t b));  /* 81e1:047e w2d_getCityAt */
W2D_CALLEE(int16_t, w2d_l3_getRuinAt, (int16_t a, int16_t b));  /* 81e1:04f1 w2d_getRuinAt */
/* 81e1:0538 the city nearest to a square, of a side or 14 for any; -1 none */
W2D_CALLEE(int16_t, w2d_l3_nearestCity, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 81e1:0623 the site nearest to a square; -1 none */
W2D_CALLEE(int16_t, w2d_l3_nearestSite, (int16_t a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_visitSite, (int16_t a, int16_t b));  /* 8360:0000 looks at the site on a square */
W2D_CALLEE(void, w2d_l3_searchRuin, (int16_t a, int16_t b));  /* 8360:206a searches the site on a square */
W2D_CALLEE(void, w2d_l3_tutorial, (int16_t a, uint32_t b));  /* 896e:0000 a tutorial message */
/* 89e7:0851 w2d_standardPlantedAt: where a side's standard is, 0 nowhere */
W2D_CALLEE(int16_t, w2d_l3_standard, (int16_t side, int16_t *x, int16_t *y));
W2D_CALLEE(void, w2d_l3_redrawMain, (int16_t a, int16_t b, int16_t c));  /* 91a2:0126 redraws the main screen */
W2D_CALLEE(void, w2d_l3_helpKey, (void));  /* 91a2:0e07 what the help key does */
W2D_CALLEE(void, w2d_l3_selectGroup, (int16_t a, int16_t b));  /* 91a2:2171 takes up the group on a square */
/* 9789:0000 moves the group to a square */
W2D_CALLEE(void, w2d_l3_moveTo, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 9d28:0037 w2d_chooseCityProduction: makes the type in a slot */
W2D_CALLEE(void, w2d_l3_chooseProduction, (int16_t a));
W2D_CALLEE(void, w2d_l3_stopProduction, (void));  /* 9d28:00ff w2d_stopCityProduction */
/* 9d28:01dd a click on the production map */
W2D_CALLEE(void, w2d_l3_clickProduction, (int16_t a, int16_t b, int16_t c));
/* 9d28:0372 the cities that send armies to a city, four words at most */
W2D_CALLEE(void, w2d_l3_vectorSources, (int16_t city, uint8_t *from, int16_t *count));
W2D_CALLEE(void, w2d_l3_holdVectoring, (int16_t a));  /* 9d28:0470 sets what a click on the vectoring map chooses */
/* 9d28:059f a click on the vectoring map */
W2D_CALLEE(void, w2d_l3_clickVectoring, (int16_t a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_vectorMap, (void));  /* 9d28:0724 the strategic map with production and vectoring */
W2D_CALLEE(void, w2d_l3_beginVectoring, (void));  /* 9d28:07c7 starts to choose where the city's armies go */
/* 9d28:15c0 an army type's record: name at +2, strength +0x16, moves +0x1c */
W2D_CALLEE(void, w2d_l3_typeRecord, (int16_t a, uint8_t *b));
W2D_CALLEE(uint32_t, w2d_l3_typeName, (int16_t a));  /* 9d28:160e an army type's name */
W2D_CALLEE(void, w2d_l3_buildDialog, (void));  /* a3fc:0000 opens the dialog to build in the city */
/* ade8:0000 the two lines of the signpost on a square, 50 bytes each */
W2D_CALLEE(void, w2d_l3_signText, (int16_t a, int16_t b, uint8_t *c, uint8_t *d));
W2D_CALLEE(void, w2d_l3_showGroup, (void));  /* aeed:0f27 shows the group's armies */
/* aeed:1fd0 what an army type is good at, in words */
W2D_CALLEE(uint32_t, w2d_l3_typeText, (int16_t a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_help, (int16_t a));  /* b15b:0000 a dialog's help page */
/* b21f:0000 draws the strategic map in the dialog */
W2D_CALLEE(void, w2d_l3_mapBox, (int16_t a, int16_t b, int16_t c, int16_t d));
W2D_CALLEE(void, w2d_l3_mapShow, (int16_t a, int16_t b));  /* b21f:07bf shows the strategic map */
/* b21f:08ae draws the sites on the strategic map, one of them marked */
W2D_CALLEE(void, w2d_l3_mapSites, (int16_t a, int16_t b, int16_t c));
/* b21f:1230 draws the cities on the strategic map, one of them marked */
W2D_CALLEE(void, w2d_l3_mapCities, (int16_t a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_redrawTile, (int16_t a, int16_t b));  /* bb3d:028e redraws one square of the map view */
/* bb3d:0b43 w2d_drawTerrainTile: tile, 0, x, y */
W2D_CALLEE(void, w2d_l3_drawTile, (int16_t a, int16_t b, int16_t c, int16_t d));
/* bb3d:0bb1 draws an army */
W2D_CALLEE(void, w2d_l3_army, (int16_t type, int16_t side, int16_t screen, int16_t x, int16_t y, int16_t a,
    int16_t b, int16_t medal, int16_t flag, int16_t shade, int16_t c, int16_t d));
/* bb3d:0ed2 draws a side's shield: side, size, 0, x, y */
W2D_CALLEE(void, w2d_l3_shield, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
W2D_CALLEE(uint8_t, w2d_l3_visible, (int16_t a, int16_t b, int16_t c));  /* bb3d:1ebb whether a square is explored */
/* bec9:0000 a message box with the caller's text */
W2D_CALLEE(void, w2d_l3_message, (const uint8_t *a, int16_t b, int16_t c));
W2D_CALLEE(void, w2d_l3_messageAt, (uint32_t a, int16_t b, int16_t c));  /* bec9:0000 a message box */
/* bec9:01d3 asks for a text: three lines, the text, 1, its length and 128 */
W2D_CALLEE(uint8_t, w2d_l3_askText, (uint32_t a, uint32_t b, uint32_t c, uint8_t *d, int16_t e, int16_t f,
    int16_t g));

/* Words in the original's byte layout. */
static inline int16_t l3_word(const uint8_t *p, int offset)
{
    return (int16_t)(p[offset] | p[offset + 1] << 8);
}

static inline void l3_put(uint8_t *p, int offset, int value)
{
    p[offset] = (uint8_t)value;
    p[offset + 1] = (uint8_t)(value >> 8);
}

/* Far values the original passes on: the data segment (Ghidra 5573), the game state (4ba8) and the thunks of a
 * dialog's handlers. */
#define L3_DS(offset) (0x45730000u | (uint16_t)(offset))
#define L3_STATE(offset) (0x3ba80000u | (uint16_t)(offset))

#endif
