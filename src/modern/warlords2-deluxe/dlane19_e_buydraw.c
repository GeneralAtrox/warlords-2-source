#include "dlane19_e.h"

#include <string.h>

/* The buy-production dialog's contents (Deluxe 2.2.4, 9d28:0ae0): the title, the side and city line, the gold, the
   four production slots with the chosen one framed, and up to twenty unit types the side can buy with their
   prices. Classic 1.02 draws the same dialog in warlords2-classic/lane6_buy_draw.c. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define GAME_FAR(offset) FAR(0x2ba8, offset)
#define DATA(offset) FAR(0x4573, offset)

enum { TEXT_GROUP = 0x71, PRICE_FORMAT = 0x240f, BANNER_SIZE = 3, FONT = 3 };
enum { SLOT_STEP = 0x28, SLOT_LEFT = 0x1d, SLOT_TOP = 0x124, COLUMN_STEP = 0x78, ROW_STEP = 0x1f, COLUMNS = 4 };

static void draw_slot(const uint8_t *city, int16_t side, int16_t slot, int16_t k)
{
    int16_t left = (int16_t)(k * SLOT_STEP + SLOT_LEFT);
    if (slot != k)
        W2D_CALL(w2d_l19_e_paintRect)((int16_t)(left - 1), SLOT_TOP, (int16_t)(left + 0x25), 0x148);
    int16_t type = (int8_t)city[L19E_TYPES + k];
    if (type >= 0)
        W2D_CALL(w2d_l19_e_drawArmy)(type, side, 0, (int16_t)(k * SLOT_STEP + 0x1f), 0x127, 0, 0, 0, 0,
                                     (int16_t)(side + 2), 0, 0);
    else
        W2D_CALL(w2d_l19_e_drawArmy)(-1, side, 0, (int16_t)(k * SLOT_STEP + 0x1f), 0x127, 0, 0, 0, 0, 1, 0, 0);
    if (slot == k) {
        W2D_CALL(w2d_l19_e_setColor)(1);
        W2D_CALL(w2d_l19_e_drawRect)(left, 0x125, (int16_t)(left + 0x23), 0x147);
        W2D_CALL(w2d_l19_e_setColor)(0x35);
        W2D_CALL(w2d_l19_e_drawRect)((int16_t)(left - 1), SLOT_TOP, (int16_t)(left + 0x22), 0x146);
    }
}

static void draw_heading(const uint8_t *game, int16_t city, int16_t side, int16_t strings, uint8_t *text,
                         uint32_t text_far)
{
    W2D_CALL(w2d_l19_e_setStrv)(1, W2D_CALL(w2d_l19_e_stringText)(strings, TEXT_GROUP, 0));
    W2D_CALL(w2d_l19_e_drawBanner)(side, BANNER_SIZE, 0, 0xf, 0xf);
    W2D_CALL(w2d_l19_e_drawBanner)(side, BANNER_SIZE, 0, 0x1b7, 0xf);
    W2D_CALL(w2d_l19_e_format)(text, W2D_CALL(w2d_l19_e_stringText)(strings, TEXT_GROUP, 1),
                               GAME_FAR(side * L19E_SIDE_SIZE), GAME_FAR(l19e_city(city) + L19E_NAME));
    W2D_CALL(w2d_l19_e_setStrv)(2, text_far);
    W2D_CALL(w2d_l19_e_format)(text, W2D_CALL(w2d_l19_e_stringText)(strings, TEXT_GROUP, 2),
                               (uint16_t)l19e_rd16(game, L19E_GOLD + (int16_t)(side * L19E_SIDE_SIZE)), 0);
    W2D_CALL(w2d_l19_e_setStrv)(4, text_far);
    W2D_CALL(w2d_l19_e_setStrv)(3, W2D_CALL(w2d_l19_e_stringText)(strings, TEXT_GROUP, 3));
}

/* 2.2.4 9d28:0ae0: draws the dialog; a nonzero low byte of `redraw` leaves out the texts. */
void w2d_drawBuyProductionDialog(int16_t redraw, const uint8_t *dialog, const uint8_t *game, const int16_t *side,
                                 const int16_t *slot, const int16_t *strings, const uint8_t *units, uint8_t *text,
                                 uint32_t text_far)
{
    int16_t city_index = l19e_rd16(dialog, L19E_CITY);
    const uint8_t *city = game + l19e_city(city_index);
    int with_texts = (uint8_t)redraw == 0;
    if (with_texts)
        draw_heading(game, city_index, *side, *strings, text, text_far);
    for (int16_t k = 0; k < 4; ++k)
        draw_slot(city, *side, *slot, k);
    W2D_CALL(w2d_l19_e_lockUnits)();
    int16_t listed = 0;
    for (int16_t i = 0; i < L19E_UNITS; ++i) {
        const uint8_t *unit = units + L19E_UNIT_SIZE * i;
        int16_t type = l19e_rd16(unit, 0), cost = l19e_rd16(unit, L19E_UNIT_COST);
        if (cost < 0 || listed >= L19E_LISTED)
            continue;
        int made = 0;
        for (int k = 0; k < 4 && !made; ++k)
            made = (int8_t)city[L19E_TYPES + k] == type;
        int16_t gold = l19e_rd16(game, L19E_GOLD + (int16_t)(*side * L19E_SIDE_SIZE));
        int16_t grey = cost == 0 || gold < cost || made;
        int16_t column = (int16_t)(listed % COLUMNS), row = (int16_t)(listed / COLUMNS);
        W2D_CALL(w2d_l19_e_drawArmy)(type, *side, 0, (int16_t)(column * COLUMN_STEP + 0x19),
                                     (int16_t)(row * ROW_STEP + 0x57), 0, 0, 0, 0, 1, 0, grey);
        if (with_texts) {
            if (cost == 0)
                memcpy(text, "NA", 3);
            else
                W2D_CALL(w2d_l19_e_format)(text, DATA(PRICE_FORMAT), (uint16_t)cost, 0);
            W2D_CALL(w2d_l19_e_drawText)(FONT, (int16_t)(column * COLUMN_STEP + 0x41), (int16_t)(row * ROW_STEP + 0x5d),
                                         text, 0x7f, 0x23, 0x28, 0x20, 0);
        }
        ++listed;
    }
    W2D_CALL(w2d_l19_e_unlockUnits)();
}
