#ifndef WARLORDS2_DELUXE_DLANE19_E_H
#define WARLORDS2_DELUXE_DLANE19_E_H

#include <stdint.h>

#include "dlane19_e_calls.h"

/* Lane 19 group e (research/check-specs-deluxe-lane19e.tsv): segment 9d28 of Deluxe 2.2.4, the city dialog's
   vectoring handlers and the buy-production dialog (0x0f). Each routine takes the original's globals as blocks in
   the original byte layout; the original callees are bound through dlane19_e_calls.c. dialog is the city dialog
   block ds:0xf10 (mode, vectoring step, show-all, city), game the game-state segment 3ba8, keyboard the BIOS shift
   flags 0000:0417, side the side ds:0x783b, slot the chosen slot ds:0x240a, strings the text file handle ds:0x00af,
   units the unit table ds:0x2406 points at. frame and text are the original's stack locals that it passes on by
   address (b200:fdxx), so both sides keep them in the same place. */

/* dlane19_e_vector.c */
void w2d_vectorCityToStandard(const uint8_t *dialog, uint8_t *game);
void w2d_citiesVectoringTo(int16_t target, uint8_t *list, uint8_t *count, const uint8_t *game);
void w2d_handleCityDeliveryClick(int16_t x, int16_t y, int16_t button, const uint8_t *dialog, uint8_t *game,
                                 const uint8_t *keyboard, uint8_t *frame);
void w2d_handleVectorModeButton(int16_t button, uint8_t *dialog, uint8_t *frame);
void w2d_handleVectorMapClick(int16_t x, int16_t y, int16_t button, uint8_t *dialog, uint8_t *game,
                              const uint8_t *keyboard, uint8_t *frame);
void w2d_drawCityVectorStrategicMap(const uint8_t *dialog);

/* dlane19_e_buy.c */
void w2d_openBuyProductionDialog(const uint8_t *dialog, const uint8_t *game, int16_t *slot);
void w2d_buyProductionLegal(const uint8_t *dialog, const uint8_t *game, const int16_t *side, const uint8_t *units);
int16_t w2d_buyProductionEvent(int16_t *event);
void w2d_buyProductionCursor(void);
void w2d_buyProductionPrePost(int16_t phase);
void w2d_buyProductionDraw(void);
void w2d_closeBuyProductionDialog(const uint8_t *dialog, const uint8_t *game);
void w2d_purchaseCityProductionType(int16_t choice, const uint8_t *dialog, uint8_t *game, const int16_t *side,
                                    int16_t *slot, const uint8_t *units);
void w2d_selectBuyProductionSlot(int16_t choice, int16_t *slot);
void w2d_unlockArmyTypeTable(void);
void w2d_resetArmyTypeTable(uint8_t **units);

/* dlane19_e_buydraw.c */
void w2d_drawBuyProductionDialog(int16_t redraw, const uint8_t *dialog, const uint8_t *game, const int16_t *side,
                                 const int16_t *slot, const int16_t *strings, const uint8_t *units, uint8_t *text,
                                 uint32_t text_far);

/* Shared layout (dlane19_e_*.c). */
enum {
    L19E_MODE = 0, L19E_STEP = 2, L19E_ALL = 4, L19E_CITY = 6,         /* dialog ds:0xf10 */
    L19E_SIDE_TO_MOVE = 0x110, L19E_GOLD = 0x185, L19E_SIDE_SIZE = 0x14, /* game 3ba8 */
    L19E_CITY_COUNT = 0x157b, L19E_CITIES = 0x157d, L19E_CITY_SIZE = 0x41,
    L19E_X = 0, L19E_Y = 2, L19E_NAME = 4, L19E_LEVEL = 0x14, L19E_OWNER = 0x15, L19E_TYPES = 0x16,
    L19E_TURNS = 0x1a, L19E_STRENGTHS = 0x1e, L19E_MOVES = 0x22, L19E_UPKEEPS = 0x26, L19E_BUILD = 0x2c,
    L19E_LEFT = 0x2d, L19E_VECTOR = 0x31, L19E_VECTOR_X = 0x33, L19E_VECTOR_Y = 0x35,
    L19E_UNIT_SIZE = 62, L19E_UNITS = 28, L19E_LISTED = 20,             /* unit records ds:0x2406 */
    L19E_UNIT_STRENGTH = 0x16, L19E_UNIT_TURNS = 0x18, L19E_UNIT_UPKEEP = 0x1a, L19E_UNIT_MOVES = 0x1c,
    L19E_UNIT_COST = 0x1e
};

static inline int16_t l19e_rd16(const uint8_t *block, int32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static inline void l19e_wr16(uint8_t *block, int32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The 65-byte city record; the original indexes with a 16-bit product. */
static inline int32_t l19e_city(int16_t index)
{
    return L19E_CITIES + (int16_t)(index * L19E_CITY_SIZE);
}

#endif
