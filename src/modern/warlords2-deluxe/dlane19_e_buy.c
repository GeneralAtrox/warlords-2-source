#include "dlane19_e.h"

#include <stddef.h>

/* The buy-production dialog of Deluxe 2.2.4 (segment 9d28, dialog 0x0f): a city buys a unit type into one of its
   four production slots. Its handlers are reached through the overlay stubs 5472:00a7 (event), 00ac (legal),
   00b1 (cursor), 00b6 (pre/post) and 00bb (draw). Classic 1.02 has the dialog in warlords2-classic/lane6_buy*.c. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x4472, offset)

enum { DIALOG = 0x0f, SLOTS = 4, SLOT_AREA = 0x1d, CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_PRESS = 0x0b, EVENT_HELP = 0x12, KEY_CAPTURE = 0xf1, BUTTON_DONE = 1 };
enum { NOTICE_PRODUCTION = 4, LAST_UNIT_AREA = 0x1c };

static int16_t gold_of(const uint8_t *game, int16_t side)
{
    return l19e_rd16(game, L19E_GOLD + (int16_t)(side * L19E_SIDE_SIZE));
}

/* Whether the city already makes the unit type `type` in one of its slots. */
static int city_makes(const uint8_t *city, int16_t type)
{
    for (int k = 0; k < SLOTS; ++k)
        if ((int8_t)city[L19E_TYPES + k] == type)
            return 1;
    return 0;
}

/* 2.2.4 9d28:07c7: opens the dialog on the slot after the last filled one (3 down to 0). */
void w2d_openBuyProductionDialog(const uint8_t *dialog, const uint8_t *game, int16_t *slot)
{
    const uint8_t *city = game + l19e_city(l19e_rd16(dialog, L19E_CITY));
    int16_t k = 3;
    while (k != 0 && !((int8_t)city[L19E_TYPES + k] < 0 && (int8_t)city[L19E_TYPES + k - 1] >= 0))
        --k;
    *slot = k;
    W2D_CALL(w2d_l19_e_openDialog)(DIALOG, HANDLER(0xb6), HANDLER(0xbb), HANDLER(0xa7), HANDLER(0xac),
                                   HANDLER(0xb1));
    W2D_CALL(w2d_l19_e_drawBuy)(0);
    W2D_CALL(w2d_l19_e_notifyView)();
}

/* 2.2.4 9d28:0845: the legal handler. The slot areas are up when the fourth slot is filled; a listed unit is down
   when the city makes it already, it costs nothing or more than the side's gold. */
void w2d_buyProductionLegal(const uint8_t *dialog, const uint8_t *game, const int16_t *side, const uint8_t *units)
{
    const uint8_t *city = game + l19e_city(l19e_rd16(dialog, L19E_CITY));
    W2D_CALL(w2d_l19_e_lockUnits)();
    for (int16_t k = 0; k < SLOTS; ++k) {
        if ((int8_t)city[L19E_TYPES + 3] >= 0)
            W2D_CALL(w2d_l19_e_enableArea)((int16_t)(k + SLOT_AREA));
        else
            W2D_CALL(w2d_l19_e_disableArea)((int16_t)(k + SLOT_AREA));
    }
    int16_t listed = 0;
    for (int16_t i = 0; i < L19E_UNITS; ++i) {
        const uint8_t *unit = units + L19E_UNIT_SIZE * i;
        int16_t cost = l19e_rd16(unit, L19E_UNIT_COST);
        if (cost < 0 || listed >= L19E_LISTED)
            continue;
        if (city_makes(city, l19e_rd16(unit, 0)))
            W2D_CALL(w2d_l19_e_disableArea)((int16_t)(listed + 1));
        else if (cost == 0 || gold_of(game, *side) < cost)
            W2D_CALL(w2d_l19_e_disableArea)((int16_t)(listed + 1));
        else
            W2D_CALL(w2d_l19_e_enableArea)((int16_t)(listed + 1));
        ++listed;
    }
    W2D_CALL(w2d_l19_e_unlockUnits)();
    W2D_CALL(w2d_l19_e_setButton)(1, 0);
    W2D_CALL(w2d_l19_e_refresh)();
}

/* 2.2.4 9d28:0969: the event handler (table 9d28:0a72). Event words: type, message, ..., +6 a long (2: the right
   button), +0x0e x, +0x10 y. */
