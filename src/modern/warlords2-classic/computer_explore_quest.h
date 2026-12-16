#ifndef WARLORDS2_CLASSIC_COMPUTER_EXPLORE_QUEST_H
#define WARLORDS2_CLASSIC_COMPUTER_EXPLORE_QUEST_H
#include <stdint.h>

/* Lane 2, worker d: block forms of the computer's explore, special-task and quest-city orders and of the group
   disbanding in Warlords II Classic 1.02. Globals are passed as blocks with the original byte layout; original
   callees follow block_hooks.h. `armies` is the block at 2e1d:0x8880 (22-byte records), `cities` the block at
   3c04:0x157b (word count, then 0x41-byte records), `armyCount` the word at 3c04:0x181, `side` the current-side
   word at 3c04:0x110 and `ai` the block the far pointer at ds:0x40ee points at. `list` stands for the original's
   eight-word stack array: callers pass a zeroed 16-byte scratch block, and the functions leave it zero. */

/* 1.02 5ca7:10a1: redraws the board (8611:006c) when the view shows x, y, unless the side is a computer player
   (3c04:0xd0) that is not observed (3c04:0x147). */
void w2c_centerOnObservedAiMove(int16_t x, int16_t y, const uint8_t *side, const uint8_t *observe,
                                const uint8_t *types, const uint8_t *view);
/* 1.02 5ca7:0000: disbands every army of the selected group (far pointers at ds:0x5e3e, hero and leader after). */
void w2c_disbandCurrentGroup(int16_t redraw, uint8_t *group, const uint8_t *armyCount, const uint8_t *armies);
/* 1.02 5ca7:00ca: disbands every army of an eight-word list (-1 for none). */
void w2c_disbandGroup(const int16_t *list, int16_t redraw, const uint8_t *armies);
/* 1.02 5ad0:10e3 (ai_phase_specials): sends the hero party in each flagged city of the side on its way. */
void w2c_aiSpecialTasksPhase(int16_t *list, const uint8_t *side, const uint8_t *cities, uint8_t *ai);
/* 1.02 5ad0:0458 (ai_phase_move_explore): moves the side's flagged heroes and their parties on. */
void w2c_aiExplorePhase(int16_t *list, const uint8_t *side, const uint8_t *armyCount, uint8_t *armies);
/* 1.02 6087:0cf3: sends the hero heroes[slot] to its quest city; 1 when it was sent. */
int16_t w2c_issueComputerQuestCityOrder(int16_t slot, const int16_t *heroes, int16_t *list, const uint8_t *side,
                                        const uint8_t *quests, const uint8_t *cities, const uint8_t *ai,
                                        const uint8_t *armies, const uint8_t *scan, uint8_t *text,
                                        const uint8_t *format, uint8_t **leader);
#endif
