#include "lane6_buy_draw.h"
#include "lane6_bv_local.h"

#include <string.h>

/* The buy-production dialog's drawing and buying (7087, WARLORD2.EXE 1.02). W3 0.10b: War3/Buyprod.cpp. */

/* The table of the types is locked first (armytype_lock) and unlocked last (armytype_unlock). */
static const uint8_t *lockTable(uint8_t **table, uint8_t **pointer)
{
    *pointer = *table;
    return *pointer;
}

static const uint8_t *record(const uint8_t *types, int index)
{
    return types + L6BV_RECORD * index;
}

static int isForSale(const uint8_t *types, int index)
{
    return l6_word(record(types, index), L6BV_COST) >= 0;
}

/* The type the city holds in one of its slots is told by the first byte of its record. */
static int cityHolds(const uint8_t *city, const uint8_t *rec)
{
    int slot;
    for (slot = 0; slot < L6BV_SLOTS; ++slot)
        if ((int8_t)city[L6_CITY_TYPES + slot] == l6_word(rec, 0)) break;
    return slot < L6BV_SLOTS;
}

void w2c_getBuyableArmyTypesForCity(int16_t draw, int16_t n, uint8_t **table, uint8_t **pointer)
{
    const uint8_t *types = lockTable(table, pointer);
    int found = n;
    int count = 0;
    for (int index = 0; index < L6BV_RECORDS; ++index) {
        if (!isForSale(types, index)) continue;
        if (count == n) {
            found = index;
            break;
        }
        ++count;
    }
    if (draw != 0) {
        uint32_t mouse;
        const uint8_t *rec = record(types, found);
        W2C_CALL(w2c_l6BvMouse)(&mouse);
        W2C_CALL(w2c_l6BvArmyInfo)(l6_word(rec, 0), l6_word(rec, 0x18), l6_word(rec, 0x16), l6_word(rec, 0x1a),
                                   l6_word(rec, 0x1c), mouse);
    }
}

void w2c_setBuyProductionLooks(const uint8_t *state, const uint8_t *cities, const uint8_t *side,
                               const uint8_t *sides, uint8_t **table, uint8_t **pointer)
{
    const uint8_t *types = lockTable(table, pointer);
    const uint8_t *city = l6bv_city(cities, l6_word(state, L6_CD_CITY));
    int shown = 0;
    W2C_CALL(w2c_l6SetLook)(0x18c, 1);
    for (int slot = 0; slot < L6BV_SLOTS; ++slot)
        W2C_CALL(w2c_l6SetLook)((int16_t)(0x18d + slot), (int8_t)city[L6_CITY_TYPES + 3] < 0 ? 2 : 1);
    for (int index = 0; index < L6BV_RECORDS; ++index) {
        const uint8_t *rec = record(types, index);
        if (!isForSale(types, index)) continue;
        if (cityHolds(city, rec))
            W2C_CALL(w2c_l6SetLook)((int16_t)(0x191 + shown), 2);
        else
            W2C_CALL(w2c_l6SetLook)((int16_t)(0x191 + shown), l6_word(sides, 20 * l6_word(side, 0)) < l6_word(rec, L6BV_COST) ? 2 : 1);
        ++shown;
    }
}

/* Buys the n-th type for sale into the chosen slot. A bought type that is no longer among the orders ends
   the city's delivery. */
void w2c_purchaseCityProductionType(int16_t n, uint8_t *state, uint8_t *cities, const uint8_t *side, uint8_t *sides,
                                    const uint8_t *sideTypes, uint8_t **table, uint8_t **pointer)
{
    const uint8_t *types = lockTable(table, pointer);
    uint8_t *city = cities + 65 * l6_word(state, L6_CD_CITY);
    int slot = l6_word(state, L6_CD_SLOT);
    int found = n;
    int count = 0;
    for (int index = 0; index < L6BV_RECORDS; ++index) {
        if (!isForSale(types, index)) continue;
        if (count == n) {
            found = index;
            break;
        }
        ++count;
    }
    const uint8_t *rec = record(types, found);
    int8_t delivering = (int8_t)city[0x2c];
    city[L6_CITY_TYPES + slot] = rec[0];
    city[0x1a + slot] = rec[0x18];
    city[0x26 + slot] = rec[0x1a];
    city[0x1e + slot] = rec[0x16];
    city[0x22 + slot] = rec[0x1c];
    city[L6BV_CITY_DEFENCE] = (uint8_t)W2C_CALL(w2c_l6BvDefence)(l6_word(state, L6_CD_CITY));
    l6_put(sides, 20 * l6_word(side, 0), l6_word(sides, 20 * l6_word(side, 0)) - l6_word(rec, L6BV_COST));
    if ((int8_t)city[0x2d] > 0) {
        int held = 0;
        for (int i = 0; i < L6BV_SLOTS; ++i)
            if ((int8_t)city[L6_CITY_TYPES + i] == delivering) {
                held = 1;
                break;
            }
        if (!held) {
            city[0x2d] = 0;
            l6_put(city, 0x31, 0);
            l6_put(city, 0x33, 0xffff);
            l6_put(city, 0x35, 0xffff);
            city[0x2c] = 0xff;
        }
    }
    slot = l6_word(state, L6_CD_SLOT);
    if (slot < 3 && (int8_t)city[L6_CITY_TYPES + 1 + slot] < 0) l6_put(state, L6_CD_SLOT, slot + 1);
    if (l6_word(sideTypes, 2 * l6_word(side, 0)) == 0) {
        W2C_CALL(w2c_l6BuyDraw)(0);
        W2C_CALL(w2c_l6BuyLooks)();
    }
}

