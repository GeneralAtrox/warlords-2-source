#ifndef WARLORDS2_DELUXE_DLANE14_D_H
#define WARLORDS2_DELUXE_DLANE14_D_H

#include <stdint.h>

#include "dlane14_d_calls.h"

/* Lane 14 group d: new C for the battle helpers of overlay 8360 and the class-cost reset 7d09:006a
   (W2.EXE 2.2.4), proven by research/check-specs-deluxe-lane14d.tsv. The DOS memory they use comes in
   as blocks with the original byte layout; the original routines they call are bound in dlane14_d_calls.c. */

static __inline int16_t d14_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void d14_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

#define D14_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

/* Offsets in the game-state segment 3ba8. */
enum { D14_SIDE_NAMES = 0, D14_NAME_SIZE = 20, D14_LEVELS = 0xd0, D14_SIDE = 0x110, D14_HIDDEN = 0x124,
       D14_ODDS_SHOWN = 0x12c, D14_ACTIVE = 0x137, D14_DIPLOMACY_GAME = 0x159, D14_VIEW_Y = 0x175,
       D14_VIEW_X = 0x177, D14_CENTRE_X = 0x17d, D14_CENTRE_Y = 0x17f, D14_HERO_NAMES = 0x223,
       D14_RELATIONS = 0x153b, D14_MAP_WIDTH = 112, D14_HERO = 28 };

/* dlane14_d_view.c */
void w2d_showBattleMessage(const uint8_t *text, const uint8_t *enabled, const uint8_t *state);
void w2d_showBattleView(int16_t x, int16_t y, const uint8_t *state, const uint8_t *network,
                        const uint8_t *observer, const uint8_t *seen);
void w2d_markBattleSquare(int16_t x, int16_t y, const uint8_t *state);
void w2d_refreshAfterBattle(void);

/* dlane14_d_odds.c */
int16_t w2d_countBattleWins(int16_t x, int16_t y, const uint8_t *result);
void w2d_showBattleOdds(int16_t x, int16_t y, const uint8_t *state, const uint8_t *strings,
                        const uint8_t *result);
void w2d_battleOddsPhase(int16_t command);
void w2d_battleOddsDraw(void);
int16_t w2d_battleOddsEvent(const uint8_t *event);
void w2d_battleOddsLegal(void);
void w2d_battleOddsCursor(void);

/* dlane14_d_war.c */
void w2d_declareWarOnAttack(const uint8_t *target_y, const uint8_t *target_x, const uint8_t *tiles,
                            uint8_t *state, const uint8_t *strings, const uint8_t *text);
void w2d_sendEncounterRecord(const uint8_t *battle, const uint8_t *armies, const uint8_t *state, uint8_t *record);
void w2d_sendEncounterRecordBlocks(const uint8_t *battle, const uint8_t *armies, const uint8_t *state,
                                   uint8_t *scratch);
void w2d_resetClassCosts(const uint8_t *defaults, uint8_t *costs);

#endif
