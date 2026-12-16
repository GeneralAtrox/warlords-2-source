#ifndef WARLORDS2_CLASSIC_QUEST_DIALOGS_H
#define WARLORDS2_CLASSIC_QUEST_DIALOGS_H

#include <stdint.h>

/* Quests (4976, WARLORD2.EXE 1.02). A side's quest is at 3c04:0x1103 + 12 * side: given, kind, hero's army, target,
 * two numbers. */

/* 4976:011b: Takes the quest and shows it. */
void w2c_acceptTempleQuest(void);
/* 4976:0132: Takes the blessing instead. */
void w2c_acceptTempleBlessing(uint8_t **group);
/* 4976:0167: Shows the side's quest if its hero still lives. */
void w2c_openShowQuestDialog(uint8_t *menu_locked, const uint8_t *layout, const uint8_t *scenario,
    const uint8_t *armies);
/* 4976:0320: The quest in words, and its target on the map. */
void w2c_drawShowQuestDialog(uint8_t *scenario, const uint8_t *armies, const uint8_t *seen,
    const uint8_t *directions, uint8_t *work);
/* 4976:0d65: Back to the game. */
void w2c_closeShowQuestDialog(void);
/* 4976:1520: The quest is done: shows the reward. */
void w2c_openQuestRewardDialog(int16_t kind, int16_t reward, uint8_t *menu_locked, const uint8_t *layout,
    const uint8_t *scenario, const uint8_t *armies);
/* 4976:160e: The reward in words: an item, a place, gold or allies. */
void w2c_drawQuestRewardDetails(int16_t kind, int16_t reward, const uint8_t *scenario, const uint8_t *armies,
    uint8_t *work);
/* 4976:18a1: Selects the stack again, then does what was waiting for the dialog. */
void w2c_closeQuestRewardDialog(uint8_t **selected, uint8_t *group, const uint8_t *callback, uint8_t *work);

#endif
