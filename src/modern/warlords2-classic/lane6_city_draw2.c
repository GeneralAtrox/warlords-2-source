#include "lane6_cd_local.h"

/* The city dialog's draw (7204:06de), modes 2 (production) and 3 (vectoring). W3 0.10b: War3/Prodcty.cpp
 * draw_prodcty and War3/Vector.cpp. */

/* The army in production and its turns left with the format (STRING group 1, or ds:0xfc4 when group is 0); -1 and
 * the layout's empty text at empty when there is none. */
static int16_t in_production(const L6cdView *v, uint8_t *text, int16_t group, int empty)
{
    int16_t turns = l6cd_byte(v, L6CD_TURNS);
    if (turns <= 0) {
        l6cd_copy(text, v->layout + (empty - L6CD_LAYOUT));
        return -1;
    }
    uint32_t format = group ? W2C_CALL(w2c_l6Text)(group, 1) : L6_DS(0xfc4);
    W2C_CALL(w2c_l6FormatWord)(text, format, turns);
    return l6cd_byte(v, L6CD_BUILDING);
}

/* Mode 2: the capital's shield, the production with its destination, the four types the city can make and the
 * chosen one's details. */
void l6cd_production(const L6cdView *v)
{
    uint8_t *text = v->work + L6CD_TEXT, *where = v->work + L6CD_TEXT2;
    l6cd_heading(v);
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    int vectoring = l6_word(v->city, L6_CITY_VECTORING) != 0;
    int16_t target = 0;
    if (vectoring)
        target = W2C_CALL(w2c_l6CdCityAt)(l6_word(v->city, L6_CITY_TARGET_X), l6_word(v->city, L6_CITY_TARGET_Y));
    l6cd_capital(v, 0x138, 0x6e);
    W2C_CALL(w2c_l6TextRight)((int16_t)(l6cd_at(v, 0xf8c) + 8), l6cd_at(v, 0xf8e), W2C_CALL(w2c_l6Text)(0x75, 0));
    int16_t type = in_production(v, text, 0, 0xfc8);
    if (vectoring) {
        W2C_CALL(w2c_l6CdCat)(text, W2C_CALL(w2c_l6Text)(0x75, 1));
        if (l6_word(v->city, L6_CITY_TARGET_X) == -2) {
            int16_t x, y;
            int16_t found = W2C_CALL(w2c_l6CdFlagAt)(v->side, &x, &y);
            W2C_CALL(w2c_l6CdCopy)(where, W2C_CALL(w2c_l6Text)(0x75, found ? 2 : 3));
        } else {
            l6cd_copy(where, v->scenario + (uint16_t)(L6CD_CITIES + L6_CITY_BYTES * target + L6_CITY_NAME));
        }
    }
    W2C_CALL(w2c_l6ArmySprite)(type, v->owner, L6_DS(L6CD_SCREEN_OFFSET), l6cd_at(v, 0xf90), l6cd_at(v, 0xf92), 0, 0,
        0, 0, 1, 0, 0);
    if (vectoring) {
        W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xf98), l6cd_at(v, 0xf9a), text);
        W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xf9c), l6cd_at(v, 0xf9e), where);
    } else {
        W2C_CALL(w2c_l6TextAtOwn)(l6cd_at(v, 0xf94), l6cd_at(v, 0xf96), text);
    }
    int16_t chosen = l6cd_at(v, L6CD_LAYOUT), slot = 0, shown = 0;
    for (int16_t i = 0; i < 4; ++i) {
        int16_t kind = l6cd_byte(v, L6_CITY_TYPES + i);
        if (kind < 0) continue;
        if (chosen == kind) slot = i;
        int16_t colour = chosen == kind ? (int16_t)(v->side + 2) : 1;
        W2C_CALL(w2c_l6ArmySprite)(kind, v->owner, L6_DS(L6CD_SCREEN_OFFSET), l6cd_at(v, 0xf78 + 4 * shown),
            l6cd_at(v, 0xf7a + 4 * shown), l6cd_byte(v, L6CD_STRENGTH + i), l6cd_byte(v, L6CD_TIME + i),
            l6cd_byte(v, L6CD_COST + i), l6cd_byte(v, L6CD_MOVES + i), colour, 0, 0);
        ++shown;
    }
    if (chosen < 0) return;
    W2C_CALL(w2c_l6CdProduction)(L6_DS(L6CD_SCREEN_OFFSET), l6cd_at(v, 0xf88), l6cd_at(v, 0xf8a), chosen, 1,
        l6cd_byte(v, L6CD_STRENGTH + slot), l6cd_byte(v, L6CD_TIME + slot), l6cd_byte(v, L6CD_MOVES + slot),
        l6cd_byte(v, L6CD_COST + slot));
}

