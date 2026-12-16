#ifndef WARLORDS2_CLASSIC_LANE8_D_CALLS_H
#define WARLORDS2_CLASSIC_LANE8_D_CALLS_H

#include "block_hooks.h"

/* The original routines Lane 8 batch d calls (WARLORD2.EXE 1.02). */

W2C_CALLEE(void, w2c_l8dPrintf, (uint32_t a));  /* 1000:43ac printf */
/* 170b:006d read (the help count and records) */
W2C_CALLEE(void, w2c_l8dReadHelp, (int16_t a, uint8_t *b, uint16_t nb));
/* 1726:0009 the game screen's mouse press (handleGameMousePress) */
W2C_CALLEE(int16_t, w2c_l8dGamePress, (int16_t a));
W2C_CALLEE(void, w2c_l8dMapTick, (void));  /* 177b:011f tickMapAnimations */
W2C_CALLEE(int16_t, w2c_l8dDispatchKey, (int16_t a, int16_t b));  /* 17be:0064 dispatchUiKey */
W2C_CALLEE(void, w2c_l8dMousePress, (const uint8_t *a));  /* 18a9:012c handleUiMousePress */
W2C_CALLEE(void, w2c_l8dRelease, (const uint8_t *a));  /* 18a9:0189 uiRelease */
W2C_CALLEE(void, w2c_l8dSetIdle, (uint32_t a));  /* 18a9:01e7 setUiIdleCallback */
W2C_CALLEE(void, w2c_l8dStartLoop, (void));  /* 18a9:01f9 startLoop */
W2C_CALLEE(void, w2c_l8dRedrawBar, (void));  /* 18a9:025f redrawMenuBarLocked */
W2C_CALLEE(void, w2c_l8dTrackHeld, (void));  /* 18a9:02f1 uiTrackHeld */
W2C_CALLEE(void, w2c_l8dGetEvent, (uint32_t a, uint8_t *b));  /* 21b5:0003 waits for the next event */
W2C_CALLEE(void, w2c_l8dMenuIdle, (void));  /* 2372:11fd menuIdle */
W2C_CALLEE(void, w2c_l8dIdleRoutine, (void));  /* 2372:13e9 the caller's idle routine, ds:0x4c38 */
W2C_CALLEE(void, w2c_l8dPollInput, (void));  /* 251d:008a */
W2C_CALLEE(void, w2c_l8dSoundPoll, (void));  /* 255e:02ab sound_poll */
W2C_CALLEE(void, w2c_l8dCloseDiplomacyReportDialog, (void));  /* 484e:030d */
W2C_CALLEE(void, w2c_l8dSwitchReportToDiplomacyOffers, (void));  /* 484e:0324 */
W2C_CALLEE(void, w2c_l8dCloseDiplomacyOffersDialog, (void));  /* 484e:0a31 */
W2C_CALLEE(void, w2c_l8dSwitchOffersToDiplomacyReport, (void));  /* 484e:0a48 */
W2C_CALLEE(void, w2c_l8dSetSideDiplomacyOffer, (int16_t a, int16_t b));  /* 484e:0a69 */
W2C_CALLEE(void, w2c_l8dAcceptTempleQuest, (void));  /* 4976:011b */
W2C_CALLEE(void, w2c_l8dAcceptTempleBlessing, (void));  /* 4976:0132 */
W2C_CALLEE(void, w2c_l8dCloseShowQuestDialog, (void));  /* 4976:0d65 */
W2C_CALLEE(void, w2c_l8dCloseQuestRewardDialog, (void));  /* 4976:18a1 */
W2C_CALLEE(void, w2c_l8dEditSignpostLine1, (void));  /* 540d:03dd */
W2C_CALLEE(void, w2c_l8dEditSignpostLine2, (void));  /* 540d:0432 */
W2C_CALLEE(void, w2c_l8dSaveCurrentSignpostsFile, (void));  /* 540d:0486 */
W2C_CALLEE(void, w2c_l8dCloseUserButtonsDialog, (void));  /* 545c:0032 */
W2C_CALLEE(void, w2c_l8dAssignUserButtonCommand, (int16_t a));  /* 545c:0053 */
W2C_CALLEE(void, w2c_l8dInvokeUserButton, (int16_t a));  /* 545c:0072 */
W2C_CALLEE(void, w2c_l8dSelectUserButtonSlot, (int16_t a));  /* 545c:00e9 */
W2C_CALLEE(void, w2c_l8dUserTitle, (int16_t a));  /* 545c:03f8 getUserButtonHelpTitle */
W2C_CALLEE(void, w2c_l8dControlHelp, (int16_t a, int16_t b, int16_t c));  /* 54bd:00df showGameControlHelp */
W2C_CALLEE(void, w2c_l8dRazeCity, (void));  /* 63fa:029f */
W2C_CALLEE(void, w2c_l8dSackCity, (void));  /* 63fa:035e */
W2C_CALLEE(void, w2c_l8dOccupyCapturedCity, (void));  /* 63fa:03fe */
W2C_CALLEE(void, w2c_l8dPillageCity, (void));  /* 63fa:046b */
W2C_CALLEE(void, w2c_l8dConfirmRazeOwnedCity, (void));  /* 649c:0000 */
W2C_CALLEE(void, w2c_l8dCloseInGameSidesDialog, (void));  /* 64d2:0034 */
W2C_CALLEE(void, w2c_l8dCycleInGameSideControl, (int16_t a));  /* 64d2:04cc */
W2C_CALLEE(void, w2c_l8dToggleInGameSideEnhanced, (int16_t a));  /* 64d2:0508 */
W2C_CALLEE(void, w2c_l8dToggleInGameSideObserve, (int16_t a));  /* 64d2:053f */
W2C_CALLEE(void, w2c_l8dToggleAndSaveSoundOptions, (int16_t a));  /* 64d2:0576 */
W2C_CALLEE(void, w2c_l8dGrantSageGold, (void));  /* 6536:0b1a */
W2C_CALLEE(void, w2c_l8dCloseSageAndRefreshMap, (void));  /* 6536:0bcf */
W2C_CALLEE(void, w2c_l8dOpenSageSiteListPicker, (void));  /* 6536:0bf5 */
W2C_CALLEE(void, w2c_l8dPromptSageMapRevealClick, (void));  /* 6536:0c50 */
W2C_CALLEE(void, w2c_l8dFinishRuinSearchAndReselect, (void));  /* 6536:186e */
W2C_CALLEE(void, w2c_l8dCloseSiteDialogAndSelectTile, (void));  /* 6536:1964 */
W2C_CALLEE(void, w2c_l8dCloseItemsReportDialog, (void));  /* 66d4:0f2d */
W2C_CALLEE(void, w2c_l8dShowItemsReportHelp, (void));  /* 66d4:0f4e */
W2C_CALLEE(void, w2c_l8dCloseMilitaryAdvisorDialog, (void));  /* 67cc:2050 */
W2C_CALLEE(void, w2c_l8dCancelFightingOrderDialog, (void));  /* 6a89:10fa */
W2C_CALLEE(void, w2c_l8dApplyFightingOrderDialog, (void));  /* 6a89:111c */
W2C_CALLEE(void, w2c_l8dResetDefaultFightingOrder, (void));  /* 6a89:116a */
W2C_CALLEE(void, w2c_l8dMoveFightingOrderSlotEarlier, (void));  /* 6a89:11af */
W2C_CALLEE(void, w2c_l8dMoveFightingOrderSlotLater, (void));  /* 6a89:1294 */
W2C_CALLEE(void, w2c_l8dSelectOrSwapFightingOrderSlot, (int16_t a));  /* 6a89:1379 */
W2C_CALLEE(void, w2c_l8dOrderSlot, (int16_t a, int16_t b, int16_t c));  /* 6a89:1475 inspectFightingOrderSlotArmy */
W2C_CALLEE(void, w2c_l8dCloseHeroInspectDialog, (void));  /* 6c1b:0b2d */
W2C_CALLEE(void, w2c_l8dSelectNextHeroInDialog, (void));  /* 6c1b:0b5b */
W2C_CALLEE(void, w2c_l8dSelectPrevHeroInDialog, (void));  /* 6c1b:0b8a */
W2C_CALLEE(void, w2c_l8dScrollHeroItemsUp, (void));  /* 6c1b:0bbd */
W2C_CALLEE(void, w2c_l8dScrollHeroItemsDown, (void));  /* 6c1b:0bf1 */
W2C_CALLEE(void, w2c_l8dDropSelectedHeroItem, (void));  /* 6c1b:0d1e */
W2C_CALLEE(void, w2c_l8dTakeSelectedGroundItem, (void));  /* 6c1b:0e70 */
W2C_CALLEE(void, w2c_l8dSwitchHeroItemsToCarriedMode, (void));  /* 6c1b:0fc2 */
W2C_CALLEE(void, w2c_l8dSwitchHeroItemsToPickupMode, (void));  /* 6c1b:1037 */
W2C_CALLEE(void, w2c_l8dSwitchHistoryTab, (int16_t a));  /* 6d51:08e2 */
W2C_CALLEE(void, w2c_l8dInspectHistoryTurnAtCursor, (int16_t a));  /* 6d51:0908 */
W2C_CALLEE(void, w2c_l8dCloseHistoryDialog, (void));  /* 6d51:09cf */
W2C_CALLEE(void, w2c_l8dSelectTriumphsSide, (int16_t a));  /* 6d51:0d33 */
W2C_CALLEE(void, w2c_l8dCloseTriumphsDialog, (void));  /* 6d51:0d49 */
W2C_CALLEE(void, w2c_l8dSwitchReportsTab, (int16_t a));  /* 6ef3:02d7 */
W2C_CALLEE(void, w2c_l8dCloseReportsDialog, (void));  /* 6ef3:02e4 */
W2C_CALLEE(void, w2c_l8dScrollHeroRankingsLineUp, (void));  /* 6f8c:0abd */
W2C_CALLEE(void, w2c_l8dScrollHeroRankingsLineDown, (void));  /* 6f8c:0af5 */
W2C_CALLEE(void, w2c_l8dScrollHeroRankingsPageUp, (void));  /* 6f8c:0b29 */
W2C_CALLEE(void, w2c_l8dScrollHeroRankingsPageDown, (void));  /* 6f8c:0b91 */
W2C_CALLEE(void, w2c_l8dSelectCityProductionSlot, (int16_t a));  /* 7087:00c8 */
W2C_CALLEE(void, w2c_l8dStopCityProduction, (void));  /* 7087:0185 */
W2C_CALLEE(void, w2c_l8dHandleVectorModeButton, (int16_t a));  /* 7087:050e */
W2C_CALLEE(void, w2c_l8dOpenBuyProductionDialog, (void));  /* 7087:0978 */
W2C_CALLEE(void, w2c_l8dCloseBuyProductionDialog, (void));  /* 7087:0eca */
W2C_CALLEE(void, w2c_l8dPurchaseCityProductionType, (int16_t a));  /* 7087:0ee3 */
W2C_CALLEE(void, w2c_l8dSelectBuyProductionSlot, (int16_t a));  /* 7087:1112 */
W2C_CALLEE(void, w2c_l8dBuyable, (int16_t a, int16_t b));  /* 7087:11f4 getBuyableArmyTypesForCity */
W2C_CALLEE(void, w2c_l8dCloseCityDialog, (void));  /* 7204:02e1 */
W2C_CALLEE(void, w2c_l8dSwitchCityDialogToInfoMode, (void));  /* 7204:033b */
W2C_CALLEE(void, w2c_l8dSwitchCityDialogToProdMode, (void));  /* 7204:0367 */
W2C_CALLEE(void, w2c_l8dSwitchCityDialogToVectorMode, (void));  /* 7204:037d */
W2C_CALLEE(void, w2c_l8dSwitchCityDialogToBuildMode, (void));  /* 7204:0393 */
W2C_CALLEE(void, w2c_l8dPromptRenameCity, (void));  /* 7204:2013 */
/* 740d:032a drawArmyTypePopupBody */
W2C_CALLEE(void, w2c_l8dTypePopup, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
W2C_CALLEE(void, w2c_l8dPopupLines, (const uint8_t *a, const uint8_t *b));  /* 740d:1158 drawTwoLineCenteredPopup */
/* 740d:1158 drawTwoLineCenteredPopup of two far texts */
W2C_CALLEE(void, w2c_l8dPopupLinesAt, (uint32_t a, uint32_t b));
W2C_CALLEE(void, w2c_l8dOpenPopup, (int16_t a, int16_t b, int16_t c));  /* 740d:1201 openFloatingPopupBox */
W2C_CALLEE(void, w2c_l8dAcceptHeroOffer, (void));  /* 7563:127e */
W2C_CALLEE(void, w2c_l8dRejectHeroOffer, (void));  /* 7563:12af */
W2C_CALLEE(void, w2c_l8dEditOfferedHeroName, (void));  /* 7563:12ce */
W2C_CALLEE(void, w2c_l8dDrawHeroOfferDialog, (int16_t a));  /* 7563:12f9 */
W2C_CALLEE(void, w2c_l8dCloseHeroPromotionDialog, (void));  /* 7563:1a7a */
W2C_CALLEE(void, w2c_l8dExecuteResignSideOption, (int16_t a));  /* 7721:1608 */
W2C_CALLEE(void, w2c_l8dCancelResignSideDialog, (void));  /* 7721:1832 */
W2C_CALLEE(void, w2c_l8dListPickerRow, (int16_t a));  /* 796c:018b */
W2C_CALLEE(void, w2c_l8dConfirmListPickerSelection, (void));  /* 796c:01ab */
W2C_CALLEE(void, w2c_l8dCancelListPickerSelection, (void));  /* 796c:01d4 */
W2C_CALLEE(void, w2c_l8dListPickerLineBack, (void));  /* 796c:01f5 */
W2C_CALLEE(void, w2c_l8dListPickerLineForward, (void));  /* 796c:023e */
W2C_CALLEE(void, w2c_l8dListPickerPageBack, (void));  /* 796c:0286 */
W2C_CALLEE(void, w2c_l8dListPickerPageForward, (void));  /* 796c:02be */
W2C_CALLEE(void, w2c_l8dCompleteMessageBoxChoice, (int16_t a));  /* 7b4c:0312 */
W2C_CALLEE(void, w2c_l8dActivateTextPromptField, (void));  /* 7b4c:037c */
W2C_CALLEE(void, w2c_l8dCycleSetupSideDifficulty, (int16_t a));  /* 7bab:0a4e */
W2C_CALLEE(void, w2c_l8dOpenSetupEditOptions, (void));  /* 7bab:0cf4 */
W2C_CALLEE(void, w2c_l8dCancelSetupToStartScreen, (void));  /* 7bab:0edb */
W2C_CALLEE(void, w2c_l8dUpdateGreatestWarlordOption, (int16_t a));  /* 7bab:0ee8 */
W2C_CALLEE(void, w2c_l8dApplyOptionsPresetSilent, (int16_t a));  /* 7bab:1273 */
W2C_CALLEE(void, w2c_l8dToggleGameOptionButton, (int16_t a));  /* 7bab:1650 */
W2C_CALLEE(void, w2c_l8dSelectGameOptionsPreset, (int16_t a));  /* 7bab:1694 */
W2C_CALLEE(void, w2c_l8dCloseGameOptionsDialog, (void));  /* 7bab:16c6 */
W2C_CALLEE(void, w2c_l8dRunSetupSide, (int16_t a));  /* 7bab:16ea */
W2C_CALLEE(void, w2c_l8dPickSetupSideCharacter, (int16_t a));  /* 7bab:1e8a */
W2C_CALLEE(void, w2c_l8dScrollSetupSideCharacters, (int16_t a));  /* 7bab:1ed1 */
W2C_CALLEE(void, w2c_l8dPageSetupSideCharacters, (int16_t a));  /* 7bab:1f23 */
W2C_CALLEE(void, w2c_l8dPromptRenameSetupSide, (void));  /* 7bab:1f8a */
W2C_CALLEE(void, w2c_l8dApplySetupSideChanges, (void));  /* 7bab:1fd7 */
W2C_CALLEE(void, w2c_l8dCancelSetupSideDialog, (void));  /* 7bab:2024 */
W2C_CALLEE(void, w2c_l8dAssignRandomCharacters, (void));  /* 7bab:2051 */
W2C_CALLEE(void, w2c_l8dReloadSavedGameOptions, (void));  /* 7bab:2229 */
W2C_CALLEE(void, w2c_l8dAdjustRandomTerrainSlider, (int16_t a));  /* 7f77:0512 */
W2C_CALLEE(void, w2c_l8dDisableRandomTerrainFeature, (int16_t a));  /* 7f77:0571 */
W2C_CALLEE(void, w2c_l8dRunChooser, (void));  /* 7f77:058d */
W2C_CALLEE(void, w2c_l8dStartScreenLoadGameButton, (void));  /* 7f77:05e3 */
W2C_CALLEE(void, w2c_l8dStartScreenRandomMapButton, (void));  /* 7f77:05f5 */
W2C_CALLEE(void, w2c_l8dStartScreenContinueToSetup, (void));  /* 7f77:060f */
W2C_CALLEE(void, w2c_l8dCycleRandomMapClimate, (void));  /* 7f77:063a */
W2C_CALLEE(void, w2c_l8dToggleRandomMapPreview, (void));  /* 7f77:0661 */
W2C_CALLEE(void, w2c_l8dSelectChooserRow, (int16_t a));  /* 7f77:0b40 */
W2C_CALLEE(void, w2c_l8dConfirmChooserDialog, (void));  /* 7f77:0b7e */
W2C_CALLEE(void, w2c_l8dCancelChooserDialog, (void));  /* 7f77:0b90 */
W2C_CALLEE(void, w2c_l8dScrollChooserLineUp, (void));  /* 7f77:0ba0 */
W2C_CALLEE(void, w2c_l8dScrollChooserLineDown, (void));  /* 7f77:0c11 */
W2C_CALLEE(void, w2c_l8dCommandNextArmyGroup, (void));  /* 8065:0ec9 */
W2C_CALLEE(void, w2c_l8dCommandSkipOrNextGroup, (void));  /* 8065:0ed7 */
W2C_CALLEE(void, w2c_l8dCommandDefendGroup, (void));  /* 8065:0ef4 */
W2C_CALLEE(void, w2c_l8dCommandCenterOnSelected, (void));  /* 8065:0f02 */
W2C_CALLEE(void, w2c_l8dCommandDeselectGroup, (void));  /* 8065:0f26 */
W2C_CALLEE(void, w2c_l8dCommandSearchOrUseSite, (void));  /* 8065:0f3f */
W2C_CALLEE(void, w2c_l8dCommandResumeStoredPath, (void));  /* 8065:0fe9 */
W2C_CALLEE(void, w2c_l8dShowMouseAndKeyboardHelp, (void));  /* 8065:104e */
W2C_CALLEE(void, w2c_l8dCountRemainingHumanAndAiSides, (void));  /* 8065:1e4e */
W2C_CALLEE(void, w2c_l8dOpenVictoryCelebrationDialog, (void));  /* 8065:1ecd */
W2C_CALLEE(void, w2c_l8dAcceptVictoryAndRevealWorld, (void));  /* 8065:2004 */
W2C_CALLEE(void, w2c_l8dRejectSurrenderAndContinue, (void));  /* 8065:2046 */
W2C_CALLEE(void, w2c_l8dSelectGroupPortrait, (int16_t a));  /* 89e0:0910 */
W2C_CALLEE(void, w2c_l8dToggleGroupArmy, (int16_t a));  /* 89e0:0963 */
W2C_CALLEE(void, w2c_l8dJoinTileGroups, (void));  /* 89e0:0a55 */
W2C_CALLEE(void, w2c_l8dSplitTileGroups, (void));  /* 89e0:0a99 */
W2C_CALLEE(void, w2c_l8dApplyStackGroupDialog, (void));  /* 89e0:14d3 */
W2C_CALLEE(void, w2c_l8dCancelStackGroupDialog, (void));  /* 89e0:14fd */
W2C_CALLEE(void, w2c_l8dToggleStackDialogArmy, (int16_t a));  /* 89e0:157d */
W2C_CALLEE(void, w2c_l8dSelectStackDialogSubgroup, (int16_t a));  /* 89e0:166f */
W2C_CALLEE(void, w2c_l8dGroupAllStackDialogArmies, (void));  /* 89e0:16c5 */
W2C_CALLEE(void, w2c_l8dUngroupAllStackDialogArmies, (void));  /* 89e0:1704 */
W2C_CALLEE(void, w2c_l8dStackSlot, (int16_t a, int16_t b, int16_t c));  /* 89e0:1747 inspectStackDialogSlotPopup */
W2C_CALLEE(void, w2c_l8dCloseStackBonusDialog, (void));  /* 89e0:1eaf */
W2C_CALLEE(void, w2c_l8dScrollStackBonusLineUp, (void));  /* 89e0:1ed3 */
W2C_CALLEE(void, w2c_l8dScrollStackBonusLineDown, (void));  /* 89e0:1ee9 */
W2C_CALLEE(void, w2c_l8dScrollStackBonusPageUp, (void));  /* 89e0:1eff */
W2C_CALLEE(void, w2c_l8dScrollStackBonusPageDown, (void));  /* 89e0:1f26 */

#endif
