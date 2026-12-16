#include "lane6_hero.h"
#include "lane6_calls.h"

/* The hero and items dialog (6c1b, WARLORD2.EXE 1.02). W3 0.10b: War3/Herolst.cpp herolstEvent. */

static void redraw_hero(void)
{
    W2C_CALL(w2c_l6MouseHide)();
    W2C_CALL(w2c_l6HeroDraw)();
    W2C_CALL(w2c_l6HeroMarkers)();
    W2C_CALL(w2c_l6HeroLooks)();
    W2C_CALL(w2c_l6MouseShow)();
}

void w2c_selectNextHeroInDialog(uint8_t *hero)
{
    l6_put(hero, L6_HERO_INDEX, (int16_t)(l6_word(hero, L6_HERO_INDEX) + 1) % l6_word(hero, L6_HERO_COUNT));
    l6_put(hero, L6_HERO_MODE, 0);
    redraw_hero();
}

void w2c_selectPrevHeroInDialog(uint8_t *hero)
{
    int count = l6_word(hero, L6_HERO_COUNT);
    l6_put(hero, L6_HERO_INDEX, (int16_t)(l6_word(hero, L6_HERO_INDEX) + count - 1) % count);
    l6_put(hero, L6_HERO_MODE, 0);
    redraw_hero();
}

static void redraw_items(int rows)
{
    if (rows) W2C_CALL(w2c_l6HeroItemRows)();
    W2C_CALL(w2c_l6HeroLooks)();
    W2C_CALL(w2c_l6MouseShow)();
}

void w2c_scrollHeroItemsUp(uint8_t *window)
{
    l6_put(window, L6_WINDOW_BELOW, l6_word(window, L6_WINDOW_AT));
    l6_put(window, L6_WINDOW_AT, l6_word(window, L6_WINDOW_ABOVE));
    int16_t above = (int16_t)(l6_word(window, L6_WINDOW_ABOVE) - 1);
    l6_put(window, L6_WINDOW_ABOVE, above < 0 ? -1 : above);
    W2C_CALL(w2c_l6MouseHide)();
    redraw_items(1);
}

void w2c_scrollHeroItemsDown(uint8_t *window, const uint8_t *count)
{
    l6_put(window, L6_WINDOW_ABOVE, l6_word(window, L6_WINDOW_AT));
    l6_put(window, L6_WINDOW_AT, l6_word(window, L6_WINDOW_BELOW));
    int16_t below = (int16_t)(l6_word(window, L6_WINDOW_BELOW) + 1);
    l6_put(window, L6_WINDOW_BELOW, below >= l6_word(count, 0) ? -1 : below);
    W2C_CALL(w2c_l6MouseHide)();
    redraw_items(1);
}

/* Puts the window on the first listed item whose place is `place`; nothing changes when none is. */
static void switch_items(int place, int mode, uint8_t *hero, uint8_t *window, const uint8_t *count, const uint8_t *list,
    const uint8_t *items)
{
    int16_t n = l6_word(count, 0), at = 0;
    while (at < n && items[L6_ITEM_BYTES * l6_word(list, 2 * at) + L6_ITEM_PLACE] != place) ++at;
    W2C_CALL(w2c_l6MouseHide)();
    if (at < n) {
        l6_put(hero, L6_HERO_MODE, mode);
        l6_put(window, L6_WINDOW_ABOVE, at > 0 ? at - 1 : -1);
        l6_put(window, L6_WINDOW_AT, at);
        l6_put(window, L6_WINDOW_BELOW, n - 1 > at ? at + 1 : -1);
    }
    redraw_items(at < n);
}

void w2c_switchHeroItemsToCarriedMode(uint8_t *hero, uint8_t *window, const uint8_t *count, const uint8_t *list,
    const uint8_t *items)
{
    switch_items(1, 1, hero, window, count, list, items);
}

void w2c_switchHeroItemsToPickupMode(uint8_t *hero, uint8_t *window, const uint8_t *count, const uint8_t *list,
    const uint8_t *items)
{
    switch_items(3, 0, hero, window, count, list, items);
}

void w2c_clickHeroOnStrategicMap(int16_t x, int16_t y, uint8_t *hero, const uint8_t *heroes, const uint8_t *armies)
{
    int16_t nearest = 1000;
    for (int i = 0; i < l6_word(hero, L6_HERO_COUNT); ++i) {
        const uint8_t *army = armies + L6_ARMY_BYTES * l6_word(heroes, 2 * i);
        int16_t far = W2C_CALL(w2c_l6Distance)(x, y, l6_word(army, 0), l6_word(army, 2));
        if (far < nearest) {
            nearest = far;
            l6_put(hero, L6_HERO_INDEX, i);
        }
    }
    l6_put(hero, L6_HERO_MODE, 0);
    redraw_hero();
}

int16_t w2c_closeHeroInspectDialog(void)
{
    W2C_CALL(w2c_l6RecalcIncome)();
    W2C_CALL(w2c_l6DialogClose)();
    W2C_CALL(w2c_l6RedrawGame)(1, 0, 0);
    return W2C_CALL(w2c_l6CheckQuest)(3, 0, 0, 0, 0);
}
