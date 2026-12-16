#ifndef WARLORDS2_CLASSIC_COMBAT_DIALOG_H
#define WARLORDS2_CLASSIC_COMBAT_DIALOG_H

#include <stdint.h>

/* The battle dialog (6a35, WARLORD2.EXE 1.02). fight, ds:0x41b4, is the battle's record: how many fell and whose
 * they were, the sides, who glows and the army types. places is ds:0x4368: 40 heights, then 40 columns at 0x50;
 * the defender's 32 armies come first, then the attacker's 8. layout is ds:0xd14. */

/* 6a35:0000: A fallen army: its mark, a moment's wait, and the dialog's background again. */
void w2c_drawCombatUnitIcon(int16_t x, int16_t y, int16_t slow);
/* 6a35:0094: The armies fall one after the other; the space bar hurries it, without sounds. */
void w2c_animateCombatSequence(const uint8_t *fight, const uint8_t *places);
/* 6a35:0160: Opens the dialog and draws both armies in rows of eight, centred; a garrison stands in for the armies of
 * a neutral city. */
void w2c_drawCombatLineups(int16_t garrison, uint8_t *fight, uint8_t *places, uint8_t *layout, const uint8_t *city);
/* 6a35:041c: The empty dialog with both sides' banners. */
void w2c_openCombatDialog(const uint8_t *fight, uint8_t *line_y, const uint8_t *layout);
/* 6a35:04c5: One more line of the result. */
void w2c_appendCombatResultLine(uint32_t text, uint8_t *line_y);
/* 6a35:04f6: Waits for the player, not for a computer side, and closes the dialog. */
void w2c_closeCombatDialog(const uint8_t *scenario);

#endif