int16_t w2d_buyProductionEvent(int16_t *event)
{
    int16_t message = event[1], area;
    switch (event[0]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l19_e_screenCapture)();
        break;
    case EVENT_BUTTON:
        if (message == BUTTON_DONE)
            W2D_CALL(w2d_l19_e_closeBuy)();
        break;
    case EVENT_PRESS:
        if (((uint32_t)(uint16_t)event[3] | (uint32_t)(uint16_t)event[4] << 16) == 2) {
            event[0] = EVENT_HELP;
            return w2d_buyProductionEvent(event);
        }
        area = W2D_CALL(w2d_l19_e_areaAt)(event[7], event[8]);
        if (area >= 1 && area <= LAST_UNIT_AREA)
            W2D_CALL(w2d_l19_e_purchase)((int16_t)(area - 1));
        else
            W2D_CALL(w2d_l19_e_selectSlot)((int16_t)(area - SLOT_AREA));
        break;
    case EVENT_HELP:
        area = W2D_CALL(w2d_l19_e_areaAt)(event[7], event[8]);
        if (area >= 1 && area <= LAST_UNIT_AREA)
            W2D_CALL(w2d_l19_e_unitPopup)((int16_t)(area - 1), event[7], event[8]);
        else
            W2D_CALL(w2d_l19_e_viewHelp)(DIALOG, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 9d28:0a82: the cursor handler, the pointer. */
void w2d_buyProductionCursor(void)
{
    W2D_CALL(w2d_l19_e_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 9d28:0a8f: the pre/post handler (jump table 9d28:0abb for phases 1..16). */
void w2d_buyProductionPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED)
        W2D_CALL(w2d_l19_e_dropShadow)(DIALOG);
    else if (phase == PHASE_ON_TOP)
        W2D_CALL(w2d_l19_e_notifyView)();
}

/* 2.2.4 9d28:0adb: the draw handler, empty. */
void w2d_buyProductionDraw(void)
{
}

/* 2.2.4 9d28:0e5b: done; the city's choices are ranked and sent, and the city dialog goes back to building. */
void w2d_closeBuyProductionDialog(const uint8_t *dialog, const uint8_t *game)
{
    int16_t city = l19e_rd16(dialog, L19E_CITY);
    W2D_CALL(w2d_l19_e_sortProduction)(city);
    W2D_CALL(w2d_l19_e_updateCity)(city);
    W2D_CALL(w2d_l19_e_cityNotice)(l19e_rd16(game, L19E_SIDE_TO_MOVE), city, NOTICE_PRODUCTION);
    W2D_CALL(w2d_l19_e_closeDialog)();
    W2D_CALL(w2d_l19_e_buildMode)();
}

/* The unit record of the choice-th listed unit; the choice itself when the list is shorter. */
static int16_t listed_unit(const uint8_t *units, int16_t choice)
{
    int16_t listed = 0;
    for (int16_t i = 0; i < L19E_UNITS; ++i) {
        if (l19e_rd16(units, L19E_UNIT_SIZE * i + L19E_UNIT_COST) < 0 || listed >= L19E_LISTED)
            continue;
        if (listed == choice)
            return i;
        ++listed;
    }
    return choice;
}

/* 2.2.4 9d28:0e96: buys the choice-th listed unit into the chosen slot. */
void w2d_purchaseCityProductionType(int16_t choice, const uint8_t *dialog, uint8_t *game, const int16_t *side,
                                    int16_t *slot, const uint8_t *units)
{
    W2D_CALL(w2d_l19_e_lockUnits)();
    int16_t index = listed_unit(units, choice);
    int16_t city_index = l19e_rd16(dialog, L19E_CITY);
    uint8_t *city = game + l19e_city(city_index);
    const uint8_t *unit = units + L19E_UNIT_SIZE * index;
    int16_t previous = (int8_t)city[L19E_BUILD];
    city[L19E_TYPES + *slot] = unit[0];
    city[L19E_TURNS + *slot] = unit[L19E_UNIT_TURNS];
    city[L19E_UPKEEPS + *slot] = unit[L19E_UNIT_UPKEEP];
    city[L19E_STRENGTHS + *slot] = unit[L19E_UNIT_STRENGTH];
    city[L19E_MOVES + *slot] = unit[L19E_UNIT_MOVES];
    city[L19E_LEVEL] = (uint8_t)W2D_CALL(w2d_l19_e_productionLevel)(city_index);
    int32_t gold = L19E_GOLD + (int16_t)(*side * L19E_SIDE_SIZE);
    l19e_wr16(game, gold, (int16_t)(l19e_rd16(game, gold) - l19e_rd16(unit, L19E_UNIT_COST)));
    W2D_CALL(w2d_l19_e_unlockUnits)();
    if ((int8_t)city[L19E_LEFT] > 0 && !city_makes(city, previous)) {
        city[L19E_LEFT] = 0;
        l19e_wr16(city, L19E_VECTOR, 0);
        l19e_wr16(city, L19E_VECTOR_X, -1);
        l19e_wr16(city, L19E_VECTOR_Y, -1);
        city[L19E_BUILD] = 0xff;
    }
    city[L19E_BUILD] = city[L19E_TYPES + *slot];
    city[L19E_LEFT] = city[L19E_TURNS + *slot];
    if (*slot < 3 && (int8_t)city[L19E_TYPES + *slot + 1] < 0)
        ++*slot;
    W2D_CALL(w2d_l19_e_drawBuy)(0);
    W2D_CALL(w2d_l19_e_notifyView)();
    W2D_CALL(w2d_l19_e_updateCity)(city_index);
    W2D_CALL(w2d_l19_e_sendSide)(*side);
}

/* 2.2.4 9d28:1121: picks a slot and redraws the dialog without its texts. */
void w2d_selectBuyProductionSlot(int16_t choice, int16_t *slot)
{
    *slot = choice;
    W2D_CALL(w2d_l19_e_drawBuy)(1);
    W2D_CALL(w2d_l19_e_notifyView)();
}

/* 2.2.4 9d28:12d6: the pair of the unit table loader 9d28:1138, empty. */
void w2d_unlockArmyTypeTable(void)
{
}

/* 2.2.4 9d28:12db: forgets the unit table, so 9d28:1138 reads it again. */
void w2d_resetArmyTypeTable(uint8_t **units)
{
    *units = NULL;
}
