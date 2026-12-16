#include "lane6_hero_draw.h"
#include "lane6_hd_local.h"

/* The hero dialog (6c1b, WARLORD2.EXE 1.02). W3 0.10b: War3/Herolst.cpp. */

enum { SCN_SIDE = 0x110, SCN_VIEW_X = 0x17d, SCN_VIEW_Y = 0x17f, SCN_ARMIES = 0x181 };

void w2c_drawHeroMarkersOnStrategicMap(const uint8_t *hero, const uint8_t *heroes, const uint8_t *armies)
{
    int16_t shown = l6_word(hero, L6_HERO_INDEX);
    W2C_CALL(w2c_l6DrawMap)(0, 1, 0, 0);
    for (int16_t i = 0; i < l6_word(hero, L6_HERO_COUNT); ++i) {
        const uint8_t *army = armies + L6_ARMY_BYTES * l6_word(heroes, 2 * i);
        if (i != shown) W2C_CALL(w2c_l6HdFigure)(l6_word(army, HD_ARMY_X), l6_word(army, HD_ARMY_Y), 0);
    }
    const uint8_t *army = armies + L6_ARMY_BYTES * l6_word(heroes, 2 * shown);
    W2C_CALL(w2c_l6HdFigure)(l6_word(army, HD_ARMY_X), l6_word(army, HD_ARMY_Y), 1);
    W2C_CALL(w2c_l6ShowMap)(0, 0);
}

void w2c_openHeroInspectDialog(uint8_t *hero, uint8_t *heroes, uint8_t *menu_locked, const uint8_t *scenario,
    const uint8_t *armies)
{
    int16_t nearest = 1000;
    l6_put(hero, L6_HERO_COUNT, 0);
    /* The side's heroes, the last army first. */
    uint16_t left = (uint16_t)l6_word(scenario, SCN_ARMIES);
    while (left-- != 0) {
        const uint8_t *army = armies + L6_ARMY_BYTES * (int16_t)left;
        if (army[HD_ARMY_TYPE] != HD_HERO_TYPE || (int8_t)army[HD_ARMY_SIDE] != l6_word(scenario, SCN_SIDE)) continue;
        int16_t count = l6_word(hero, L6_HERO_COUNT);
        l6_put(heroes, 2 * count, (int16_t)left);
        l6_put(hero, L6_HERO_COUNT, count + 1);
    }
    if (l6_word(hero, L6_HERO_COUNT) <= 0) return;
    for (int16_t i = 0; i < l6_word(hero, L6_HERO_COUNT); ++i) {
        const uint8_t *army = armies + L6_ARMY_BYTES * l6_word(heroes, 2 * i);
        int16_t far = W2C_CALL(w2c_l6Distance)(l6_word(scenario, SCN_VIEW_X), l6_word(scenario, SCN_VIEW_Y),
            l6_word(army, HD_ARMY_X), l6_word(army, HD_ARMY_Y));
        if (far < nearest) {
            nearest = far;
            l6_put(hero, L6_HERO_INDEX, i);
        }
    }
    l6_put(hero, L6_HERO_MODE, 0);
    W2C_CALL(w2c_l6UseScreen)(8);
    W2C_CALL(w2c_l6MouseHide)();
    W2C_CALL(w2c_l6HeroDraw)();
    W2C_CALL(w2c_l6HeroLooks)();
    W2C_CALL(w2c_l6HeroMarkers)();
    W2C_CALL(w2c_l6MouseShow)();
    l6_put(menu_locked, 0, 1);
}

void w2c_setHeroInspectLooks(const uint8_t *hero, const uint8_t *window)
{
    int16_t heroes = (int16_t)(l6_word(hero, L6_HERO_COUNT) > 1 ? 1 : 2);
    int16_t at = (int16_t)(l6_word(window, L6_WINDOW_AT) < 0 ? 2 : 1);
    W2C_CALL(w2c_l6SetLook)(0xf2, 1);
    W2C_CALL(w2c_l6SetLook)(0xf3, heroes);
    W2C_CALL(w2c_l6SetLook)(0xf4, heroes);
    W2C_CALL(w2c_l6SetLook)(0xf5, (int16_t)(l6_word(window, L6_WINDOW_ABOVE) < 0 ? 2 : 1));
    W2C_CALL(w2c_l6SetLook)(0xf6, (int16_t)(l6_word(window, L6_WINDOW_BELOW) < 0 ? 2 : 1));
    if (l6_word(hero, L6_HERO_MODE)) {
        W2C_CALL(w2c_l6SetLook)(0xf9, 0);
        W2C_CALL(w2c_l6SetLook)(0xfa, 1);
        W2C_CALL(w2c_l6SetLook)(0xf8, at);
        W2C_CALL(w2c_l6Hide)(0xf7);
    } else {
        W2C_CALL(w2c_l6SetLook)(0xf9, 1);
        W2C_CALL(w2c_l6SetLook)(0xfa, 0);
        W2C_CALL(w2c_l6SetLook)(0xf7, at);
        W2C_CALL(w2c_l6Hide)(0xf8);
    }
    W2C_CALL(w2c_l6EnableArea)(8);
    W2C_CALL(w2c_l6EnableArea)(0xc);
}

/* The far address of the army in picture `slot` of the stack row: the hero is 0, the others count from 1. */
static uint32_t stack_army(int16_t slot, int16_t count, uint32_t hero, const uint8_t *stack)
{
    int16_t number[8], next = 1;
    if (count > 8) count = 8; /* a stack holds eight armies */
    for (int16_t i = 0; i < count; ++i) number[i] = l6_long(stack, 4 * i) == hero ? 0 : next++;
    for (int16_t i = 0; i < count; ++i)
        if (number[i] == slot) return l6_long(stack, 4 * i);
    return hero;
}

void w2c_populateHeroItemWindow(int16_t x, int16_t y, uint8_t *shown, const uint8_t *hero, const uint8_t *heroes,
    const uint8_t *stack, const uint8_t *armies)
{
    if (l6_word(shown, 0)) return;
    int16_t slot = (int16_t)((int16_t)(x - 0x130) / 32);
    if (slot < 0) slot = 0;
    if (slot > 7) slot = 7;
    int16_t index = hd_shown_army(hero, heroes), count = 0;
    const uint8_t *army = armies + L6_ARMY_BYTES * index;
    W2C_CALL(w2c_l6HdArmiesAt)(l6_word(army, HD_ARMY_X), l6_word(army, HD_ARMY_Y), &count);
    if (slot < count) {
        const uint8_t *a = hd_far_army(armies, stack_army(slot, count, hd_army_far(index), stack));
        W2C_CALL(w2c_l6HdArmyInfo)((int8_t)a[4], (int8_t)a[6], (int8_t)a[8], (int8_t)a[0xb], (int8_t)a[7],
            (int8_t)a[0xa], x, y);
    } else {
        W2C_CALL(w2c_l6HdInfoBox)(x, y, 0);
        uint32_t second = W2C_CALL(w2c_l6Text)(0x84, 1);
        W2C_CALL(w2c_l6HdInfoText)(W2C_CALL(w2c_l6Text)(0x84, 0), second);
    }
    l6_put(shown, 0, 1);
}
