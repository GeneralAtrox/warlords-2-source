#ifndef WARLORDS2_CLASSIC_LANE4_CALLS_H
#define WARLORDS2_CLASSIC_LANE4_CALLS_H

#include "block_hooks.h"
#include "lane4_layout.h"

/* The original routines the Lane 4 dialogs, reports, history, sound and save code calls (WARLORD2.EXE 1.02).
 * Text that a routine returns, and any other far address the caller only passes on, is its 32-bit far value. */

W2C_CALLEE(void, w2c_l4Seed, (int16_t a));  /* 1000:1ff9 srand */
W2C_CALLEE(uint32_t, w2c_l4Clock, (uint8_t *a));  /* 1000:2835 time */
W2C_CALLEE(void, w2c_l4FormatCount, (uint8_t *a, uint32_t b, int16_t c));  /* 1000:4944 sprintf with one word */
/* 1000:4944 sprintf with a word and a text */
W2C_CALLEE(void, w2c_l4FormatCountName, (uint8_t *a, uint32_t b, int16_t c, uint32_t d));
W2C_CALLEE(void, w2c_l4FormatLong, (uint8_t *a, uint32_t b, uint32_t c));  /* 1000:4944 sprintf with one long */
W2C_CALLEE(void, w2c_l4FormatName, (uint8_t *a, uint32_t b, const uint8_t *c));  /* 1000:4944 sprintf with one text */
W2C_CALLEE(void, w2c_l4FormatOneFar, (uint8_t *a, uint32_t b, uint32_t c));  /* 1000:4944 sprintf with one text */
W2C_CALLEE(void, w2c_l4FormatText, (uint8_t *a, uint32_t b));  /* 1000:4944 sprintf with the format alone */
/* 1000:4944 sprintf with a word and a text */
W2C_CALLEE(void, w2c_l4FormatTurnName, (uint8_t *a, uint32_t b, int16_t c, const uint8_t *d));
/* 1000:4944 sprintf with two words */
W2C_CALLEE(void, w2c_l4FormatTurnWord, (uint8_t *a, uint32_t b, int16_t c, int16_t d));
/* 1000:4944 sprintf with two texts */
W2C_CALLEE(void, w2c_l4FormatTwo, (uint8_t *a, uint32_t b, uint32_t c, uint32_t d));
W2C_CALLEE(void, w2c_l4FormatWord, (uint8_t *a, uint32_t b, int16_t c));  /* 1000:4944 sprintf with one word */
W2C_CALLEE(void, w2c_l4StrCopy, (uint8_t *to, uint32_t from));  /* 1000:4a70 strcpy */
W2C_CALLEE(void, w2c_l4SetTerrain, (int16_t a, int16_t b));  /* 1555:0d9e */
W2C_CALLEE(int16_t, w2c_l4Open, (uint32_t a, int16_t b));  /* 170b:0006 */
W2C_CALLEE(int16_t, w2c_l4OpenPath, (const uint8_t *a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(int16_t, w2c_l4OpenSubtitles, (uint32_t a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(int16_t, w2c_l4OpenTable, (const uint8_t *a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(int16_t, w2c_l4OpenText, (uint32_t a, int16_t b));  /* 170b:0006 open */
W2C_CALLEE(void, w2c_l4Close, (int16_t a));  /* 170b:003a */
W2C_CALLEE(void, w2c_l4Write, (int16_t a, const uint8_t *b, uint16_t nb));  /* 170b:004e */
W2C_CALLEE(void, w2c_l4WriteAt, (int16_t a, uint32_t b, int16_t c));  /* 170b:004e write */
W2C_CALLEE(void, w2c_l4WriteFar, (int16_t a, uint32_t b, uint16_t nb));  /* 170b:004e write */
W2C_CALLEE(int16_t, w2c_l4ReadAt, (int16_t a, uint32_t b, int16_t c));  /* 170b:006d read */
W2C_CALLEE(int16_t, w2c_l4ReadFar, (int16_t a, uint32_t b, uint16_t nb));  /* 170b:006d read */
W2C_CALLEE(int16_t, w2c_l4ReadInto, (int16_t a, uint8_t *b, uint16_t nb));  /* 170b:006d read */
W2C_CALLEE(void, w2c_l4ReadSome, (int16_t a, uint8_t *b, uint16_t nb));  /* 170b:006d read */
W2C_CALLEE(void, w2c_l4ReadSomeFar, (int16_t a, uint32_t b, uint16_t nb));  /* 170b:006d read */
W2C_CALLEE(int16_t, w2c_l4ReadSubtitles, (int16_t a, uint8_t *b, uint16_t nb));  /* 170b:006d read */
W2C_CALLEE(void, w2c_l4ReadTable, (int16_t a, uint32_t b, int16_t c));  /* 170b:006d read */
W2C_CALLEE(void, w2c_l4Seek, (int16_t a, uint32_t b, int16_t c));  /* 170b:008c lseek */
W2C_CALLEE(uint32_t, w2c_l4FileLength, (int16_t a));  /* 170b:00a9 */
W2C_CALLEE(uint32_t, w2c_l4FileLengthLong, (int16_t a));  /* 170b:00a9 filelength */
W2C_CALLEE(int32_t, w2c_l4TableLength, (int16_t a));  /* 170b:00a9 filelength */
W2C_CALLEE(void, w2c_l4DrawPictureButton, (uint32_t a));  /* 1771:0001 drawUiButton */
W2C_CALLEE(void, w2c_l4BindKeys, (int16_t a, int16_t b));  /* 17be:0001 bindEnterAndEscButtons */
W2C_CALLEE(void, w2c_l4ButtonAction, (int16_t a, int16_t b));  /* 17be:04d8 dispatchButtonCallback */
W2C_CALLEE(void, w2c_l4PressAt, (int16_t a));  /* 17be:0e26 triggerKeyboardButtonPress */
W2C_CALLEE(void, w2c_l4PressButton, (int16_t a));  /* 17be:0e26 triggerKeyboardButtonPress */
W2C_CALLEE(void, w2c_l4Hide, (int16_t a));  /* 18a9:03b3 uiHide */
W2C_CALLEE(int16_t, w2c_l4ButtonIndex, (int16_t a));  /* 18a9:03f5 findUiButtonIndex */
W2C_CALLEE(int16_t, w2c_l4ButtonLook, (int16_t a));  /* 18a9:05ab getUiButtonFlag */
W2C_CALLEE(void, w2c_l4RedrawLook, (int16_t a, int16_t b));  /* 18a9:05f0 uiRedrawLook */
W2C_CALLEE(void, w2c_l4SetLook, (int16_t a, int16_t b));  /* 18a9:066e uiSetLook */
W2C_CALLEE(int16_t, w2c_l4ButtonAt, (void));  /* 18a9:0756 uiButtonAt */
W2C_CALLEE(void, w2c_l4EnableArea, (int16_t a));  /* 18a9:07ed uiEnableArea */
W2C_CALLEE(void, w2c_l4DisableArea, (int16_t a));  /* 18a9:0839 uiDisableArea */
W2C_CALLEE(int16_t, w2c_l4PointerShape, (void));  /* 18a9:0896 chooses the mouse pointer for what lies under it */
W2C_CALLEE(void, w2c_l4ResetPictures, (void));  /* 1997:0066 */
/* 1997:0129 part of a picture: picture, x, y, width, height, to x, y */
W2C_CALLEE(void, w2c_l4Part, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
/* 1997:027e masked part of a picture */
W2C_CALLEE(void, w2c_l4Sprite, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g));
W2C_CALLEE(void, w2c_l4LoadPicture, (int16_t a));  /* 1997:034a */
W2C_CALLEE(void, w2c_l4DrawButton, (uint32_t a));  /* 1a0a:0005 drawGraphicUiControl */
W2C_CALLEE(void, w2c_l4DrawTextButton, (uint32_t a));  /* 1a0a:02be draws a button with a caption */
W2C_CALLEE(void, w2c_l4ExitToDos, (void));  /* 1a4c:02b5 */
W2C_CALLEE(int16_t, w2c_l4Distance, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 1a8b:0acc mapDistance */
W2C_CALLEE(uint32_t, w2c_l4ArmiesAt, (int16_t a, int16_t b, uint8_t *c));  /* 1b62:007d armiesAtTile */
W2C_CALLEE(void, w2c_l4ReleaseArmy, (uint32_t a));  /* 1b62:03be */
W2C_CALLEE(void, w2c_l4SortGroup, (int16_t a, int16_t b));  /* 1b62:09ec sortStackArmyListByRank */
W2C_CALLEE(void, w2c_l4KeypadMove, (int16_t a));  /* 1c8c:0197 handleKeypadDirectionMove */
W2C_CALLEE(uint32_t, w2c_l4MemAlloc, (uint32_t a, int16_t b, int16_t c, int16_t d));  /* 1d28:011f mem_alloc */
W2C_CALLEE(uint32_t, w2c_l4Alloc, (int16_t a));  /* 1d28:01d5 */
W2C_CALLEE(uint32_t, w2c_l4TextMemory, (int16_t a));  /* 1d28:01d5 memory for a text */
W2C_CALLEE(void, w2c_l4Free, (uint32_t a));  /* 1d28:050d */
W2C_CALLEE(void, w2c_l4FreeText, (uint32_t a));  /* 1d28:050d free */
W2C_CALLEE(uint32_t, w2c_l4LockPlane, (uint32_t a));  /* 1d28:069a mem_lock */
W2C_CALLEE(uint32_t, w2c_l4MemLock, (uint32_t a));  /* 1d28:069a */
W2C_CALLEE(void, w2c_l4MemUnlock, (uint32_t a));  /* 1d28:07a9 */
W2C_CALLEE(void, w2c_l4MemoryUse, (uint8_t *a, uint8_t *b, uint8_t *c));  /* 1d28:0805 */
W2C_CALLEE(void, w2c_l4Retrace, (void));  /* 1e68:000a waitVerticalRetrace */
/* 1f00:03a1 copyPictureRectangle, through ds:0x69d4 */
W2C_CALLEE(void, w2c_l4CopyRect, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e, uint32_t f, int16_t g,
    int16_t h));
/* 1f00:03a1 copyPictureRectangle out of the caller's block */
W2C_CALLEE(void, w2c_l4PutBack, (const uint8_t *from, int16_t x, int16_t y, int16_t width, int16_t height,
    uint32_t to, int16_t to_x, int16_t to_y));
/* 1f00:03a1 copyPictureRectangle into the caller's block */
W2C_CALLEE(void, w2c_l4SaveUnder, (uint32_t from, int16_t x, int16_t y, int16_t width, int16_t height,
    uint8_t *to, int16_t to_x, int16_t to_y));
/* 2012:01fe memory for a rectangle of the screen */
W2C_CALLEE(int16_t, w2c_l4BoxAlloc, (uint32_t a, int16_t b, int16_t c));
/* 2012:01fe boxAlloc for the caller's block */
W2C_CALLEE(int16_t, w2c_l4BoxAllocOwn, (uint8_t *a, int16_t b, int16_t c));
W2C_CALLEE(void, w2c_l4BoxFree, (uint32_t a));  /* 2012:0975 */
W2C_CALLEE(void, w2c_l4BoxFreeOwn, (uint8_t *a));  /* 2012:0975 */
/* 2012:0bb7 etches a line */
W2C_CALLEE(void, w2c_l4MenuRule, (uint32_t a, int16_t b, int16_t c, int16_t d, int16_t e));
/* 2133:0095 line between two points, over a saved copy if given */
W2C_CALLEE(void, w2c_l4Segment, (int16_t a, int16_t b, int16_t c, int16_t d, uint32_t e));
W2C_CALLEE(void, w2c_l4Rule, (int16_t a, int16_t b, int16_t c));  /* 2133:02fe horizontal line */
W2C_CALLEE(void, w2c_l4Line, (int16_t a, int16_t b, int16_t c));  /* 2133:0344 vertical line */
W2C_CALLEE(void, w2c_l4Frame, (const uint64_t *a));  /* 216d:01fd frame of a rectangle */
W2C_CALLEE(void, w2c_l4Fill, (const uint64_t *a));  /* 216d:0288 fills a rectangle */
W2C_CALLEE(void, w2c_l4MenuText, (int16_t a, int16_t b, uint32_t c));  /* 21e2:0401 drawText */
W2C_CALLEE(void, w2c_l4MenuTextOwn, (int16_t a, int16_t b, const uint8_t *c));  /* 21e2:0401 drawText */
W2C_CALLEE(int16_t, w2c_l4TextWidth, (uint32_t a));  /* 21e2:0a8e */
W2C_CALLEE(int16_t, w2c_l4TextWidthOwn, (const uint8_t *a));  /* 21e2:0a8e textWidth of the caller's text */
W2C_CALLEE(void, w2c_l4MenuTextSize, (uint32_t a, uint8_t *b, uint8_t *c));  /* 21e2:0ab8 text width and height */
W2C_CALLEE(void, w2c_l4SetPointer, (int16_t a));  /* 22bf:036f shows that mouse pointer */
W2C_CALLEE(void, w2c_l4MouseShow, (void));  /* 22bf:0757 */
W2C_CALLEE(void, w2c_l4MouseHide, (void));  /* 22bf:07a5 */
W2C_CALLEE(void, w2c_l4QuestCallback, (void));  /* 22bf:07a5 what ds:0x3f64 points at */
W2C_CALLEE(void, w2c_l4MouseAt, (uint8_t *a));  /* 22bf:0af4 */
W2C_CALLEE(void, w2c_l4MenuReset, (uint32_t a));  /* 2372:0002 resetMenuBarState */
W2C_CALLEE(void, w2c_l4MenuSwitch, (int16_t a));  /* 2372:045f menuSwitchTitle */
W2C_CALLEE(int16_t, w2c_l4MenuDrawFrame, (int16_t a));  /* 2372:0803 */
W2C_CALLEE(int16_t, w2c_l4MenuItemAt, (int16_t a));  /* 2372:0a5d menuItemAtCursor */
W2C_CALLEE(void, w2c_l4MenuLightItem, (int16_t a, int16_t b));  /* 2372:0ad8 menuHighlightItem */
W2C_CALLEE(int16_t, w2c_l4MenuTitleAt, (void));  /* 2372:0bcb menuTitleAtCursor */
W2C_CALLEE(int16_t, w2c_l4MenuFirstItem, (int16_t a));  /* 2372:0c50 menuFirstEnabledItem */
W2C_CALLEE(void, w2c_l4MenuLayout, (void));  /* 2372:1286 layoutMenuDropdowns */
W2C_CALLEE(void, w2c_l4MenuTitles, (int16_t a));  /* 2372:132f drawMenuBarTitles */
W2C_CALLEE(void, w2c_l4ListChosen, (int16_t a));  /* 2372:13e9 the caller's routine, ds:0x482a */
W2C_CALLEE(void, w2c_l4MenuColours, (int16_t a));  /* 2372:13e9 the caller's colour routine, ds:0x6f24 */
W2C_CALLEE(void, w2c_l4MessageYes, (void));  /* 2372:13e9 the caller's routine, ds:0x5934 */
W2C_CALLEE(void, w2c_l4Pen, (int16_t a));  /* 24d0:0002 drawing colour */
W2C_CALLEE(void, w2c_l4Box, (const uint64_t *a, int16_t b, int16_t c));  /* 24d0:02e5 sunken or raised box */
W2C_CALLEE(void, w2c_l4MusicLoad, (uint32_t a, uint32_t b));  /* 255e:032f */
W2C_CALLEE(void, w2c_l4MusicPlay, (int16_t a, int16_t b));  /* 255e:0412 */
W2C_CALLEE(void, w2c_l4MusicStop, (void));  /* 255e:0466 */
W2C_CALLEE(uint8_t, w2c_l4MusicPlaying, (void));  /* 255e:04a8 */
W2C_CALLEE(int16_t, w2c_l4SampleLoad, (uint32_t a));  /* 255e:04e9 */
W2C_CALLEE(int16_t, w2c_l4SampleLoadOwn, (const uint8_t *a));  /* 255e:04e9 sampleLoad with the caller's text */
W2C_CALLEE(void, w2c_l4SamplePlay, (int16_t a, int16_t b));  /* 255e:065e */
W2C_CALLEE(void, w2c_l4SampleWait, (void));  /* 255e:0736 */
W2C_CALLEE(uint8_t, w2c_l4SamplePlaying, (void));  /* 255e:075a */
W2C_CALLEE(void, w2c_l4MusicOn, (void));  /* 255e:0775 music_enable */
W2C_CALLEE(void, w2c_l4MusicOff, (void));  /* 255e:0782 music_disable */
W2C_CALLEE(void, w2c_l4OpenReport, (void));  /* 484e:0000 openDiplomacyReportDialog */
W2C_CALLEE(void, w2c_l4DrawReport, (void));  /* 484e:0039 drawDiplomacyReportDialog */
W2C_CALLEE(void, w2c_l4ReportLooks, (void));  /* 484e:02ec setDiplomacyReportLooks */
W2C_CALLEE(void, w2c_l4OpenOffers, (void));  /* 484e:0346 openDiplomacyOffersDialog */
W2C_CALLEE(void, w2c_l4DrawOffers, (int16_t a));  /* 484e:0382 drawDiplomacyOffersDialog */
W2C_CALLEE(void, w2c_l4OffersLooks, (void));  /* 484e:09d4 setDiplomacyOffersLooks */
W2C_CALLEE(void, w2c_l4SortRatings, (uint8_t *a, uint8_t *b, uint8_t *c));  /* 484e:0aed sortPresentSidesByRating */
W2C_CALLEE(void, w2c_l4ShowQuest, (void));  /* 4976:0167 openShowQuestDialog */
W2C_CALLEE(void, w2c_l4DrawQuest, (void));  /* 4976:0320 drawShowQuestDialog */
W2C_CALLEE(void, w2c_l4AssignQuest, (int16_t a));  /* 4976:0d7a assignTempleQuest */
W2C_CALLEE(void, w2c_l4RewardDetails, (int16_t a, int16_t b));  /* 4976:160e drawQuestRewardDetails */
W2C_CALLEE(void, w2c_l4CheckQuest, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));  /* 4976:1ded */
W2C_CALLEE(void, w2c_l4MakeWorld, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 4bed:0000 generateRandomWorld */
W2C_CALLEE(void, w2c_l4ContextHelp, (int16_t a));  /* 54bd:0000 showButtonContextHelp */
W2C_CALLEE(void, w2c_l4DialogOpen, (int16_t a));  /* 54f6:0000 */
W2C_CALLEE(void, w2c_l4DialogClose, (void));  /* 54f6:069c */
W2C_CALLEE(void, w2c_l4RestoreArea, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 54f6:070b dialogRestore */
/* 54f6:07e4 restoreDialogSubRectPlanar */
W2C_CALLEE(void, w2c_l4RestoreRect, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_l4InitComputers, (void));  /* 5db9:0519 */
/* 5db9:0656 scoreAiArmyCandidate: the six nearest cities */
W2C_CALLEE(void, w2c_l4ScoreCity, (int16_t a, int16_t b, uint8_t *c, uint8_t *d));
W2C_CALLEE(int16_t, w2c_l4ComputerTurn, (void));  /* 5db9:09ab isComputerTurn */
W2C_CALLEE(void, w2c_l4SaveComputers, (int16_t a));  /* 623c:0da9 saveSideAiWorkspaces */
W2C_CALLEE(void, w2c_l4MakeRuins, (int16_t a, int16_t b, int16_t c));  /* 649c:016b makeCityRuins */
W2C_CALLEE(void, w2c_l4SidesLooks, (void));  /* 64d2:0067 setInGameSidesLooks */
W2C_CALLEE(void, w2c_l4DrawSides, (int16_t a, int16_t b));  /* 64d2:0137 drawInGameSidesList */
W2C_CALLEE(void, w2c_l4BlessArmies, (int16_t a));  /* 6536:08a1 blessArmiesAtTemple */
W2C_CALLEE(void, w2c_l4RevealSector, (int16_t a, int16_t b));  /* 6536:0cd6 revealMapSector */
W2C_CALLEE(void, w2c_l4RuinDialog, (int16_t a));  /* 6536:146f openRuinEncounterDialog */
W2C_CALLEE(void, w2c_l4AddLine, (uint32_t a));  /* 6536:15d5 appendRuinDialogLine */
W2C_CALLEE(void, w2c_l4AddLineOwn, (const uint8_t *a));  /* 6536:15d5 appendRuinDialogLine */
W2C_CALLEE(int16_t, w2c_l4SageSiteOffer, (void));  /* 1.11 6073:0857 */
W2C_CALLEE(void, w2c_l4SageOffers, (void));  /* 6536:1610 sageBuildOfferList */
W2C_CALLEE(void, w2c_l4SitePicture, (int16_t a));  /* 6536:175b openSitePictureDialog */
W2C_CALLEE(void, w2c_l4SiteLine, (const uint8_t *a));  /* 6536:17c9 drawSiteDialogLineSlot */
W2C_CALLEE(void, w2c_l4SiteTiles, (int16_t a));  /* 66d4:09f2 updateSiteTiles */
W2C_CALLEE(void, w2c_l4OrderTarget, (int16_t a, uint8_t *b, uint8_t *c));  /* 66d4:0b36 orderTargetTile */
W2C_CALLEE(void, w2c_l4DrawItems, (void));  /* 66d4:0c50 drawItemsReportDialog */
W2C_CALLEE(void, w2c_l4ItemsLooks, (void));  /* 66d4:0f0c setItemsReportLooks */
W2C_CALLEE(void, w2c_l4DropItems, (uint32_t a, int16_t b, int16_t c));  /* 67cc:16cd dropDeadHeroItems */
W2C_CALLEE(void, w2c_l4DrawHistory, (int16_t a, int16_t b));  /* 6d51:0096 drawHistoryDialog */
W2C_CALLEE(void, w2c_l4PlotHistory, (void));  /* 6d51:034a plotHistoryGraphLines */
W2C_CALLEE(void, w2c_l4HistoryLooks, (void));  /* 6d51:084e setHistoryDialogLooks */
W2C_CALLEE(void, w2c_l4OpenTriumphs, (void));  /* 6d51:09eb openTriumphsDialog */
W2C_CALLEE(void, w2c_l4DrawTriumphs, (int16_t a));  /* 6d51:0a21 drawTriumphsDialog */
W2C_CALLEE(void, w2c_l4TriumphLooks, (void));  /* 6d51:0cfa setTriumphsDialogLooks */
W2C_CALLEE(void, w2c_l4LoadHistory, (void));  /* 6d51:1009 loadHistoryFile */
W2C_CALLEE(void, w2c_l4FreeHistory, (void));  /* 6d51:10bf freeHistoryBuffers */
W2C_CALLEE(void, w2c_l4ClearEvents, (void));  /* 6d51:1225 clearTurnHistoryEvents */
/* 6d51:1244 recordBattleHistory */
W2C_CALLEE(void, w2c_l4RecordBattle, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f));
/* 6d51:1516 formatHistoryEventLine */
W2C_CALLEE(uint32_t, w2c_l4FormatEvent, (int16_t a, int16_t b, int16_t c, uint32_t d));
W2C_CALLEE(void, w2c_l4HistoryEvents, (void));  /* 6d51:16ba drawHistoryEventsPage */
W2C_CALLEE(void, w2c_l4HistoryBar, (int16_t a));  /* 6d51:18da the scroll bar of the events */
W2C_CALLEE(void, w2c_l4OpenReports, (int16_t a));  /* 6ef3:0000 openReportsDialog */
W2C_CALLEE(void, w2c_l4DrawReports, (int16_t a));  /* 6ef3:0030 drawReportsDialog */
W2C_CALLEE(void, w2c_l4ReportsLooks, (void));  /* 6ef3:026c setReportsDialogLooks */
W2C_CALLEE(int16_t, w2c_l4RankReport, (void));  /* 6ef3:02fb computeSideReportRankings */
W2C_CALLEE(void, w2c_l4DrawChart, (void));  /* 6ef3:05ff drawReportBarChart */
W2C_CALLEE(void, w2c_l4Standings, (uint8_t *a));  /* 6ef3:0947 queryOverallWinningRanks */
W2C_CALLEE(void, w2c_l4OpenProduced, (void));  /* 6f8c:076d openRecordBuffer */
W2C_CALLEE(void, w2c_l4CloseProduced, (void));  /* 6f8c:07d3 releaseRecordBuffer */
W2C_CALLEE(int16_t, w2c_l4ProducedCount, (void));  /* 6f8c:07e5 recordBufferLastByte */
W2C_CALLEE(void, w2c_l4FreeProduction, (void));  /* 6f8c:0805 opens the production tab */
W2C_CALLEE(void, w2c_l4DrawProduced, (int16_t a));  /* 6f8c:086e the production list */
W2C_CALLEE(void, w2c_l4ScrollLooks, (void));  /* 6f8c:0a33 the production list's scroll buttons */
W2C_CALLEE(int16_t, w2c_l4CitySlot, (int16_t a, int16_t b));  /* 7087:0000 citySlotOfType */
W2C_CALLEE(uint32_t, w2c_l4ArmyName, (int16_t a));  /* 7087:14f4 getArmyTypeName */
W2C_CALLEE(void, w2c_l4FreeCityPicture, (void));  /* 7204:1de4 */
W2C_CALLEE(void, w2c_l4Recruit, (const uint8_t *a, int16_t b));  /* 7563:031b recruitHero */
W2C_CALLEE(void, w2c_l4HeroName, (void));  /* 7563:0c67 loadRandomHeroName */
W2C_CALLEE(void, w2c_l4OfferLooks, (void));  /* 7563:120c setHeroOfferDialogLooks */
W2C_CALLEE(void, w2c_l4ExitWithSplash, (void));  /* 7721:0072 */
W2C_CALLEE(void, w2c_l4LoadSaved, (void));  /* 7721:026b runLoadGame */
W2C_CALLEE(void, w2c_l4LoadGame, (int16_t a, int16_t b, int16_t c));  /* 7721:0414 loadSavedGame */
W2C_CALLEE(void, w2c_l4SaveGame, (uint32_t a, int16_t b, uint32_t c));  /* 7721:0a46 saveGameToSlotOrFile */
W2C_CALLEE(void, w2c_l4CopyFile, (uint32_t a, uint32_t b));  /* 7721:0d61 copySaveCompanionFile */
W2C_CALLEE(void, w2c_l4CopyPath, (const uint8_t *a, const uint8_t *b));  /* 7721:0d61 copySaveCompanionFile */
W2C_CALLEE(void, w2c_l4WriteGameNames, (void));  /* 7721:0f4c */
W2C_CALLEE(void, w2c_l4WriteMapNames, (void));  /* 7721:1116 */
W2C_CALLEE(void, w2c_l4SaveRandomMap, (void));  /* 7721:11f3 saveTempRandomMap */
/* 78a8:06ae font and its three colours */
W2C_CALLEE(void, w2c_l4Font, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_l4ListPicker, (uint32_t a, uint32_t b, int16_t c));  /* 796c:0000 */
/* 796c:03d9 listHeroInventory */
W2C_CALLEE(void, w2c_l4Inventory, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
W2C_CALLEE(void, w2c_l4UseScreen, (int16_t a));  /* 79fa:056a uiUseScreen */
W2C_CALLEE(void, w2c_l4DrawMenuBar, (void));  /* 7ae8:02d8 menuDrawBar */
W2C_CALLEE(void, w2c_l4Palette, (int16_t a));  /* 7b20:0000 setGamePalette */
/* 7b4c:0000 openTextPromptBox */
W2C_CALLEE(void, w2c_l4TextPrompt, (uint32_t a, uint32_t b, uint32_t c, const uint8_t *d, uint32_t e, uint32_t f,
    int16_t g, int16_t h, int16_t i));
/* 7b4c:0088 */
W2C_CALLEE(void, w2c_l4MessageBox, (uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f,
    uint32_t g));
W2C_CALLEE(void, w2c_l4DrawPrompt, (uint32_t a, uint32_t b, uint32_t c));  /* 7b4c:00e2 drawTextPromptBox */
W2C_CALLEE(void, w2c_l4MessageLooks, (void));  /* 7b4c:02c7 messageBoxLooks */
W2C_CALLEE(void, w2c_l4InvokeMessageYes, (void));  /* 7b4c:0351 */
W2C_CALLEE(void, w2c_l4InvokeMessageNo, (void));  /* 7b4c:035a */
W2C_CALLEE(void, w2c_l4InvokePromptYes, (void));  /* 7b4c:0363 */
W2C_CALLEE(void, w2c_l4InvokePromptNo, (void));  /* 7b4c:0373 */
/* 7b4c:03a6 textInput in a rectangle */
W2C_CALLEE(void, w2c_l4TextInput, (int16_t a, int16_t b, int16_t c, int16_t d, const uint8_t *e, int16_t f,
    int16_t g));
/* 7bab:0000 openPlayerSetupScreen */
W2C_CALLEE(void, w2c_l4OpenSetup, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_l4PrepareScenario, (int16_t a));  /* 7bab:0194 prepareScenarioData */
W2C_CALLEE(void, w2c_l4SetupLooks, (void));  /* 7bab:0416 */
W2C_CALLEE(void, w2c_l4SetupSide, (int16_t a, int16_t b));  /* 7bab:0634 */
W2C_CALLEE(void, w2c_l4SetupRating, (void));  /* 7bab:0bab */
W2C_CALLEE(void, w2c_l4ConfigureSides, (void));  /* 7bab:0cfe configureSetupSides */
W2C_CALLEE(void, w2c_l4SetupQuote, (void));  /* 7bab:0f88 */
W2C_CALLEE(void, w2c_l4SetupLogo, (void));  /* 7bab:10c7 */
W2C_CALLEE(void, w2c_l4RandomMap, (void));  /* 7bab:10e8 launchRandomMapFromSetup */
W2C_CALLEE(void, w2c_l4GameOptions, (void));  /* 7bab:12a2 runGameOptions */
W2C_CALLEE(void, w2c_l4OptionsDraw, (int16_t a));  /* 7bab:12ca drawGameOptionsDialog */
W2C_CALLEE(void, w2c_l4OptionsLooks, (void));  /* 7bab:15cd setGameOptionsLooks */
W2C_CALLEE(void, w2c_l4SideLooks, (void));  /* 7bab:1ae4 setSetupSideLooks */
W2C_CALLEE(void, w2c_l4ScenarioPath, (int16_t a, int16_t b, uint8_t *c));  /* 7bab:21c1 formatScenarioFilePath */
W2C_CALLEE(void, w2c_l4ReadOptions, (void));  /* 7bab:223b */
W2C_CALLEE(void, w2c_l4PlayCue, (int16_t a));  /* 7dda:0000 playMusicCue */
W2C_CALLEE(void, w2c_l4Dramatic, (int16_t a));  /* 7dda:01a9 playDramaticSound */
W2C_CALLEE(void, w2c_l4PlaySpeech, (int16_t a));  /* 7dda:026f playAdvisorSpeech */
W2C_CALLEE(void, w2c_l4PromptNo, (void));  /* 7dda:0b53 the caller's routine, ds:0x5928 */
W2C_CALLEE(void, w2c_l4Chord, (void));  /* 7dda:0b5f playChordSound */
W2C_CALLEE(void, w2c_l4MessageNo, (void));  /* 7dda:0ceb the caller's routine, ds:0x5930 */
W2C_CALLEE(void, w2c_l4PromptYes, (const uint8_t *a));  /* 7dda:0cf7 the caller's routine, ds:0x592c */
W2C_CALLEE(void, w2c_l4Subtitles, (const uint8_t *a));  /* 7dda:0d01 drawAdvisorSubtitles */
W2C_CALLEE(void, w2c_l4SubtitlesAt, (uint32_t a));  /* 7dda:0d01 drawAdvisorSubtitles with a file name of FILE.DAT */
W2C_CALLEE(void, w2c_l4Wait, (int16_t a));  /* 7ecb:0000 waits that many ticks */
/* 7ecb:0058 a text inside a rectangle */
W2C_CALLEE(void, w2c_l4TextBox, (int16_t a, int16_t b, int16_t c, int16_t d, const uint8_t *e));
W2C_CALLEE(void, w2c_l4TextAt, (int16_t a, int16_t b, uint32_t c));  /* 7ecb:00bf */
/* 7ecb:00bf textAt with the caller's text */
W2C_CALLEE(void, w2c_l4TextAtOwn, (int16_t a, int16_t b, const uint8_t *c));
W2C_CALLEE(void, w2c_l4TextCentred, (int16_t a, int16_t b, uint32_t c));  /* 7ecb:00d6 */
W2C_CALLEE(void, w2c_l4TextCentredOwn, (int16_t a, int16_t b, const uint8_t *c));  /* 7ecb:00d6 */
W2C_CALLEE(void, w2c_l4TextRight, (int16_t a, int16_t b, uint32_t c));  /* 7ecb:0103 */
W2C_CALLEE(void, w2c_l4TextRightOwn, (int16_t a, int16_t b, const uint8_t *c));  /* 7ecb:0103 */
W2C_CALLEE(int16_t, w2c_l4WaitForKey, (int16_t a));  /* 7ecb:015e waits for a key or that many ticks */
W2C_CALLEE(int16_t, w2c_l4Dice, (int16_t a, int16_t b, int16_t c));  /* 7ecb:02bf */
W2C_CALLEE(int16_t, w2c_l4DiceSector, (int16_t a, int16_t b, int16_t c));  /* 7ecb:02bf dice */
W2C_CALLEE(int16_t, w2c_l4DiceSmall, (int16_t a, int16_t b, int16_t c));  /* 7ecb:02bf dice */
W2C_CALLEE(uint32_t, w2c_l4Text, (int16_t a, int16_t b));  /* 7ecb:04f0 getString */
W2C_CALLEE(uint32_t, w2c_l4FileText, (int16_t a, int16_t b));  /* 7ecb:0505 getFileString */
W2C_CALLEE(uint32_t, w2c_l4Lookup, (int16_t a, int16_t b, int16_t c));  /* 7ecb:052f stringLookup */
W2C_CALLEE(void, w2c_l4MemoryTrim, (void));  /* 7ecb:0a1b frees what the caches hold */
W2C_CALLEE(void, w2c_l4OpenStart, (int16_t a));  /* 7f77:0000 openStartAndRandomMapScreen */
W2C_CALLEE(void, w2c_l4StartLooks, (void));  /* 7f77:011e setStartScreenLooks */
W2C_CALLEE(void, w2c_l4StartTitle, (void));  /* 7f77:02bf drawStartScreenTitle */
W2C_CALLEE(void, w2c_l4Panel, (int16_t a));  /* 7f77:0332 drawRandomMapSettingsPanel */
W2C_CALLEE(void, w2c_l4ApplyScenario, (int16_t a));  /* 7f77:067c applyChosenScenarioSlot */
W2C_CALLEE(uint8_t, w2c_l4ReadScenario, (int16_t a, uint32_t b));  /* 7f77:06c8 */
W2C_CALLEE(void, w2c_l4CloseChooser, (void));  /* 7f77:0953 closeChooserDialog */
W2C_CALLEE(void, w2c_l4ChooserInfo, (int16_t a));  /* 7f77:0996 drawChooserPreviewInfo */
W2C_CALLEE(void, w2c_l4ChooserLooks, (void));  /* 7f77:0a86 setChooserDialogLooks */
W2C_CALLEE(void, w2c_l4ChooserRows, (void));  /* 7f77:0d45 drawChooserListRows */
W2C_CALLEE(int16_t, w2c_l4TerrainSets, (void));  /* 7f77:0dff readTerrainSetCount */
W2C_CALLEE(void, w2c_l4RunGame, (int16_t a, int16_t b));  /* 8065:0000 */
W2C_CALLEE(void, w2c_l4RedrawGame, (int16_t a, int16_t b, int16_t c));  /* 8065:011f redrawGameScreenAfterDialog */
W2C_CALLEE(void, w2c_l4Quarters, (int16_t a));  /* 8065:092a uiDrawQuarters */
W2C_CALLEE(void, w2c_l4Marble, (int16_t a, int16_t b));  /* 8065:0a10 setupMarble */
W2C_CALLEE(void, w2c_l4WaitBoxOne, (uint32_t a));  /* 8065:10fb showOneLineWaitBox */
W2C_CALLEE(void, w2c_l4WaitBoxTwo, (uint32_t a, uint32_t b));  /* 8065:1160 showTwoLineWaitBox */
W2C_CALLEE(void, w2c_l4FlashBanner, (const uint8_t *a, int16_t b));  /* 8065:11d1 flashPanelStatusBanner */
/* 8065:1471 showSevenLineInfoDialog */
W2C_CALLEE(void, w2c_l4SevenLines, (uint32_t a, uint32_t b, const uint8_t *c, uint32_t d, const uint8_t *e,
    const uint8_t *f, const uint8_t *g));
/* 8065:1471 showSevenLineInfoDialog */
W2C_CALLEE(void, w2c_l4SevenTexts, (uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f,
    uint32_t g));
W2C_CALLEE(void, w2c_l4HelpPages, (uint32_t a));  /* 8065:168d showPagedHelpDocument */
W2C_CALLEE(void, w2c_l4TurnLoop, (void));  /* 8065:2123 runTurnSideLoop */
W2C_CALLEE(int16_t, w2c_l4GameTurn, (void));  /* 8065:225b */
W2C_CALLEE(void, w2c_l4RefreshOwners, (void));  /* 828e:0000 refreshMapOwners */
W2C_CALLEE(void, w2c_l4ComputeUpkeep, (void));  /* 828e:02bf */
W2C_CALLEE(void, w2c_l4RecalcIncome, (void));  /* 828e:0372 */
W2C_CALLEE(void, w2c_l4CountCities, (void));  /* 828e:03f9 countCitiesOwned */
W2C_CALLEE(int16_t, w2c_l4SiteAt, (int16_t a, int16_t b));  /* 828e:04b5 */
W2C_CALLEE(void, w2c_l4CityMarker, (int16_t a, int16_t b));  /* 828e:07bf drawCityMarker4x4 */
W2C_CALLEE(void, w2c_l4SiteMarker, (int16_t a, int16_t b));  /* 828e:0806 drawSiteMarker4x4 */
W2C_CALLEE(void, w2c_l4CityBox, (int16_t a, int16_t b));  /* 828e:0837 drawCityHighlightBox8x8 */
W2C_CALLEE(void, w2c_l4SiteBox, (int16_t a, int16_t b));  /* 828e:0868 drawSiteHighlightBox8x8 */
W2C_CALLEE(void, w2c_l4PointMarker, (uint32_t a, int16_t b));  /* 828e:0899 drawPointMarker4x4 */
W2C_CALLEE(void, w2c_l4PointBox, (uint32_t a, int16_t b));  /* 828e:08b3 drawPointHighlightBox8x8 */
W2C_CALLEE(void, w2c_l4Marker, (int16_t a, int16_t b, int16_t c));  /* 828e:08cd blitStrategicMarker4x4Planar */
W2C_CALLEE(void, w2c_l4MarkBox, (int16_t a, int16_t b, int16_t c));  /* 828e:099e blitStrategicBox8x8Planar */
/* 828e:0a3f blitStrategicVectorLinePlanar */
W2C_CALLEE(void, w2c_l4MapLine, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
W2C_CALLEE(void, w2c_l4ClearBeacon, (void));  /* 828e:0af3 */
/* 828e:0b51 mapScrollDirection */
W2C_CALLEE(int16_t, w2c_l4Direction, (int16_t a, int16_t b, int16_t c, int16_t d));
W2C_CALLEE(void, w2c_l4DrawMap, (int16_t a, int16_t b, int16_t c, int16_t d));  /* 834b:0000 drawStrategicMap */
W2C_CALLEE(void, w2c_l4ShowMap, (int16_t a, int16_t b));  /* 834b:04d3 presentStrategicPlanePlanar */
W2C_CALLEE(void, w2c_l4CityOwners, (int16_t a, int16_t b, int16_t c));  /* 834b:05e4 drawStrategicCityOwnersOverlay */
W2C_CALLEE(void, w2c_l4MapArmies, (int16_t a, int16_t b, uint32_t c));  /* 834b:12d3 drawStrategicArmiesOverlay */
/* 834b:158d drawStrategicSideFilterOverlay */
W2C_CALLEE(void, w2c_l4MapSides, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f));
W2C_CALLEE(void, w2c_l4MapCities, (int16_t a, int16_t b, int16_t c));  /* 834b:1817 drawAllCitiesVectorMap */
W2C_CALLEE(void, w2c_l4Figure, (int16_t a, int16_t b, int16_t c));  /* 834b:1f5f blitStrategicFigurePlanar */
W2C_CALLEE(void, w2c_l4RebuildFog, (int16_t a));  /* 834b:2200 rebuildFogMaskPlanePlanar */
W2C_CALLEE(void, w2c_l4DrawTactical, (void));  /* 8611:006c */
W2C_CALLEE(void, w2c_l4ScrollView, (int16_t a));  /* 8611:0723 scrollTacticalViewportByEdge */
/* 8611:08be drawArmySpriteWithSideColor */
W2C_CALLEE(void, w2c_l4ArmySprite, (int16_t a, int16_t b, uint32_t c, int16_t d, int16_t e, int16_t f, int16_t g,
    int16_t h, int16_t i, int16_t j, int16_t k, int16_t l));
/* 8611:0bf7 blitSideShieldPlanar */
W2C_CALLEE(void, w2c_l4Shield, (int16_t a, int16_t b, uint32_t c, int16_t d, int16_t e));
W2C_CALLEE(void, w2c_l4InitSeen, (void));  /* 8611:113b */
W2C_CALLEE(void, w2c_l4RevealStep, (int16_t a, int16_t b, int16_t c));  /* 8611:1298 revealComputerSearchStep */
W2C_CALLEE(void, w2c_l4InvalidateMap, (void));  /* 8611:1927 */
W2C_CALLEE(void, w2c_l4DirtyTactical, (void));  /* 8611:1931 */
W2C_CALLEE(void, w2c_l4FreeBoxSave, (void));  /* 8961:01ff frees the selection box picture */
W2C_CALLEE(void, w2c_l4SelectGroup, (uint32_t a));  /* 8c07:06eb selectArmyGroup */
W2C_CALLEE(void, w2c_l4Production, (int16_t a));  /* 8cc6:04bd humanProductionPhase */

#endif
