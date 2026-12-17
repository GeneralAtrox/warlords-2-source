#ifndef WARLORDS2_CLASSIC_SAGE_DIALOG_H
#define WARLORDS2_CLASSIC_SAGE_DIALOG_H

#include <stdint.h>

/* The sage (6536, WARLORD2.EXE 1.02): gold, a place or a part of the map; and what computer sides take (5e97). */

/* 5e97:0080: On a hidden map the computer sees the part with the most neutral cities near its own; otherwise it takes
 * gold. */
void w2c_doComputerSage(int16_t edition, uint8_t *scenario, uint8_t **known, const uint8_t *quiet, uint8_t *work);
/* 6536:0aa0: The hero meets a sage. */
void w2c_openSageDialog(int16_t picture, uint8_t **army, uint8_t *line, const uint8_t *scenario);
/* 6536:0b1a: Gives the side the dice's gold. */
void w2c_grantSageGold(int16_t edition, uint8_t *scenario, uint8_t *line);
/* 6536:0bcf: Back to the game. */
void w2c_closeSageAndRefreshMap(void);
/* 6536:0bf5: Asks which item the sage should find. */
void w2c_openSageSiteListPicker(void);
/* 6536:0c50: Asks for a click on the map. */
void w2c_promptSageMapRevealClick(void);
/* 6536:0cd6: Shows a part of the map round a place, framed for a human side. */
void w2c_revealMapSector(int16_t x, int16_t y, const uint8_t *scenario);
/* 6536:0e85: Tells where the item, the nearest unknown ruins (-1) or the nearest unknown temple (-2) is. */
void w2c_showSageKnowledgeResult(int16_t chosen, uint8_t *menu_locked, const uint8_t *picker, const uint8_t *at,
    uint8_t **army, uint8_t *line, uint8_t *scenario, uint8_t *work);

#endif
