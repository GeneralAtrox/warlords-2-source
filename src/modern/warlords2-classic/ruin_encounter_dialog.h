#ifndef WARLORDS2_CLASSIC_RUIN_ENCOUNTER_DIALOG_H
#define WARLORDS2_CLASSIC_RUIN_ENCOUNTER_DIALOG_H

#include <stdint.h>

/* The dialogs of ruins, temples and sages (6536, WARLORD2.EXE 1.02). layout is ds:0xc50: the places of the
 * heading and four lines, the picture's rectangle and place, its frame, and at 0x24 the next line. */

/* 6536:1434: Back to the start screen, the game or the setup. */
void w2c_returnFromSiteDialog(const uint8_t *on_start, const uint8_t *playing);
/* 6536:146f: The sage's three offers. */
void w2c_openRuinEncounterDialog(int16_t city, uint8_t *menu_locked, uint8_t *line_y, const uint8_t *offers,
    const uint8_t *hidden);
/* 6536:15d5: One more line. */
void w2c_appendRuinDialogLine(uint32_t text, uint8_t *line_y);
/* 6536:175b: The picture of a searched place; its lines follow. */
void w2c_openSitePictureDialog(int16_t site, uint8_t *menu_locked, uint8_t *layout);
/* 6536:17c9: The next line beside the picture. */
void w2c_drawSiteDialogLineSlot(uint32_t text, uint8_t *layout);
/* 6536:1812: One button, or two. */
void w2c_bindSiteDialogButtons(int16_t two, uint8_t *menu_locked);
/* 6536:186e: The hero takes what lies there; its stack is selected again. */
void w2c_finishRuinSearchAndReselect(uint8_t *selected, const uint8_t *picker, const uint8_t *armies,
    uint8_t *scenario, uint8_t *work);
/* 6536:1964: Closes the dialog and selects the stack again. */
void w2c_closeSiteDialogAndSelectTile(uint8_t *selected, const uint8_t *at, uint8_t *work);

#endif
