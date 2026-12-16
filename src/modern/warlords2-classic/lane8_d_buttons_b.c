#include "lane8_d_ui.h"
#include "lane8_d_calls.h"
#include "lane4_calls.h"

/* The second half of 17be:04d8's button table. */
void lane8_d_dispatchLaterButton(int16_t button)
{
    switch (button) {
    case 0x140: case 0x141: case 0x142: case 0x143: case 0x144: case 0x145: case 0x146: case 0x147:
        W2C_CALL(w2c_l4ScrollView)(button - 0x140);
        break;
    case 0x148:
        W2C_CALL(w2c_l8dAcceptTempleBlessing)();
        break;
    case 0x149:
        W2C_CALL(w2c_l8dAcceptTempleQuest)();
        break;
    case 0x14a:
        W2C_CALL(w2c_l8dCloseShowQuestDialog)();
        break;
    case 0x14b:
        W2C_CALL(w2c_l8dCloseQuestRewardDialog)();
        break;
    case 0x14c:
        W2C_CALL(w2c_l8dApplyStackGroupDialog)();
        break;
    case 0x14d:
        W2C_CALL(w2c_l8dCancelStackGroupDialog)();
        break;
    case 0x14e:
        W2C_CALL(w2c_l8dGroupAllStackDialogArmies)();
        break;
    case 0x14f:
        W2C_CALL(w2c_l8dUngroupAllStackDialogArmies)();
        break;
    case 0x150: case 0x151: case 0x152: case 0x153: case 0x154: case 0x155: case 0x156: case 0x157:
        W2C_CALL(w2c_l8dToggleStackDialogArmy)(button - 0x150);
        break;
    case 0x158: case 0x159: case 0x15a: case 0x15b: case 0x15c: case 0x15d: case 0x15e: case 0x15f:
        W2C_CALL(w2c_l8dSelectStackDialogSubgroup)(button - 0x158);
        break;
    case 0x160: case 0x161: case 0x162: case 0x163:
        W2C_CALL(w2c_l8dSwitchHistoryTab)(button - 0x160);
        break;
    case 0x164:
        W2C_CALL(w2c_l8dCloseHistoryDialog)();
        break;
    case 0x165:
        W2C_CALL(w2c_l8dInspectHistoryTurnAtCursor)(-1);
        break;
    case 0x166:
        W2C_CALL(w2c_l8dInspectHistoryTurnAtCursor)(1);
        break;
    case 0x167:
        W2C_CALL(w2c_l8dCloseTriumphsDialog)();
        break;
    case 0x168: case 0x169: case 0x16a: case 0x16b: case 0x16c: case 0x16d: case 0x16e: case 0x16f:
        W2C_CALL(w2c_l8dSelectTriumphsSide)(button - 0x168);
        break;
    case 0x170:
        W2C_CALL(w2c_l8dCloseDiplomacyReportDialog)();
        break;
    case 0x171:
        W2C_CALL(w2c_l8dSwitchReportToDiplomacyOffers)();
        break;
    case 0x172:
        W2C_CALL(w2c_l8dCloseDiplomacyOffersDialog)();
        break;
    case 0x173:
        W2C_CALL(w2c_l8dSwitchOffersToDiplomacyReport)();
        break;
    case 0x174: case 0x175: case 0x176: case 0x177: case 0x178: case 0x179: case 0x17a: case 0x17b:
        W2C_CALL(w2c_l8dSetSideDiplomacyOffer)(0, button - 0x174);
        break;
    case 0x17c: case 0x17d: case 0x17e: case 0x17f: case 0x180: case 0x181: case 0x182: case 0x183:
        W2C_CALL(w2c_l8dSetSideDiplomacyOffer)(1, button - 0x17c);
        break;
    case 0x184: case 0x185: case 0x186: case 0x187: case 0x188: case 0x189: case 0x18a: case 0x18b:
        W2C_CALL(w2c_l8dSetSideDiplomacyOffer)(2, button - 0x184);
        break;
    case 0x18c:
        W2C_CALL(w2c_l8dCloseBuyProductionDialog)();
        break;
    case 0x18d: case 0x18e: case 0x18f: case 0x190:
        W2C_CALL(w2c_l8dSelectBuyProductionSlot)(button - 0x18d);
        break;
    case 0x191: case 0x192: case 0x193: case 0x194: case 0x195: case 0x196: case 0x197: case 0x198:
    case 0x199: case 0x19a: case 0x19b: case 0x19c: case 0x19d: case 0x19e: case 0x19f: case 0x1a0:
    case 0x1a1: case 0x1a2: case 0x1a3:
        W2C_CALL(w2c_l8dPurchaseCityProductionType)(button - 0x191);
        break;
    case 0x1a5:
        W2C_CALL(w2c_l8dSaveCurrentSignpostsFile)();
        break;
    case 0x1a6:
        W2C_CALL(w2c_l8dEditSignpostLine1)();
        break;
    case 0x1a7:
        W2C_CALL(w2c_l8dEditSignpostLine2)();
        break;
    case 0x1a8:
        W2C_CALL(w2c_l8dCloseMilitaryAdvisorDialog)();
        break;
    case 0x1a9:
        W2C_CALL(w2c_l8dCancelFightingOrderDialog)();
        break;
    case 0x1aa:
        W2C_CALL(w2c_l8dApplyFightingOrderDialog)();
        break;
    case 0x1ab:
        W2C_CALL(w2c_l8dResetDefaultFightingOrder)();
        break;
    case 0x1ac:
        W2C_CALL(w2c_l8dMoveFightingOrderSlotEarlier)();
        break;
    case 0x1ad:
        W2C_CALL(w2c_l8dMoveFightingOrderSlotLater)();
        break;
    case 0x1ae: case 0x1af: case 0x1b0: case 0x1b1: case 0x1b2: case 0x1b3: case 0x1b4: case 0x1b5:
    case 0x1b6: case 0x1b7: case 0x1b8: case 0x1b9: case 0x1ba: case 0x1bb: case 0x1bc: case 0x1bd:
    case 0x1be: case 0x1bf: case 0x1c0: case 0x1c1: case 0x1c2: case 0x1c3: case 0x1c4: case 0x1c5:
    case 0x1c6: case 0x1c7: case 0x1c8:
        W2C_CALL(w2c_l8dSelectOrSwapFightingOrderSlot)(button - 0x1ae);
        break;
    case 0x1c9:
        W2C_CALL(w2c_l8dCancelSetupSideDialog)();
        break;
    case 0x1ca:
        W2C_CALL(w2c_l8dApplySetupSideChanges)();
        break;
    case 0x1cb:
        W2C_CALL(w2c_l8dPromptRenameSetupSide)();
        break;
    case 0x1cc:
        W2C_CALL(w2c_l8dScrollSetupSideCharacters)(-1);
        break;
    case 0x1cd:
        W2C_CALL(w2c_l8dScrollSetupSideCharacters)(1);
        break;
    case 0x1ce:
        W2C_CALL(w2c_l8dPageSetupSideCharacters)(-1);
        break;
    case 0x1cf:
        W2C_CALL(w2c_l8dPageSetupSideCharacters)(1);
        break;
    case 0x1d0: case 0x1d1: case 0x1d2: case 0x1d3: case 0x1d4:
        W2C_CALL(w2c_l8dPickSetupSideCharacter)(button - 0x1d0);
        break;
    case 0x1d5:
        W2C_CALL(w2c_l8dCloseHeroPromotionDialog)();
        break;
    case 0x1d6:
        W2C_CALL(w2c_l8dScrollChooserLineUp)();
        break;
    case 0x1d7:
        W2C_CALL(w2c_l8dScrollChooserLineDown)();
        break;
    case 0x1d8:
        W2C_CALL(w2c_l8dScrollChooserLineUp)();
        break;
    case 0x1d9:
        W2C_CALL(w2c_l8dScrollChooserLineDown)();
        break;
    case 0x1da:
        W2C_CALL(w2c_l8dConfirmChooserDialog)();
        break;
    case 0x1db:
        W2C_CALL(w2c_l8dCancelChooserDialog)();
        break;
    case 0x1dc: case 0x1dd: case 0x1de: case 0x1df: case 0x1e0: case 0x1e1: case 0x1e2:
        W2C_CALL(w2c_l8dSelectChooserRow)(button - 0x1dc);
        break;
    case 0x1e3:
        W2C_CALL(w2c_l8dAcceptVictoryAndRevealWorld)();
        break;
    case 0x1e4:
        W2C_CALL(w2c_l8dRejectSurrenderAndContinue)();
        break;
    case 0x1e5:
        W2C_CALL(w2c_l8dCountRemainingHumanAndAiSides)();
        break;
    case 0x1e6:
        W2C_CALL(w2c_l8dOpenVictoryCelebrationDialog)();
        break;
    case 0x1e7:
        W2C_CALL(w2c_l8dExecuteResignSideOption)(0);
        break;
    case 0x1e8:
        W2C_CALL(w2c_l8dExecuteResignSideOption)(1);
        break;
    case 0x1e9:
        W2C_CALL(w2c_l8dCancelResignSideDialog)();
        break;
    case 0x1ea:
        W2C_CALL(w2c_l8dCloseStackBonusDialog)();
        break;
    case 0x1eb:
        W2C_CALL(w2c_l8dScrollStackBonusLineUp)();
        break;
    case 0x1ec:
        W2C_CALL(w2c_l8dScrollStackBonusLineDown)();
        break;
    case 0x1ed:
        W2C_CALL(w2c_l8dScrollStackBonusPageUp)();
        break;
    case 0x1ee:
        W2C_CALL(w2c_l8dScrollStackBonusPageDown)();
        break;
    case 0x1ef:
        W2C_CALL(w2c_l8dCloseItemsReportDialog)();
        break;
    case 0x1f0:
        W2C_CALL(w2c_l8dShowItemsReportHelp)();
        break;
    default:
        break;
    }
}
