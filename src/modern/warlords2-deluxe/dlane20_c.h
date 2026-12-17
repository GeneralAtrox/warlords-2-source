#ifndef WARLORDS2_DELUXE_DLANE20_C_H
#define WARLORDS2_DELUXE_DLANE20_C_H

#include <stdint.h>

#include "dlane20_c_calls.h"

/* Lane 20 group c: the quest dialog of Deluxe 2.2.4 (overlay segment 9fbe, dialog 0x1a) and the test of whether
   a side may be a quest's enemy. Blocks are the original's: the game state (segment 3ba8), the army records
   (2dc1:0x8880, 22 bytes each), data-segment words, and the original's stack frame where it hands one to a callee. */

#define L20C_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

enum {
    L20C_GAME_SEGMENT = 0x3ba8, L20C_ARMY_SEGMENT = 0x2dc1, L20C_DATA_SEGMENT = 0x4573, L20C_ARMY_BANK = 0x8880,
    L20C_QUESTS = 0x1103, L20C_QUEST_SIZE = 12, L20C_QUEST_ACTIVE = 0, L20C_QUEST_TYPE = 2, L20C_QUEST_HERO = 4,
    L20C_QUEST_TARGET = 6, L20C_QUEST_AMOUNT = 8, L20C_QUEST_COUNT = 10,
    L20C_ARMY_SIZE = 22, L20C_ARMY_X = 0, L20C_ARMY_Y = 2, L20C_ARMY_TYPE = 4, L20C_ARMY_OWNER = 5,
    L20C_ARMY_HERO = 10, L20C_HERO_TYPE = 0x1c
};

static inline int16_t l20c_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

void w2d_openQuestDialog(const uint8_t *game, const uint8_t *armies, const int16_t *viewer, const int16_t *strings,
                         uint8_t *picking);
void w2d_drawQuestDialog(uint8_t *game, const uint8_t *armies, const int16_t *viewer, const int16_t *strings,
                         const uint8_t *directions, const uint8_t *tiles, uint8_t *text, uint8_t *spot,
                         uint32_t text_far);
void w2d_questDialogLegal(void);
int16_t w2d_questDialogEvent(const int16_t *event, const uint8_t *picking);
void w2d_questDialogCursor(void);
void w2d_questDialogPrePost(int16_t phase);
void w2d_questDialogDraw(void);
int16_t w2d_isQuestEnemySide(int16_t side, const uint8_t *game, uint8_t *count, uint8_t *order, uint8_t *slots);

#endif
