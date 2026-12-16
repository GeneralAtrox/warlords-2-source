#ifndef WARLORDS2_CLASSIC_LANE8_B_CALLS_H
#define WARLORDS2_CLASSIC_LANE8_B_CALLS_H

#include <stdint.h>

#include "block_hooks.h"
#include "lane4_calls.h"
#include "pilot_ab7.h"

/* Lane 8 batch b: the captured-city choice and its results (63fa), a unit slot of the city dialog (54e0) and the
 * strategic map's view box (8961), WARLORD2.EXE 1.02, in block form. Globals are blocks with the original byte
 * layout; the other original routines are reached through the Lane 4 hooks (lane4_calls.h), the city dialog
 * through Lane 3's hook (pilot_ab7.h) and the ones below. */

W2C_CALLEE(int16_t, w2c_l8bSackValue, (int16_t a));  /* 63fa:07d0 city_sack_value */
W2C_CALLEE(int16_t, w2c_l8bPillageValue, (int16_t a));  /* 63fa:0834 city_pillage_value */
/* 4976:1ded quest_check: nonzero when a quest ends there */
W2C_CALLEE(int16_t, w2c_l8bCheckQuest, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e));
W2C_CALLEE(void, w2c_l8bArmyTypeRecord, (int16_t a, uint8_t *b));  /* 7087:14ac armytype_lookup, 62 bytes */
W2C_CALLEE(void, w2c_l8bAllocViewBoxSave, (void));  /* 8961:0000 the view box's save picture */

/* 63fa:0000: the Occupy / Pillage / Sack / Raze choice. capture is ds:0xa3a (side, city, open), layout ds:0xa40
 * (five text places), help_shown ds:0xa54, state 3c04:0x110 (side, quests on at +0xe, help at +0x1e), quests
 * 3c04:0x1103 (12 bytes a side), selected ds:0x5e5e (the selected army's far address); work holds two lines. */
void w2c_openCityCaptureDialogBlock(uint32_t title, uint32_t name, int16_t side, int16_t city, uint8_t *capture,
                                    const uint8_t *layout, uint8_t *menu_locked, uint8_t *help_shown,
                                    const uint8_t *state, const uint8_t *quests, const uint8_t *selected,
                                    uint8_t *work);
/* 63fa:03fe: Occupy. capture_open is ds:0xa3e, selected_city ds:0xa3c, cities 3c04:0x157d (65 bytes each). */
void w2c_occupyCapturedCity(uint8_t *capture_open, const uint8_t *selected_city, const uint8_t *cities);
/* 63fa:043a: the captured city's dialog at its production. */
void w2c_openCapturedCityProduction(const uint8_t *selected_city, const uint8_t *cities);
/* 63fa:0508: what a pillage (kind 0) or sack (1) took. loot is ds:0x410e: values, gold, units left, units taken,
 * their types; side is 3c04:0x110; work holds a unit record (62 bytes) and a line after it. */
void w2c_showCityLootReport(int16_t kind, const uint8_t *selected_city, const uint8_t *cities, const uint8_t *loot,
                            const uint8_t *side, uint8_t *work);
/* 54e0:0000: a unit slot of the city dialog. layout is ds:0x5fe: the frame's rectangle, then the texts' x at +0xc. */
void w2c_drawCityArmySlotStrip(int32_t port, int16_t x, int16_t y, int16_t type, int16_t show, int16_t turns,
                               int16_t cost, int16_t strength, int16_t moves, const uint8_t *layout, uint8_t *work);
/* 8961:0227: glides the view box to tile x, y. box is ds:0x2f4a (the picture under the box), at ds:0x67d0 (where
 * the box is), view 3c04:0x175 (the view: top, left, bottom, right, then the tile). */
void w2c_moveStrategicViewBox(int16_t x, int16_t y, uint8_t *box, uint8_t *at, uint8_t *view);

#endif
