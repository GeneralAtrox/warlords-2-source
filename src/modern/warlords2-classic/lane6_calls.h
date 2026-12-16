#ifndef WARLORDS2_CLASSIC_LANE6_CALLS_H
#define WARLORDS2_CLASSIC_LANE6_CALLS_H

#include "block_hooks.h"

/* The original routines the Lane 6 city, production, hero and combat dialogs call (WARLORD2.EXE 1.02).
 * Text that a routine returns, and any other far address the caller only passes on, is its 32-bit far value. */

/* 1000:4944 sprintf with two texts */
W2C_CALLEE(void, w2c_l6BvFormatTwo, (uint8_t *a, uint32_t b, const uint8_t *c, const uint8_t *d));
W2C_CALLEE(void, w2c_l6FormatName, (uint8_t *a, uint32_t b, const uint8_t *c));  /* 1000:4944 sprintf with one text */
W2C_CALLEE(void, w2c_l6FormatOneFar, (uint8_t *a, uint32_t b, uint32_t c));  /* 1000:4944 sprintf with one text */
W2C_CALLEE(void, w2c_l6FormatText, (uint8_t *a, uint32_t b));  /* 1000:4944 sprintf with the format alone */
/* 1000:4944 sprintf with two words */
W2C_CALLEE(void, w2c_l6FormatTurnWord, (uint8_t *a, uint32_t b, int16_t c, int16_t d));
/* 1000:4944 sprintf with two texts */
W2C_CALLEE(void, w2c_l6FormatTwo, (uint8_t *a, uint32_t b, uint32_t c, uint32_t d));
W2C_CALLEE(void, w2c_l6FormatWord, (uint8_t *a, uint32_t b, int16_t c));  /* 1000:4944 sprintf with one word */
W2C_CALLEE(void, w2c_l6CdCat, (uint8_t *to, uint32_t from));  /* 1000:4a01 strcat */
W2C_CALLEE(int16_t, w2c_l6CoStrcmp, (const uint8_t *a, const uint8_t *b));  /* 1000:4a40 strcmp */
W2C_CALLEE(void, w2c_l6CdCopy, (uint8_t *to, uint32_t from));  /* 1000:4a70 strcpy */
W2C_CALLEE(void, w2c_l6CoStrcpy, (const uint8_t *a, const uint8_t *b));  /* 1000:4a70 strcpy */
W2C_CALLEE(int16_t, w2c_l6CoOpen, (const uint8_t *a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(void, w2c_l6CoClose, (int16_t a));  /* 170b:003a close */
W2C_CALLEE(int16_t, w2c_l6CoReadFar, (int16_t a, uint32_t b, uint16_t nb));  /* 170b:006d read */
W2C_CALLEE(void, w2c_l6HdUiReset, (void));  /* 18a9:0345 clears the buttons' pressed states */
W2C_CALLEE(void, w2c_l6Hide, (int16_t a));  /* 18a9:03b3 uiHide */
W2C_CALLEE(void, w2c_l6RedrawLook, (int16_t a, int16_t b));  /* 18a9:05f0 uiRedrawLook */
W2C_CALLEE(void, w2c_l6SetLook, (int16_t a, int16_t b));  /* 18a9:066e uiSetLook */
W2C_CALLEE(void, w2c_l6EnableArea, (int16_t a));  /* 18a9:07ed uiEnableArea */
W2C_CALLEE(void, w2c_l6DisableArea, (int16_t a));  /* 18a9:0839 uiDisableArea */
/* 1997:0129 part of a picture: picture, x, y, width, height, to x, y */
W2C_CALLEE(void, w2c_l6Part, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
/* 1997:027e masked part of a picture */
W2C_CALLEE(void, w2c_l6Sprite, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
W2C_CALLEE(void, w2c_l6LoadPicture, (int16_t a));  /* 1997:034a */
W2C_CALLEE(int16_t, w2c_l6Distance, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 1a8b:0acc mapDistance */
/* 1b62:007d armiesAtTile: the list is ds:0x5e1e */
W2C_CALLEE(uint32_t, w2c_l6HdArmiesAt, (int16_t a, int16_t b, int16_t *c));
W2C_CALLEE(uint32_t, w2c_l6CoMemAlloc, (uint32_t a, int16_t b, int16_t c, int16_t d));  /* 1d28:011f mem_alloc */
W2C_CALLEE(uint32_t, w2c_l6CoMemLock, (uint32_t a));  /* 1d28:069a mem_lock */
W2C_CALLEE(void, w2c_l6CoMemUnlock, (uint32_t a));  /* 1d28:07a9 mem_unlock */
/* 1f00:0c4d the screen driver's blit (FUN_1f00_0c4d), called through the far pointer at ds:0x69c8, which the screen driver's init sets to 0f00:0c4d */
W2C_CALLEE(void, w2c_l6BvBlit, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e, uint32_t f, int16_t g,
    int16_t h, uint32_t i, int16_t j, int16_t k));
W2C_CALLEE(void, w2c_l6BvPoint, (uint32_t *a, int16_t b, int16_t c));  /* 216d:000e makes a point */
/* 216d:002e makes a rectangle */
W2C_CALLEE(void, w2c_l6BvRect, (uint64_t *a, int16_t b, int16_t c, int16_t d, int16_t e));
W2C_CALLEE(void, w2c_l6Frame, (const uint64_t *a));  /* 216d:01fd frame of a rectangle */
W2C_CALLEE(void, w2c_l6Fill, (const uint64_t *a));  /* 216d:0288 fills a rectangle */
W2C_CALLEE(void, w2c_l6MouseShow, (void));  /* 22bf:0757 */
W2C_CALLEE(void, w2c_l6MouseHide, (void));  /* 22bf:07a5 */
W2C_CALLEE(void, w2c_l6BvMouse, (uint32_t *a));  /* 22bf:0af4 where the mouse is */
W2C_CALLEE(void, w2c_l6MouseAt, (uint8_t *a));  /* 22bf:0af4 */
W2C_CALLEE(void, w2c_l6Pen, (int16_t a));  /* 24d0:0002 drawing colour */
/* 24d0:009d draws a rectangle on a screen */
W2C_CALLEE(void, w2c_l6BvBox, (uint32_t a, const uint64_t *b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_l6Box, (const uint64_t *a, int16_t b, int16_t c));  /* 24d0:02e5 sunken or raised box */
/* 4976:1ded quest_check */
W2C_CALLEE(int16_t, w2c_l6CheckQuest, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
/* 54e0:0000 the chosen army's strengths, time and cost */
W2C_CALLEE(void, w2c_l6CdProduction, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f,
    int16_t g, int16_t h, int16_t i));
W2C_CALLEE(void, w2c_l6DialogOpen, (int16_t a));  /* 54f6:0000 */
W2C_CALLEE(void, w2c_l6DialogClose, (void));  /* 54f6:069c */
W2C_CALLEE(void, w2c_l6RestoreArea, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 54f6:070b dialogRestore */
/* 54f6:07e4 restoreDialogSubRectPlanar */
W2C_CALLEE(void, w2c_l6RestoreRect, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(int16_t, w2c_l6BvAdvisorSim, (int16_t a, int16_t b));  /* 67cc:2065 advisor_simulate_wins */
W2C_CALLEE(int16_t, w2c_l6HdBattle, (uint32_t a));  /* 6a89:0d1a heroBattleItems */
W2C_CALLEE(int16_t, w2c_l6HdCommand, (uint32_t a));  /* 6a89:0d71 heroCommandItems */
W2C_CALLEE(void, w2c_l6HeroDraw, (void));  /* 6c1b:00f9 auto_ui_army_info_labels */
W2C_CALLEE(void, w2c_l6HeroLooks, (void));  /* 6c1b:0620 the hero dialog's buttons */
W2C_CALLEE(void, w2c_l6HeroItemRows, (void));  /* 6c1b:0724 auto_ui_army_info_labels_2 */
W2C_CALLEE(int16_t, w2c_l6HdCountCarried, (uint32_t a));  /* 6c1b:0c27 countHeroCarriedItems */
W2C_CALLEE(int16_t, w2c_l6HdCountGround, (uint32_t a));  /* 6c1b:0cad countTileGroundItems */
W2C_CALLEE(void, w2c_l6HeroMarkers, (void));  /* 6c1b:10ac the heroes on the strategic map */
/* 7087:028b ui_vector_set_destination: map x, map y, button */
W2C_CALLEE(void, w2c_l6BvSetDest, (int16_t a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_l6CoSetDest, (int16_t a, int16_t b, int16_t c));  /* 7087:028b ui_vector_set_destination */
/* 7087:0410 cities_vectoring_to: up to four */
W2C_CALLEE(void, w2c_l6CdVectoringTo, (int16_t a, uint64_t *b, int16_t *c));
/* 7087:0410 cities_vectoring_to: up to four cities and their count */
W2C_CALLEE(void, w2c_l6VectoringTo, (int16_t a, uint64_t *b, int16_t *c));
W2C_CALLEE(void, w2c_l6CdVectorHelp, (int16_t a));  /* 7087:0638 ui_vector_help */
W2C_CALLEE(void, w2c_l6CoMapClick, (int16_t a, int16_t b, int16_t c));  /* 7087:072e ui_vector_map_click */
W2C_CALLEE(int16_t, w2c_l6BvDefence, (int16_t a));  /* 7087:0930 city_compute_defence */
W2C_CALLEE(void, w2c_l6BuyDraw, (int16_t a));  /* 7087:09da auto_ui_build_production */
W2C_CALLEE(void, w2c_l6BuyLooks, (void));  /* 7087:0dae the buy-production buttons */
W2C_CALLEE(void, w2c_l6SortProduction, (int16_t a));  /* 7087:1544 sort_city_production */
/* 7204:0000 city_dialog_show: mode, map x, map y */
W2C_CALLEE(void, w2c_l6CityDialog, (int16_t a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_l6CityLooks, (void));  /* 7204:03a9 city_dialog_buttons */
W2C_CALLEE(void, w2c_l6CityInfo, (int16_t a));  /* 7204:06de auto_ui_city_info */
W2C_CALLEE(void, w2c_l6CityMap, (void));  /* 7204:1a9b city_dialog_draw_map */
/* 7204:1f06 w2c_drawFramedCityPicture: picture, number, its three lines */
W2C_CALLEE(void, w2c_l6CdCityLines, (int16_t a, int16_t b, uint8_t *c, uint8_t *d, uint8_t *e));
/* 740d:032a ui_army_type_info: type, three stats, cost and where the mouse is */
W2C_CALLEE(void, w2c_l6BvArmyInfo, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, uint32_t f));
/* 740d:032a ui_army_type_info */
W2C_CALLEE(void, w2c_l6CoArmyInfo, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
/* 740d:0626 ui_army_info */
W2C_CALLEE(void, w2c_l6HdArmyInfo, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g,
    int16_t h));
W2C_CALLEE(void, w2c_l6CoPopup, (uint32_t a, uint32_t b));  /* 740d:10e1 shows the pop-up with two texts */
W2C_CALLEE(void, w2c_l6HdInfoText, (uint32_t a, uint32_t b));  /* 740d:10e1 its two lines */
W2C_CALLEE(void, w2c_l6CoHint, (int16_t a, int16_t b, int16_t c));  /* 740d:1201 places the pop-up beside the mouse */
W2C_CALLEE(void, w2c_l6HdInfoBox, (int16_t a, int16_t b, int16_t c));  /* 740d:1201 opens the small information box */
W2C_CALLEE(void, w2c_l6HdTakeItem, (uint32_t a, int16_t b));  /* 7563:08c7 takeHeroItem: army, item */
W2C_CALLEE(void, w2c_l6HdDropItem, (uint32_t a, int16_t b));  /* 7563:0943 dropHeroItem: army, item */
W2C_CALLEE(int16_t, w2c_l6CdFlagAt, (int16_t a, int16_t *b, int16_t *c));  /* 7563:0b47 standard_planted_at */
/* 78a8:06ae font and its three colours */
W2C_CALLEE(void, w2c_l6Font, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 796c:03d9 listHeroInventory into the picker */
W2C_CALLEE(void, w2c_l6HdInventory, (int16_t a, int16_t b, int16_t c, uint32_t d));
W2C_CALLEE(void, w2c_l6CoFatal, (const uint8_t *a));  /* 79de:0000 fatal error message */
W2C_CALLEE(void, w2c_l6UseScreen, (int16_t a));  /* 79fa:056a uiUseScreen */
/* 7b4c:0000 openTextPromptBox */
W2C_CALLEE(void, w2c_l6TextPrompt, (uint32_t a, uint32_t b, uint32_t c, const uint8_t *d, uint32_t e, uint32_t f,
    int16_t g, int16_t h, int16_t i));
W2C_CALLEE(void, w2c_l6BvSoundWar, (void));  /* 7dda:0206 sound_war */
W2C_CALLEE(void, w2c_l6TextAt, (int16_t a, int16_t b, uint32_t c));  /* 7ecb:00bf */
/* 7ecb:00bf textAt with the caller's text */
W2C_CALLEE(void, w2c_l6TextAtOwn, (int16_t a, int16_t b, const uint8_t *c));
W2C_CALLEE(void, w2c_l6TextCentred, (int16_t a, int16_t b, uint32_t c));  /* 7ecb:00d6 */
W2C_CALLEE(void, w2c_l6TextCentredOwn, (int16_t a, int16_t b, const uint8_t *c));  /* 7ecb:00d6 */
W2C_CALLEE(void, w2c_l6TextRight, (int16_t a, int16_t b, uint32_t c));  /* 7ecb:0103 */
W2C_CALLEE(uint32_t, w2c_l6Text, (int16_t a, int16_t b));  /* 7ecb:04f0 getString */
W2C_CALLEE(uint32_t, w2c_l6FileText, (int16_t a, int16_t b));  /* 7ecb:0505 getFileString */
W2C_CALLEE(uint32_t, w2c_l6CoErrText, (int16_t a, int16_t b));  /* 7ecb:051a getErrorString */
W2C_CALLEE(void, w2c_l6RunGame, (int16_t a, int16_t b));  /* 8065:0000 game_screen_start */
W2C_CALLEE(void, w2c_l6RedrawGame, (int16_t a, int16_t b, int16_t c));  /* 8065:011f redrawGameScreenAfterDialog */
W2C_CALLEE(void, w2c_l6FlashBanner, (const uint8_t *a, int16_t b));  /* 8065:11d1 flashPanelStatusBanner */
W2C_CALLEE(void, w2c_l6HelpPages, (uint32_t a));  /* 8065:168d showPagedHelpDocument */
W2C_CALLEE(void, w2c_l6RecalcIncome, (void));  /* 828e:0372 compute_income */
W2C_CALLEE(int16_t, w2c_l6CdCityAt, (int16_t a, int16_t b));  /* 828e:044a city_at: the city on a tile, or -1 */
W2C_CALLEE(int16_t, w2c_l6HdCityAt, (int16_t a, int16_t b));  /* 828e:044a getCityAt */
W2C_CALLEE(int16_t, w2c_l6CoNearestCity, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 828e:04fa nearest_city */
/* 828e:04fa getNearestCityAt */
W2C_CALLEE(int16_t, w2c_l6HdNearestCity, (int16_t a, int16_t b, int16_t c, int16_t d));
/* 828e:0651 nearest_vector_target: the city nearest a map place */
W2C_CALLEE(int16_t, w2c_l6BvNearest, (int16_t a, int16_t b));
/* 828e:06fd the site nearest to a map place */
W2C_CALLEE(int16_t, w2c_l6CoNearestSite, (int16_t a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_l6DrawMap, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 834b:0000 drawStrategicMap */
W2C_CALLEE(void, w2c_l6ShowMap, (int16_t a, int16_t b));  /* 834b:04d3 presentStrategicPlanePlanar */
W2C_CALLEE(void, w2c_l6CityOwners, (int16_t a, int16_t b, int16_t c));  /* 834b:05e4 drawStrategicCityOwnersOverlay */
W2C_CALLEE(void, w2c_l6VectorLines, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 834b:08df draw_vector_map */
/* 834b:0ed7 draws one city on the strategic map */
W2C_CALLEE(void, w2c_l6CityOnMap, (int16_t a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_l6MapCities, (int16_t a, int16_t b, int16_t c));  /* 834b:1817 drawAllCitiesVectorMap */
/* 834b:1f5f blitStrategicFigurePlanar: x, y, highlighted */
W2C_CALLEE(void, w2c_l6HdFigure, (int16_t a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_l6BvPlane, (void));  /* 8611:0053 selects the map plane */
/* 8611:0860 draws one map tile: tile, screen, x, y */
W2C_CALLEE(void, w2c_l6CdTile, (int16_t a, uint32_t b, int16_t c, int16_t d));
/* 8611:08be drawArmySpriteWithSideColor */
W2C_CALLEE(void, w2c_l6ArmySprite, (int16_t a, int16_t b, uint32_t c, int16_t d, int16_t e, int16_t f, int16_t g,
    int16_t h, int16_t i, int16_t j, int16_t k, int16_t l));
/* 8611:0bf7 blitSideShieldPlanar */
W2C_CALLEE(void, w2c_l6Shield, (int16_t a, int16_t b, uint32_t c, int16_t d, int16_t e));
W2C_CALLEE(int16_t, w2c_l6CoVisible, (int16_t a, int16_t b, int16_t c));  /* 8611:15ff whether a map place is shown */
W2C_CALLEE(void, w2c_l6BvPlaneEnd, (void));  /* 8611:1927 shows the map plane */
W2C_CALLEE(void, w2c_l6BvView, (int16_t a, int16_t b));  /* 8961:0227 scrolls the map view */

/* Words and far values in the original's byte layout. */
static inline int16_t l6_word(const uint8_t *p, int offset)
{
    return (int16_t)(p[offset] | p[offset + 1] << 8);
}

static inline void l6_put(uint8_t *p, int offset, int value)
{
    p[offset] = (uint8_t)value;
    p[offset + 1] = (uint8_t)(value >> 8);
}

static inline uint32_t l6_long(const uint8_t *p, int offset)
{
    return (uint16_t)l6_word(p, offset) | (uint32_t)(uint16_t)l6_word(p, offset + 2) << 16;
}

/* Far values of the data segment (4125) and the scenario segment (3c04), as the original passes them on. */
#define L6_DS(offset) (0x31250000u | (uint16_t)(offset))
#define L6_SCENARIO(offset) (0x2c040000u | (uint16_t)(offset))

#endif
