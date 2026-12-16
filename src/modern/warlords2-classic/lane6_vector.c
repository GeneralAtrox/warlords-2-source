#include "lane6_vector.h"
#include "lane6_bv_local.h"
#include "lane6_city.h"

/* The city dialog's vectoring buttons, map click and prompt (7087, WARLORD2.EXE 1.02). W3 0.10b: War3/Citydlg.cpp. */

/* The vectoring step: 0 none, 1 choosing the target, 2 choosing the cities that go there. */
static int step(const uint8_t *state)
{
    return l6_word(state, L6BV_VEC_STEP);
}

void w2c_drawVectoringPromptText(int16_t second, const uint8_t *state)
{
    int shown = step(state);
    if (second == 0) {
        W2C_CALL(w2c_l6RestoreArea)(0x40, 0xa1, 0xbc, 0x28);
        W2C_CALL(w2c_l6TextAt)(0x170, 0xdd, W2C_CALL(w2c_l6Text)(0x9b, shown == 1 ? 2 : 0));
        W2C_CALL(w2c_l6TextAt)(0x170, 0xf1, W2C_CALL(w2c_l6Text)(0x9b, shown == 1 ? 3 : 1));
    } else {
        W2C_CALL(w2c_l6RestoreArea)(0x40, 0xd4, 0xbc, 0x28);
        W2C_CALL(w2c_l6TextAt)(0x170, 0x110, W2C_CALL(w2c_l6Text)(0x9c, shown == 2 ? 2 : 0));
        W2C_CALL(w2c_l6TextAt)(0x170, 0x124, W2C_CALL(w2c_l6Text)(0x9c, shown == 2 ? 3 : 1));
    }
}

/* Draws the lines of the vectors to a count of cities, or of the dialog's city alone, and shows the map. */
static void showVectors(const uint8_t *state, int count)
{
    W2C_CALL(w2c_l6VectorLines)(0, 0, l6_word(state, L6_CD_CITY), (int16_t)count);
    W2C_CALL(w2c_l6ShowMap)(0, 0);
}

/* Goes on to the step of choosing the cities, with the cities that already vector here drawn. */
static void showSources(uint8_t *state)
{
    uint64_t sources;
    int16_t count;
    l6_put(state, L6BV_VEC_STEP, 2);
    W2C_CALL(w2c_l6VectoringTo)(l6_word(state, L6_CD_CITY), &sources, &count);
    showVectors(state, count);
}

/* The first button: on to choosing the target, or back to the plain map; from choosing the cities back to the target. */
static void buttonTarget(uint8_t *state, int was)
{
    if (was == 1) {
        l6_put(state, L6BV_VEC_STEP, 0);
        w2c_drawCityVectorStrategicMap(state);
    } else {
        l6_put(state, L6BV_VEC_STEP, 1);
        showVectors(state, -1);
    }
    w2c_drawVectoringPromptText(0, state);
    if (was == 2) w2c_drawVectoringPromptText(1, state);
}

void w2c_handleVectorModeButton(int16_t button, uint8_t *state)
{
    int was = step(state);
    if (button == 2) {
        l6_put(state, L6_CD_ALL, l6_word(state, L6_CD_ALL) == 0);
        w2c_drawCityVectorStrategicMap(state);
    } else if (button == 0 && was >= 0 && was <= 2) {
        buttonTarget(state, was);
    } else if (button == 1 && was == 0) {
        showSources(state);
        w2c_drawVectoringPromptText(1, state);
    } else if (button == 1 && was == 1) {
        showSources(state);
        w2c_drawVectoringPromptText(0, state);
        w2c_drawVectoringPromptText(1, state);
    } else if (button == 1 && was == 2) {
        l6_put(state, L6BV_VEC_STEP, 0);
        w2c_drawCityVectorStrategicMap(state);
        w2c_drawVectoringPromptText(1, state);
    }
    W2C_CALL(w2c_l6CityLooks)();
}

/* Points the cities that were chosen at the city (or at a place that is none), when the click found a target that
   leaves room for them: at most four cities vector to one, and none of the chosen ones is the target. */
static void pointCitiesAt(uint8_t *cities, int target, const uint16_t *chosen, int chosenCount)
{
    for (int i = 0; i < chosenCount; ++i) {
        uint8_t *from = cities + 65 * chosen[i];
        if (target < 100) {
            const uint8_t *to = l6bv_city(cities, target);
            l6_put(from, L6_CITY_TARGET_X, l6_word(to, L6BV_CITY_X));
            l6_put(from, L6_CITY_TARGET_Y, l6_word(to, L6BV_CITY_Y));
        } else {
            l6_put(from, L6_CITY_TARGET_X, 0xfffe);
            l6_put(from, L6_CITY_TARGET_Y, 0xfffe);
        }
    }
}

void w2c_handleVectorMapClick(int16_t x, int16_t y, int16_t button, uint8_t *state, uint8_t *cities,
                              const uint8_t *keyboard)
{
    union {
        uint64_t whole;
        uint16_t word[4];
    } chosen, listed;
    int16_t chosenCount;
    int16_t listedCount;
    int target;
    int shown;
    if (button == 1 && (keyboard[0] & 3) != 0) {
        W2C_CALL(w2c_l6BvSetDest)(x, y, button);
        l6_put(state, L6BV_VEC_STEP, 0);
        return;
    }
    target = W2C_CALL(w2c_l6BvNearest)(x, y);
    W2C_CALL(w2c_l6VectoringTo)((int16_t)target, &listed.whole, &listedCount);
    W2C_CALL(w2c_l6VectoringTo)(l6_word(state, L6_CD_CITY), &chosen.whole, &chosenCount);
    if (step(state) == 2 && chosenCount > 0 && chosenCount + listedCount <= 4 && chosen.word[0] != target &&
        chosen.word[1] != target && chosen.word[2] != target && chosen.word[3] != target)
        pointCitiesAt(cities, target, chosen.word, chosenCount);
    if (step(state) == 1) W2C_CALL(w2c_l6BvSetDest)(x, y, button);
    shown = (step(state) != 1 && target < 100) ? target : l6_word(state, L6_CD_CITY);
    l6_put(state, L6BV_VEC_STEP, 0);
    W2C_CALL(w2c_l6CityDialog)(3, l6_word(l6bv_city(cities, shown), L6BV_CITY_X),
                               l6_word(l6bv_city(cities, shown), L6BV_CITY_Y));
    w2c_drawCityVectorStrategicMap(state);
    w2c_drawVectoringPromptText(0, state);
    w2c_drawVectoringPromptText(1, state);
    W2C_CALL(w2c_l6CityLooks)();
}