typedef union {
    uint64_t whole;
    int16_t word[4];
} Rect;

static void drawSlotBox(int slot, int selected)
{
    Rect box;
    W2C_CALL(w2c_l6BvRect)(&box.whole, (int16_t)(slot * 0x28 + 0x66), 0x170, 0x25, 0x23);
    W2C_CALL(w2c_l6Pen)(selected ? 0 : 3);
    W2C_CALL(w2c_l6Frame)(&box.whole);
    --box.word[0];
    --box.word[1];
    if (selected) W2C_CALL(w2c_l6Pen)(9);
    W2C_CALL(w2c_l6Frame)(&box.whole);
}

/* The four slots: the type the city holds in each (or none, -1), the side's colour and a box that is lit for
   the chosen one. */
static void drawSlots(const uint8_t *city, int side, int chosen)
{
    for (int slot = 0; slot < L6BV_SLOTS; ++slot) {
        int8_t type = (int8_t)city[L6_CITY_TYPES + slot];
        int16_t y = (int16_t)(slot * 0x28 + 0x68);
        if (type >= 0)
            W2C_CALL(w2c_l6ArmySprite)(type, (int16_t)side, L6_DS(0x342a), y, 0x172, 0, 0, 0, 0, (int16_t)(side + 2), 0, 0);
        else
            W2C_CALL(w2c_l6ArmySprite)(-1, (int16_t)side, L6_DS(0x342a), y, 0x172, 0, 0, 0, 0, 1, 0, 0);
        drawSlotBox(slot, chosen == slot);
    }
}

/* The types for sale as pictures in rows of four, dimmed when the city holds one or the gold is short; the first
   drawing adds their costs. */
static void drawTypes(int draw, const uint8_t *types, const uint8_t *city, int side, int gold, uint8_t *text)
{
    int place = 0;
    W2C_CALL(w2c_l6Font)(2, 0xf, 0, 3);
    for (int index = 0; index < L6BV_RECORDS; ++index) {
        const uint8_t *rec = record(types, index);
        if (!isForSale(types, index)) continue;
        int dim = gold < l6_word(rec, L6BV_COST) || cityHolds(city, rec);
        W2C_CALL(w2c_l6ArmySprite)(l6_word(rec, 0), (int16_t)side, L6_DS(0x342a), (int16_t)(place % 4 * 0x78 + 0x58),
                                   (int16_t)(place / 4 * 0x1f + 0x88), 0, 0, 0, 0, 1, 0, (int16_t)dim);
        if (draw == 0) {
            W2C_CALL(w2c_l6FormatWord)(text, L6_DS(0xe8c), l6_word(rec, L6BV_COST));
            W2C_CALL(w2c_l6TextAtOwn)((int16_t)(place % 4 * 0x78 + 0x80), (int16_t)(place / 4 * 0x1f + 0x8e), text);
        }
        ++place;
    }
}

void w2c_drawBuyProductionDialog(int16_t draw, const uint8_t *state, const uint8_t *cities, const uint8_t *side,
                                 const uint8_t *sides, const uint8_t *names, uint8_t **table, uint8_t **pointer, uint8_t *text)
{
    int current = l6_word(side, 0);
    int cityIndex = l6_word(state, L6_CD_CITY);
    int gold = l6_word(sides, 20 * current);
    const uint8_t *city = l6bv_city(cities, cityIndex);
    W2C_CALL(w2c_l6MouseHide)();
    if (draw == 0) {
        W2C_CALL(w2c_l6Font)(1, 0xf, 0, 3);
        W2C_CALL(w2c_l6TextCentred)(0x140, 0x40, W2C_CALL(w2c_l6Text)(0x70, 0));
        W2C_CALL(w2c_l6Shield)((int16_t)current, 0, L6_DS(0x342a), 0x58, 0x40);
        W2C_CALL(w2c_l6Shield)((int16_t)current, 0, L6_DS(0x342a), 0x200, 0x40);
        W2C_CALL(w2c_l6Font)(2, 0xf, 0, 3);
        W2C_CALL(w2c_l6BvFormatTwo)(text, W2C_CALL(w2c_l6Text)(0x70, 1), names + 20 * current,
                                     city + L6_CITY_NAME);
        W2C_CALL(w2c_l6TextCentredOwn)(0x140, 0x68, text);
        W2C_CALL(w2c_l6RestoreArea)(0xc4, 0x131, 0x98, 0x14);
        W2C_CALL(w2c_l6Font)(2, 0xf, 0, 3);
        W2C_CALL(w2c_l6FormatWord)(text, W2C_CALL(w2c_l6Text)(0x70, 2), (int16_t)gold);
        W2C_CALL(w2c_l6TextCentredOwn)(0x160, 0x16d, text);
        W2C_CALL(w2c_l6TextCentred)(0xb0, 0x15c, W2C_CALL(w2c_l6Text)(0x70, 3));
    }
    drawSlots(city, current, l6_word(state, L6_CD_SLOT));
    drawTypes(draw, lockTable(table, pointer), city, current, gold, text);
    memset(text, 0, 0x5a); /* the scratch line is the original's stack: nothing of it is left behind */
    W2C_CALL(w2c_l6MouseShow)();
}
