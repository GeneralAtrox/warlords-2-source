#include "lane8_d_ui.h"
#include "lane8_d_calls.h"
#include "lane4_calls.h"
#include "pilot_aa2.h"

/* The selected group's tile: words at these places of what ds:0x5e62 points at. */
enum { SELECTED_X = 0x12, SELECTED_Y = 0x14 };

/* 17be:04d8 (War3/Mainscr.cpp:365 mainscrEvent): one routine for each button number 100..496 of
 * every screen and dialog; a number without one does nothing. Ids from 0x140 on are in
 * lane8_d_buttons_b.c. */
void w2c_dispatchButtonCallback(int16_t button, const uint8_t *selected)
{
    switch (button) {
    case 0x64:
        W2C_CALL(w2c_l8dRunChooser)();
        break;
    case 0x65:
        W2C_CALL(w2c_l8dStartScreenLoadGameButton)();
        break;
    case 0x66:
        W2C_CALL(w2c_l8dStartScreenRandomMapButton)();
        break;
    case 0x67:
        W2C_CALL(w2c_l8dStartScreenContinueToSetup)();
        break;
    case 0x68:
        W2C_CALL(w2c_l8dCycleRandomMapClimate)();
        break;
    case 0x69:
        W2C_CALL(w2c_l8dToggleRandomMapPreview)();
        break;
    case 0x6a: case 0x6b: case 0x6c: case 0x6d:
        W2C_CALL(w2c_l8dAdjustRandomTerrainSlider)(button - 0x6a);
        break;
    case 0x6e: case 0x6f: case 0x70: case 0x71:
        W2C_CALL(w2c_l8dDisableRandomTerrainFeature)(button - 0x6e);
        break;
    case 0x72: case 0x73: case 0x74: case 0x75: case 0x76:
        W2C_CALL(w2c_l8dListPickerRow)(button - 0x72);
        break;
    case 0x77:
        W2C_CALL(w2c_l8dListPickerPageBack)();
        break;
    case 0x78:
        W2C_CALL(w2c_l8dListPickerPageForward)();
        break;
    case 0x79:
        W2C_CALL(w2c_l8dListPickerLineBack)();
        break;
    case 0x7a:
        W2C_CALL(w2c_l8dListPickerLineForward)();
        break;
    case 0x7b:
        W2C_CALL(w2c_l8dConfirmListPickerSelection)();
        break;
    case 0x7c:
        W2C_CALL(w2c_l8dCancelListPickerSelection)();
        break;
    case 0x7d: case 0x7e: case 0x7f: case 0x80: case 0x81: case 0x82: case 0x83: case 0x84:
        W2C_CALL(w2c_l8dCycleSetupSideDifficulty)(button - 0x7d);
        break;
    case 0x85: case 0x86: case 0x87: case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c:
        W2C_CALL(w2c_l8dRunSetupSide)(button - 0x85);
        break;
    case 0x8d:
        W2C_CALL(w2c_l4ConfigureSides)();
        break;
    case 0x8e:
        W2C_CALL(w2c_l8dCancelSetupToStartScreen)();
        break;
    case 0x8f:
        W2C_CALL(w2c_l8dUpdateGreatestWarlordOption)(1);
        break;
    case 0x90:
        W2C_CALL(w2c_l8dUpdateGreatestWarlordOption)(0);
        break;
    case 0x91:
        W2C_CALL(w2c_l8dApplyOptionsPresetSilent)(0);
        break;
    case 0x92:
        W2C_CALL(w2c_l8dApplyOptionsPresetSilent)(1);
        break;
    case 0x93:
        W2C_CALL(w2c_l8dApplyOptionsPresetSilent)(2);
        break;
    case 0x94:
        W2C_CALL(w2c_l8dOpenSetupEditOptions)();
        break;
    case 0x95: case 0x96: case 0x97: case 0x98: case 0x99: case 0x9a: case 0x9b: case 0x9c:
        W2C_CALL(w2c_l8dRunSetupSide)(button - 0x95);
        break;
    case 0x9d:
        W2C_CALL(w2c_l8dReloadSavedGameOptions)();
        break;
    case 0x9e:
        W2C_CALL(w2c_l8dAssignRandomCharacters)();
        break;
    case 0x9f: case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4: case 0xa5: case 0xa6:
    case 0xa7: case 0xa8:
        W2C_CALL(w2c_l8dToggleGameOptionButton)(button - 0x9f);
        break;
    case 0xa9:
        W2C_CALL(w2c_l8dSelectGameOptionsPreset)(0);
        break;
    case 0xaa:
        W2C_CALL(w2c_l8dSelectGameOptionsPreset)(1);
        break;
    case 0xab:
        W2C_CALL(w2c_l8dSelectGameOptionsPreset)(2);
        break;
    case 0xac:
        W2C_CALL(w2c_l8dCloseGameOptionsDialog)();
        break;
    case 0xad:
        W2C_CALL(w2c_moveHumanSelectionBlocksaa2)(l4_word(selected, SELECTED_X), l4_word(selected, SELECTED_Y));
        break;
    case 0xae:
        W2C_CALL(w2c_l8dCommandNextArmyGroup)();
        break;
    case 0xaf:
        W2C_CALL(w2c_l8dCommandSkipOrNextGroup)();
        break;
    case 0xb0:
        W2C_CALL(w2c_l8dCommandDefendGroup)();
        break;
    case 0xb1:
        W2C_CALL(w2c_l8dCommandCenterOnSelected)();
        break;
    case 0xb2:
        W2C_CALL(w2c_l8dCommandDeselectGroup)();
        break;
    case 0xb3: case 0xb4: case 0xb5: case 0xb6:
        W2C_CALL(w2c_l8dInvokeUserButton)(button - 0xb3);
        break;
    case 0xb7: case 0xb8: case 0xb9:
        W2C_CALL(w2c_l4OpenOffers)();
        break;
    case 0xba:
        W2C_CALL(w2c_l8dCommandSearchOrUseSite)();
        break;
    case 0xbb:
        W2C_CALL(w2c_l8dCommandResumeStoredPath)();
        break;
    case 0xbc:
        W2C_CALL(w2c_l8dShowMouseAndKeyboardHelp)();
        break;
    case 0xbd:
        W2C_CALL(w2c_l8dCompleteMessageBoxChoice)(1);
        break;
    case 0xbe:
        W2C_CALL(w2c_l8dCompleteMessageBoxChoice)(0);
        break;
    case 0xbf:
        W2C_CALL(w2c_l8dActivateTextPromptField)();
        break;
    case 0xc0: case 0xc9:
        W2C_CALL(w2c_l8dCloseCityDialog)();
        break;
    case 0xc1:
        W2C_CALL(w2c_l8dSwitchCityDialogToInfoMode)();
        break;
    case 0xc2:
        W2C_CALL(w2c_l8dSwitchCityDialogToBuildMode)();
        break;
    case 0xc3:
        W2C_CALL(w2c_l8dSwitchCityDialogToProdMode)();
        break;
    case 0xc4:
        W2C_CALL(w2c_l8dSwitchCityDialogToVectorMode)();
        break;
    case 0xc5: case 0xc6: case 0xc7: case 0xc8:
        W2C_CALL(w2c_l8dSelectCityProductionSlot)(button - 0xc5);
        break;
    case 0xca:
        W2C_CALL(w2c_l8dStopCityProduction)();
        break;
    case 0xcb:
        W2C_CALL(w2c_l8dPromptRenameCity)();
        break;
    case 0xcc:
        W2C_CALL(w2c_l8dOpenBuyProductionDialog)();
        break;
    case 0xcd:
        W2C_CALL(w2c_l8dConfirmRazeOwnedCity)();
        break;
    case 0xce:
        W2C_CALL(w2c_l8dScrollHeroRankingsLineUp)();
        break;
    case 0xcf:
        W2C_CALL(w2c_l8dScrollHeroRankingsLineDown)();
        break;
    case 0xd0:
        W2C_CALL(w2c_l8dScrollHeroRankingsPageUp)();
        break;
    case 0xd1:
        W2C_CALL(w2c_l8dScrollHeroRankingsPageDown)();
        break;
    case 0xd2: case 0xd3: case 0xd4:
        W2C_CALL(w2c_l8dHandleVectorModeButton)(button - 0xd2);
        break;
    case 0xd6: case 0xd7: case 0xd8:
        W2C_CALL(w2c_l8dHandleVectorModeButton)(button - 0xd6);
        break;
    case 0xda: case 0xdb: case 0xdc: case 0xdd: case 0xde:
        W2C_CALL(w2c_l8dSwitchReportsTab)(button - 0xda);
        break;
    case 0xdf:
        W2C_CALL(w2c_l8dCloseReportsDialog)();
        break;
    case 0xe0: case 0xe1: case 0xe2: case 0xe3: case 0xe4: case 0xe5: case 0xe6: case 0xe7:
        W2C_CALL(w2c_l8dToggleGroupArmy)(button - 0xe0);
        break;
    case 0xe8: case 0xe9: case 0xea: case 0xeb: case 0xec: case 0xed: case 0xee: case 0xef:
        W2C_CALL(w2c_l8dSelectGroupPortrait)(button - 0xe8);
        break;
    case 0xf0:
        W2C_CALL(w2c_l8dJoinTileGroups)();
        break;
    case 0xf1:
        W2C_CALL(w2c_l8dSplitTileGroups)();
        break;
    case 0xf2:
        W2C_CALL(w2c_l8dCloseHeroInspectDialog)();
        break;
    case 0xf3:
        W2C_CALL(w2c_l8dSelectNextHeroInDialog)();
        break;
    case 0xf4:
        W2C_CALL(w2c_l8dSelectPrevHeroInDialog)();
        break;
    case 0xf5:
        W2C_CALL(w2c_l8dScrollHeroItemsUp)();
        break;
    case 0xf6:
        W2C_CALL(w2c_l8dScrollHeroItemsDown)();
        break;
    case 0xf7:
        W2C_CALL(w2c_l8dDropSelectedHeroItem)();
        break;
    case 0xf8:
        W2C_CALL(w2c_l8dTakeSelectedGroundItem)();
        break;
    case 0xf9:
        W2C_CALL(w2c_l8dSwitchHeroItemsToCarriedMode)();
        break;
    case 0xfa:
        W2C_CALL(w2c_l8dSwitchHeroItemsToPickupMode)();
        break;
    case 0xfb:
        W2C_CALL(w2c_l8dCloseInGameSidesDialog)();
        break;
    case 0xfc: case 0xfd: case 0xfe: case 0xff: case 0x100: case 0x101: case 0x102: case 0x103:
        W2C_CALL(w2c_l8dCycleInGameSideControl)(button - 0xfc);
        break;
    case 0x104: case 0x105: case 0x106: case 0x107: case 0x108: case 0x109: case 0x10a: case 0x10b:
        W2C_CALL(w2c_l8dToggleInGameSideEnhanced)(button - 0x104);
        break;
    case 0x10c: case 0x10d: case 0x10e: case 0x10f: case 0x110: case 0x111: case 0x112: case 0x113:
        W2C_CALL(w2c_l8dToggleInGameSideObserve)(button - 0x10c);
        break;
    case 0x114:
        W2C_CALL(w2c_l8dToggleAndSaveSoundOptions)(0);
        break;
    case 0x115:
        W2C_CALL(w2c_l8dToggleAndSaveSoundOptions)(1);
        break;
    case 0x116:
        W2C_CALL(w2c_l8dToggleAndSaveSoundOptions)(2);
        break;
    case 0x117:
        W2C_CALL(w2c_l8dOpenSageSiteListPicker)();
        break;
    case 0x118:
        W2C_CALL(w2c_l8dGrantSageGold)();
        break;
    case 0x119:
        W2C_CALL(w2c_l8dPromptSageMapRevealClick)();
        break;
    case 0x11a:
        W2C_CALL(w2c_l8dCloseSageAndRefreshMap)();
        break;
    case 0x11b:
        W2C_CALL(w2c_l8dPillageCity)();
        break;
    case 0x11c:
        W2C_CALL(w2c_l8dRazeCity)();
        break;
    case 0x11d:
        W2C_CALL(w2c_l8dOccupyCapturedCity)();
        break;
    case 0x11e:
        W2C_CALL(w2c_l8dSackCity)();
        break;
    case 0x11f:
        W2C_CALL(w2c_l8dAcceptHeroOffer)();
        break;
    case 0x120:
        W2C_CALL(w2c_l8dRejectHeroOffer)();
        break;
    case 0x121:
        W2C_CALL(w2c_l8dEditOfferedHeroName)();
        break;
    case 0x122:
        W2C_CALL(w2c_l8dDrawHeroOfferDialog)(0);
        break;
    case 0x123:
        W2C_CALL(w2c_l8dDrawHeroOfferDialog)(1);
        break;
    case 0x124:
        W2C_CALL(w2c_l8dCloseSiteDialogAndSelectTile)();
        break;
    case 0x125:
        W2C_CALL(w2c_l8dFinishRuinSearchAndReselect)();
        break;
    case 0x126:
        W2C_CALL(w2c_l8dCloseUserButtonsDialog)();
        break;
    case 0x127: case 0x128: case 0x129: case 0x12a: case 0x12b: case 0x12c: case 0x12d: case 0x12e:
    case 0x12f: case 0x130: case 0x131: case 0x132: case 0x133: case 0x134: case 0x135: case 0x136:
    case 0x137: case 0x138: case 0x139: case 0x13a: case 0x13b:
        W2C_CALL(w2c_l8dAssignUserButtonCommand)(button - 0x127);
        break;
    case 0x13c: case 0x13d: case 0x13e: case 0x13f:
        W2C_CALL(w2c_l8dSelectUserButtonSlot)(button - 0x13c);
        break;
    default:
        lane8_d_dispatchLaterButton(button);
        break;
    }
}