static const uint8_t *army(const L6cdView *v, uint16_t i)
{
    return v->armies + (uint16_t)(L6CD_ARMY_BYTES * i);
}

/* Mode 3: where the city's armies go, and up to four armies of each kind coming from the cities that send
 * theirs here. */
void l6cd_vectoring(const L6cdView *v)
{
    uint8_t *text = v->work + L6CD_TEXT;
    l6cd_heading(v);
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    int16_t arriving = -1, going = -1;
    uint16_t count = (uint16_t)l6_word(v->scenario, L6CD_ARMY_COUNT);
    if (l6_word(v->city, L6_CITY_VECTORING)) {
        int16_t x, y;
        int16_t target =
            W2C_CALL(w2c_l6CdCityAt)(l6_word(v->city, L6_CITY_TARGET_X), l6_word(v->city, L6_CITY_TARGET_Y));
        if (target < 0) W2C_CALL(w2c_l6CdFlagAt)(v->side, &x, &y);
        for (uint16_t i = count; i-- != 0;) {
            const uint8_t *a = army(v, i);
            int16_t place = l6_word(a, 0);
            if ((int8_t)a[L6CD_ARMY_CITY] != v->index) continue;
            if (!((place == -1 && a[L6CD_ARMY_GOING] >> 1 == target) || place == -2)) continue;
            if ((int8_t)a[L6CD_ARMY_OWNER] != v->side) continue;
            if (a[L6CD_ARMY_KIND] == 'e') arriving = (int8_t)a[L6CD_ARMY_TYPE];
            else going = (int8_t)a[L6CD_ARMY_TYPE];
        }
    }
    W2C_CALL(w2c_l6TextRight)(0x168, 0x6d, W2C_CALL(w2c_l6Text)(0x9a, 0));
    int16_t type = in_production(v, text, 0x9a, 0xfca);
    l6cd_army(type, v->owner, 0x170, 0x67);
    W2C_CALL(w2c_l6TextAtOwn)(0x198, 0x6d, text);
    l6cd_army(arriving, v->owner, 0x1b0, 0x67);
    l6cd_army(going, v->owner, 0x1d8, 0x67);
    uint64_t list;
    int16_t cities;
    W2C_CALL(w2c_l6CdVectoringTo)(v->index, &list, &cities);
    int16_t first[4] = {-1, -1, -1, -1}, other[4] = {-1, -1, -1, -1}, nfirst = 0, nother = 0;
    for (int16_t k = 0; k < cities; ++k) {
        int16_t from = (int16_t)(list >> 16 * k);
        for (uint16_t i = count; i-- != 0 && nother < 4 && nfirst < 4;) {
            const uint8_t *a = army(v, i);
            if ((int8_t)a[L6CD_ARMY_CITY] != from || l6_word(a, 0) != -1) continue;
            if (a[L6CD_ARMY_GOING] >> 1 != v->index || (int8_t)a[L6CD_ARMY_OWNER] != v->side) continue;
            if (a[L6CD_ARMY_KIND] == 'e') first[nfirst++] = (int8_t)a[L6CD_ARMY_TYPE];
            else other[nother++] = (int8_t)a[L6CD_ARMY_TYPE];
        }
    }
    W2C_CALL(w2c_l6TextRight)(0x188, 0x9b, W2C_CALL(w2c_l6Text)(0x9a, 2));
    W2C_CALL(w2c_l6TextRight)(0x188, 0xbc, W2C_CALL(w2c_l6Text)(0x9a, 3));
    for (int16_t k = 0; k < 4; ++k) {
        l6cd_army(other[k], v->side, (int16_t)(0x190 + 40 * k), 0x95);
        l6cd_army(first[k], v->side, (int16_t)(0x190 + 40 * k), 0xb6);
    }
    W2C_CALL(w2c_l6CdVectorHelp)(0);
    W2C_CALL(w2c_l6CdVectorHelp)(1);
}
