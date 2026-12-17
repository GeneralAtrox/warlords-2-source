#include <stdio.h>
#include <string.h>

#include "dlane3_draw_local.h"
#include "dlane3_event.h"
#include "dlane3_info.h"

/* Where a city sends its armies: whether it does, and the square, or -2 for the side's standard. */
enum { VECTORED = 49, TARGET_X = 51, TARGET_Y = 53, TO_STANDARD = -2, ABILITY_X = 0x1d1, ABILITY_Y = 0xe9 };
/* An army on its way: its x is -1, or -2 to the standard. */
enum { ARMY_SIZE = 22, TYPE = 4, SIDE = 5, HOME = 9, TARGET = 15, TURNS = 16, NEXT_TURN = 0x65, ON_ITS_WAY = -1 };

static void empty_line(int16_t line, uint16_t empty)
{
    W2D_CALL(w2d_l3_setText)(line, L3_DS(empty));
}

static void say_figure(const CityView *v, int16_t line, const char *format, int16_t value)
{
    snprintf((char *)v->line, LINE, format, value);
    W2D_CALL(w2d_l3_setTextOwn)(line, v->line);
}

/* What the city makes now, how long that still takes, and where it goes. */
static void draw_current(const CityView *v)
{
    int vectored = l3_word(v->city, VECTORED) != 0, makes = (int8_t)v->city[TURNS_LEFT] > 0;
    int16_t target = 0, x, y;
    if (vectored) target = W2D_CALL(w2d_l3_getCityAt)(l3_word(v->city, TARGET_X), l3_word(v->city, TARGET_Y));
    W2D_CALL(w2d_l3_restoreArea)(0xfd, 0x46, 0x11d, 0x5b);
    w2d_cityDialogCapital(v, 0xfd, 0x46);
    W2D_CALL(w2d_l3_setText)(0x16, w2d_cityDialogString(v, 0x76, 0));
    if (makes) {
        snprintf((char *)v->line, LINE, "%dt", (int8_t)v->city[TURNS_LEFT]);
    } else {
        strcpy((char *)v->line, "-");
        W2D_CALL(w2d_l3_restoreArea)(0x165, 0x40, 0x185, 0x5e);
    }
    if (vectored) {
        W2D_CALL(w2d_l3_appendText)(v->line, w2d_cityDialogString(v, 0x76, 1));
        if (l3_word(v->city, TARGET_X) == TO_STANDARD)
            W2D_CALL(w2d_l3_copyText)(v->other,
                w2d_cityDialogString(v, 0x76, W2D_CALL(w2d_l3_standard)(v->me, &x, &y) ? 2 : 3));
        else
            strcpy((char *)v->other, (const char *)v->state + CITY + 4 + CITY_SIZE * target);
    }
    w2d_cityDialogArmy(makes ? (int8_t)v->city[MAKES] : -1, (int8_t)v->city[OWNER], 0x165, 0x40);
    if (vectored) {
        empty_line(0x17, 0xfb4);
        W2D_CALL(w2d_l3_setTextOwn)(0x18, v->line);
        W2D_CALL(w2d_l3_setTextOwn)(0x19, v->other);
    } else {
        empty_line(0x18, 0xfb5);
        empty_line(0x19, 0xfb6);
        W2D_CALL(w2d_l3_refresh)();
        W2D_CALL(w2d_l3_setTextOwn)(0x17, v->line);
    }
}

/* The types the city can make, with their figures; the one it makes is marked. Returns that one's slot. */
static int draw_slots(const CityView *v, int16_t makes)
{
    int slot = 0;  /* The original leaves this unset when the city does not have the type. */
    int16_t x = 0xfd;
    for (int k = 0; k < 4; k++) {
        const uint8_t *at = v->city + k;
        int16_t type = (int8_t)at[SLOT_TYPE];
        if (type < 0) continue;
        if (type == makes) slot = k;
        W2D_CALL(w2d_l3_restoreArea)(x, 0x66, (int16_t)(x + 32), 0x66 + 30);
        W2D_CALL(w2d_l3_army)(type, (int8_t)v->city[OWNER], 0, x, 0x66, (int8_t)at[SLOT_TIME], (int8_t)at[SLOT_COST],
            (int8_t)at[SLOT_MOVES], (int8_t)at[SLOT_STRENGTH], type == makes ? (int16_t)(v->me + 2) : 1, 0, 0);
        x = (int16_t)(x + 48);
    }
    for (; x < 0xfd + 4 * 48; x = (int16_t)(x + 48))
        W2D_CALL(w2d_l3_restoreArea)(x, 0x66, (int16_t)(x + 32), 0x66 + 30);
    return slot;
}

/* What the type is good at, in words; a text that starts "+1 & " goes on the next line after that. */
static void draw_type_text(const CityView *v, int16_t type)
{
    uint32_t text = W2D_CALL(w2d_l3_typeText)(type, 0, 0);
    W2D_CALL(w2d_l3_copyText)(v->other, text);
    if (strlen((const char *)v->other) > 5 && v->other[3] == '&') {
        W2D_CALL(w2d_l3_setText)(0x1f, L3_DS(0xfdf));  /* +1 & */
        W2D_CALL(w2d_l3_setText)(0x20, text + 5);
    } else {
        W2D_CALL(w2d_l3_setText)(0x1f, text);
        empty_line(0x20, 0xfe4);
    }
}

