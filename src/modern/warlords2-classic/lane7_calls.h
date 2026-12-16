#ifndef WARLORDS2_CLASSIC_LANE7_CALLS_H
#define WARLORDS2_CLASSIC_LANE7_CALLS_H

#include "block_hooks.h"
#include "lane4_calls.h"

/* The original routines the Lane 7 dialogs, popups and map drawing call (WARLORD2.EXE 1.02), beside those that
 * lane4_calls.h already names. A far address the caller only passes on is its 32-bit far value. */

W2C_CALLEE(int16_t, w2c_l7ReadKey, (void));  /* 1000:3708 getch */
W2C_CALLEE(int16_t, w2c_l7KeyWaiting, (void));  /* 1000:38dc kbhit */
W2C_CALLEE(int16_t, w2c_l7OpenFile, (uint32_t a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(int16_t, w2c_l7OpenForWrite, (uint32_t a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(void, w2c_l7CloseFile, (int16_t a));  /* 170b:003a close */
W2C_CALLEE(int16_t, w2c_l7ReadFile, (int16_t file, uint8_t *to, uint16_t size));  /* 170b:006d read */
W2C_CALLEE(void, w2c_l7PressKey, (int16_t a, int16_t b));  /* 17be:0064 dispatchUiKey */
W2C_CALLEE(void, w2c_l7LockSet, (int16_t a));  /* 1997:060a locks a picture's planes in memory */
W2C_CALLEE(void, w2c_l7UnlockSet, (int16_t a));  /* 1997:06bb lets a picture's planes go */
W2C_CALLEE(void, w2c_l7TacticalClick, (int16_t a));  /* 1b62:0405 handleTacticalMapClick */
W2C_CALLEE(void, w2c_l7SetDestination, (int16_t a, int16_t b));  /* 1c8c:0007 setSelectedArmyDestination */
W2C_CALLEE(void, w2c_l7MoveSelection, (int16_t a, int16_t b));  /* 1c8c:01fd moveHumanSelection */
W2C_CALLEE(uint32_t, w2c_l7OrderMemory, (int16_t a));  /* 1d28:01d5 memory for the order as it was */
/* 1f00:000c one point of a picture, through ds:0x69d0 */
W2C_CALLEE(void, w2c_l7Pixel, (uint32_t a, int16_t b, int16_t c, int16_t d));
/* 1f00:0c4d blitMaskedEgaRectangle, through ds:0x69c8 */
W2C_CALLEE(void, w2c_l7CopyMasked, (uint32_t from, int16_t x, int16_t y, int16_t width, int16_t height,
    uint32_t to, int16_t to_x, int16_t to_y, uint32_t mask, int16_t mask_x, int16_t mask_y));
/* 2012:0f08 drawPictureVerticalLine */
W2C_CALLEE(void, w2c_l7MenuPost, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e));
/* 2133:00b8 a line in a picture: from x, y to x, y; over a saved copy if given */
W2C_CALLEE(void, w2c_l7LineIn, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e, uint32_t f));
W2C_CALLEE(int16_t, w2c_l7CommandOn, (int16_t a));  /* 2372:0f9f isMenuCommandEnabled */
/* 24d0:009d copies part of the workspace to the screen, between hiding and showing the mouse */
W2C_CALLEE(void, w2c_l7ShowPart, (uint32_t a, const uint64_t *b, int16_t c, int16_t d));
/* 24d0:0497 rows of a rectangle in one colour */
W2C_CALLEE(void, w2c_l7DitherRect, (uint32_t a, const uint64_t *b, int16_t c));
/* 540d:0000 findOrAddSignpostAt: a signpost's two lines */
W2C_CALLEE(void, w2c_l7Signpost, (int16_t a, int16_t b, uint8_t *c, uint8_t *d));
W2C_CALLEE(void, w2c_l7ButtonsLooks, (void));  /* 545c:0101 setUserButtonsDialogLooks */
W2C_CALLEE(void, w2c_l7DrawButtons, (int16_t a));  /* 545c:014a drawUserButtonsDialog */
W2C_CALLEE(void, w2c_l7UdbCompose, (void));  /* 545c:030a udbCompose: draws the four buttons */
W2C_CALLEE(void, w2c_l7UdbSave, (void));  /* 545c:047b saves the four choices */
/* 545c:04ac readUdbCommandName: a command's record of UDB.DAT */
W2C_CALLEE(void, w2c_l7CommandRecord, (int16_t index, uint8_t *record));
/* 545c:050b udbRecord: the record of a menu command */
W2C_CALLEE(void, w2c_l7CommandByName, (int16_t command, uint8_t *record));
W2C_CALLEE(void, w2c_l7AttackLand, (int16_t a, int16_t b));  /* 67cc:0000 attackHumanLand */
W2C_CALLEE(void, w2c_l7MilitaryAdvice, (int16_t a, int16_t b));  /* 67cc:1f19 openMilitaryAdvisorDialog */
W2C_CALLEE(void, w2c_l7UnitIcon, (int16_t a, int16_t b, int16_t c));  /* 6a35:0000 drawCombatUnitIcon */
W2C_CALLEE(void, w2c_l7OpenCombat, (void));  /* 6a35:041c openCombatDialog */
W2C_CALLEE(void, w2c_l7FightLooks, (void));  /* 6a89:1067 setFightingOrderLooks */
/* 7087:0410 citiesVectoringTo: the cities that send their armies there, at most four */
W2C_CALLEE(void, w2c_l7VectoringTo, (int16_t city, uint64_t *sources, int16_t *count));
W2C_CALLEE(void, w2c_l7ArmyType, (int16_t a, uint8_t *b));  /* 7087:14ac armytypeLookup: an army type's record */
W2C_CALLEE(void, w2c_l7OpenCity, (int16_t a, int16_t b, int16_t c));  /* 7204:0000 openCityDialog */
/* 740d:032a drawArmyTypePopupBody */
W2C_CALLEE(void, w2c_l7TypePopup, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
W2C_CALLEE(void, w2c_l7SignpostPopup, (int16_t a, int16_t b));  /* 740d:0a1c openSignpostPopup */
W2C_CALLEE(void, w2c_l7StackPopup, (int16_t a, int16_t b));  /* 740d:0bad openTileStackPopup */
W2C_CALLEE(void, w2c_l7CityPopup, (int16_t a));  /* 740d:0c73 drawCityTilePopup */
W2C_CALLEE(void, w2c_l7SitePopup, (int16_t a));  /* 740d:0fd7 drawSiteTilePopup */
W2C_CALLEE(void, w2c_l7TwoLines, (uint32_t a, uint32_t b));  /* 740d:10e1 drawTwoLineInfoPopup */
W2C_CALLEE(void, w2c_l7OpenPopup, (int16_t a, int16_t b, int16_t c));  /* 740d:1201 openFloatingPopupBox */
/* 740d:131a measureFloatingPopupBox */
W2C_CALLEE(void, w2c_l7MeasurePopup, (uint8_t *a, uint8_t *b, uint8_t *c, int16_t d, int16_t e, int16_t f));
W2C_CALLEE(void, w2c_l7ClampPopup, (uint8_t *a, int16_t b, int16_t c));  /* 740d:1486 clampPopupCoordsToMapView */
W2C_CALLEE(int16_t, w2c_l7StandardAt, (int16_t side, int16_t *x, int16_t *y));  /* 7563:0b47 standardPlantedAt */
W2C_CALLEE(int16_t, w2c_l7ShortcutKey, (int16_t a));  /* 7ae8:0000 findShortcutKeyForMenuCommand */
/* 7dda:0181 playCasualtySound: 0 for the attacker's, 1 for the defender's */
W2C_CALLEE(void, w2c_l7Casualty, (int16_t a));
W2C_CALLEE(void, w2c_l7KeysFlush, (void));  /* 7ecb:01f1 throws waiting keys away */
W2C_CALLEE(void, w2c_l7GameLooks, (void));  /* 8065:0174 gameButtonLooks */
W2C_CALLEE(void, w2c_l7OrderLooks, (void));  /* 8065:0174 gameButtonLooks */
W2C_CALLEE(void, w2c_l7PanMap, (int16_t a, int16_t b));  /* 8065:0e04 beginStrategicMapPanOrClick */
W2C_CALLEE(int16_t, w2c_l7CityAt, (int16_t a, int16_t b));  /* 828e:044a getCityAt */
W2C_CALLEE(void, w2c_l7LoadColors, (void));  /* 834b:2a11 loadMapColors */
W2C_CALLEE(void, w2c_l7FreeColors, (void));  /* 834b:2bb6 frees the map's colours */
W2C_CALLEE(void, w2c_l7RedrawView, (void));  /* 8611:0053 redrawMapDisplay */
W2C_CALLEE(void, w2c_l7CentreView, (int16_t a, int16_t b));  /* 8611:0629 centerTacticalViewportAt */
W2C_CALLEE(void, w2c_l7LoadExplored, (void));  /* 8611:0d39 loadSideExploration */
W2C_CALLEE(void, w2c_l7SaveExplored, (void));  /* 8611:0e68 saveSideExploration */
W2C_CALLEE(int16_t, w2c_l7HiddenMask, (int16_t a, int16_t b, int16_t c));  /* 8611:1055 hiddenNeighbourMask */
W2C_CALLEE(int16_t, w2c_l7TileVisible, (int16_t a, int16_t b, int16_t c));  /* 8611:15ff isFootprintVisibleToSide */

#endif