void w2d_drawCityProduction(const CityView *v)
{
    int16_t makes = l3_word(v->dialog, 12);
    int16_t right = (int16_t)(ABILITY_X + l3_word(v->ability_rects, 4));
    int16_t bottom = (int16_t)(ABILITY_Y + l3_word(v->ability_rects, 6));
    W2D_CALL(w2d_l3_setText)(1, L3_STATE(CITY + 4 + CITY_SIZE * v->shown));
    draw_current(v);
    const uint8_t *slot = v->city + draw_slots(v, makes);
    if (makes < 0) {
        for (int16_t k = 0; k < 7; k++) empty_line((int16_t)(0x1a + k), (uint16_t)(0xfe5 + k));
        W2D_CALL(w2d_l3_restoreArea)(0x104, 0x8d, 0x186, 0x10f);
        W2D_CALL(w2d_l3_restoreArea)(ABILITY_X, ABILITY_Y, right, bottom);
        return;
    }
    W2D_CALL(w2d_l3_part)(0xaa, 0x90, 0, 0x82, 0x82, 0x104, 0x8d);
    W2D_CALL(w2d_l3_setText)(0x1a, W2D_CALL(w2d_l3_typeName)(makes));
    say_figure(v, 0x1b, "Time: %d", (int8_t)slot[SLOT_TIME]);
    say_figure(v, 0x1c, "Cost: %d", (int8_t)slot[SLOT_COST]);
    say_figure(v, 0x1d, "Strength: %d", (int8_t)slot[SLOT_STRENGTH]);
    say_figure(v, 0x1e, "Move: %d", (int8_t)slot[SLOT_MOVES]);
    W2D_CALL(w2d_l3_restoreArea)(ABILITY_X, ABILITY_Y, right, bottom);
    w2d_drawArmyAbility(v->abilities, v->ability_rects, makes, ABILITY_X, ABILITY_Y);
    draw_type_text(v, makes);
}

static int goes_to(const uint8_t *army, int16_t city)
{
    return l3_word(army, 0) == ON_ITS_WAY && army[TARGET] >> 1 == city;
}

/* The armies the city has on their way out: one that comes in next turn, and one that comes later. */
static void find_sent(const CityView *v, int16_t sent[2])
{
    int16_t x, y, target;
    sent[0] = sent[1] = -1;
    if (l3_word(v->city, VECTORED) == 0) return;
    target = W2D_CALL(w2d_l3_getCityAt)(l3_word(v->city, TARGET_X), l3_word(v->city, TARGET_Y));
    if (target < 0) W2D_CALL(w2d_l3_standard)(v->me, &x, &y);
    for (int i = l3_word(v->state, 0x181) - 1; i >= 0; i--) {
        const uint8_t *army = v->armies + ARMY_SIZE * i;
        if ((int8_t)army[HOME] != v->shown || (int8_t)army[SIDE] != v->me) continue;
        if (goes_to(army, target) || l3_word(army, 0) == TO_STANDARD) sent[army[TURNS] != NEXT_TURN] = (int8_t)army[TYPE];
    }
}

/* The armies on their way to the city, up to four that come next turn and four that come later. */
static void find_coming(const CityView *v, int16_t coming[2][4])
{
    int16_t count;
    int found[2] = {0, 0};
    for (int k = 0; k < 4; k++) coming[0][k] = coming[1][k] = -1;
    W2D_CALL(w2d_l3_vectorSources)(v->shown, v->other, &count);
    for (int k = 0; k < count; k++)
        for (int i = l3_word(v->state, 0x181) - 1; i >= 0 && found[0] < 4 && found[1] < 4; i--) {
            const uint8_t *army = v->armies + ARMY_SIZE * i;
            int later = army[TURNS] != NEXT_TURN;
            if ((int8_t)army[HOME] == l3_word(v->other, 2 * k) && goes_to(army, v->shown) && (int8_t)army[SIDE] == v->me)
                coming[later][found[later]++] = (int8_t)army[TYPE];
        }
}

void w2d_drawCityVectoring(const CityView *v)
{
    int16_t owner = (int8_t)v->city[OWNER], left = (int8_t)v->city[TURNS_LEFT], sent[2], coming[2][4];
    W2D_CALL(w2d_l3_setText)(1, L3_STATE(CITY + 4 + CITY_SIZE * v->shown));
    find_sent(v, sent);
    W2D_CALL(w2d_l3_setText)(0x21, w2d_cityDialogString(v, 0x9b, 0));
    if (left > 0) W2D_CALL(w2d_l3_formatNumber)(v->line, w2d_cityDialogString(v, 0x9b, 1), left);
    else strcpy((char *)v->line, "-");
    w2d_cityDialogArmy(left > 0 ? (int8_t)v->city[MAKES] : -1, owner, 0x135, 0x3f);
    W2D_CALL(w2d_l3_setTextOwn)(0x22, v->line);
    w2d_cityDialogArmy(sent[0], owner, 0x175, 0x3f);
    w2d_cityDialogArmy(sent[1], owner, 0x19d, 0x3f);
    find_coming(v, coming);
    W2D_CALL(w2d_l3_setText)(0x23, w2d_cityDialogString(v, 0x9b, 2));
    W2D_CALL(w2d_l3_setText)(0x24, w2d_cityDialogString(v, 0x9b, 3));
    for (int k = 0; k < 4; k++) {
        w2d_cityDialogArmy(coming[1][k], v->me, (int16_t)(0x158 + 40 * k), 0x6d);
        w2d_cityDialogArmy(coming[0][k], v->me, (int16_t)(0x158 + 40 * k), 0x8e);
    }
    w2d_drawCityVectorHelp(0, v->dialog, v->files);
    w2d_drawCityVectorHelp(1, v->dialog, v->files);
}
