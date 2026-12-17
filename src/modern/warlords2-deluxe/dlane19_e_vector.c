#include "dlane19_e.h"

/* The city dialog's vectoring of Deluxe 2.2.4 (segment 9d28). A city vectors its new armies to another city's
   square, or (target x -2) to its side's standard; at most four cities vector to one place. The dialog's step is
   0 (none), 1 (choosing the target) or 2 (choosing the cities that go there). Classic 1.02 does the same through
   its own dialog layer (warlords2-classic/lane6_vector.c). */

enum { STANDARD = -2, NO_TARGET = -1, MAX_SOURCES = 4, FIRST_NON_CITY = 100, ANY_LIST = -2 };
enum { MODE_PRODUCTION = 2, MODE_VECTORING = 3, SHIFT_KEYS = 3, LEFT_BUTTON = 1 };
/* The original's frame words that 9d28:0372 fills (offsets into the frame block). */
enum { DELIVERY_LIST = 0, DELIVERY_COUNT = 8 };
enum { MODE_COUNT = 0, MODE_LIST = 2 };
enum { CHOSEN_LIST = 0, CHOSEN_COUNT = 8, TARGET_LIST = 10, TARGET_COUNT = 18 };

static void set_vector(uint8_t *game, int16_t city, int16_t flag, int16_t x, int16_t y)
{
    int32_t at = l19e_city(city);
    l19e_wr16(game, at + L19E_VECTOR, flag);
    l19e_wr16(game, at + L19E_VECTOR_X, x);
    l19e_wr16(game, at + L19E_VECTOR_Y, y);
}

static void send_and_redraw(int16_t city)
{
    W2D_CALL(w2d_l19_e_updateCity)(city);
    W2D_CALL(w2d_l19_e_drawCityDialog)(0);
    W2D_CALL(w2d_l19_e_cityMapMode)();
}

/* 2.2.4 9d28:0183: vectors the dialog's city to the standard. */
void w2d_vectorCityToStandard(const uint8_t *dialog, uint8_t *game)
{
    int16_t city = l19e_rd16(dialog, L19E_CITY);
    set_vector(game, city, 1, STANDARD, NO_TARGET);
    send_and_redraw(city);
    W2D_CALL(w2d_l19_e_notifyView)();
}

/* 2.2.4 9d28:0372: the cities that vector to `target`'s square, or for -2 and 100 up, the side's cities that vector
   to the standard. */
void w2d_citiesVectoringTo(int16_t target, uint8_t *list, uint8_t *count, const uint8_t *game)
{
    int16_t cities = l19e_rd16(game, L19E_CITY_COUNT);
    l19e_wr16(count, 0, 0);
    for (int16_t i = 0; i < cities; ++i) {
        int32_t at = l19e_city(i);
        int match;
        if (l19e_rd16(game, at + L19E_VECTOR) == 0)
            continue;
        if (target == ANY_LIST || target >= FIRST_NON_CITY)
            match = (int8_t)game[at + L19E_OWNER] == l19e_rd16(game, L19E_SIDE_TO_MOVE) &&
                    l19e_rd16(game, at + L19E_VECTOR_X) == STANDARD;
        else
            match = l19e_rd16(game, at + L19E_VECTOR_X) == l19e_rd16(game, l19e_city(target) + L19E_X) &&
                    l19e_rd16(game, at + L19E_VECTOR_Y) == l19e_rd16(game, l19e_city(target) + L19E_Y);
        if (match) {
            int16_t n = l19e_rd16(count, 0);
            l19e_wr16(list, 2 * n, i);
            l19e_wr16(count, 0, (int16_t)(n + 1));
        }
    }
}

/* 2.2.4 9d28:01dd: a click on the city dialog's map. A plain left click outside vectoring opens the nearest city's
   production dialog; otherwise a producing city takes the nearest own city as its target. */
void w2d_handleCityDeliveryClick(int16_t x, int16_t y, int16_t button, const uint8_t *dialog, uint8_t *game,
                                 const uint8_t *keyboard, uint8_t *frame)
{
    int16_t city = l19e_rd16(dialog, L19E_CITY);
    if (button == LEFT_BUTTON && ((int8_t)keyboard[0] & SHIFT_KEYS) == 0 && l19e_rd16(dialog, L19E_STEP) == 0) {
        int16_t nearest = W2D_CALL(w2d_l19_e_nearestCity)(x, y, l19e_rd16(game, L19E_SIDE_TO_MOVE), 0);
        if (nearest != city)
            W2D_CALL(w2d_l19_e_openCityDialog)(MODE_PRODUCTION, x, y);
        W2D_CALL(w2d_l19_e_notifyView)();
        return;
    }
    if ((int8_t)game[l19e_city(city) + L19E_LEFT] <= 0)
        return;
    int16_t target = W2D_CALL(w2d_l19_e_nearestOwnCity)(x, y);
    W2D_CALL(w2d_l19_e_vectoringTo)(target, frame + DELIVERY_LIST, frame + DELIVERY_COUNT);
    if (target == city) {
        set_vector(game, city, 0, NO_TARGET, NO_TARGET);
        send_and_redraw(city);
    } else if (l19e_rd16(frame, DELIVERY_COUNT) < MAX_SOURCES) {
        l19e_wr16(game, l19e_city(city) + L19E_VECTOR, 1);
        if (target >= FIRST_NON_CITY) {
            l19e_wr16(game, l19e_city(city) + L19E_VECTOR_X, STANDARD);
            l19e_wr16(game, l19e_city(city) + L19E_VECTOR_Y, STANDARD);
        } else {
            l19e_wr16(game, l19e_city(city) + L19E_VECTOR_X, l19e_rd16(game, l19e_city(target) + L19E_X));
            l19e_wr16(game, l19e_city(city) + L19E_VECTOR_Y, l19e_rd16(game, l19e_city(target) + L19E_Y));
        }
        send_and_redraw(city);
    }
    W2D_CALL(w2d_l19_e_notifyView)();
}

/* Step 1: the target. */
static void choose_target(uint8_t *dialog)
{
    l19e_wr16(dialog, L19E_STEP, 1);
    W2D_CALL(w2d_l19_e_vectorLines)(0, 0, l19e_rd16(dialog, L19E_CITY), NO_TARGET);
    W2D_CALL(w2d_l19_e_vectorHelp)(0);
}

/* Step 2: the cities, with those that already vector here drawn. */
static void choose_sources(uint8_t *dialog, uint8_t *frame)
{
    l19e_wr16(dialog, L19E_STEP, 2);
    W2D_CALL(w2d_l19_e_vectoringTo)(l19e_rd16(dialog, L19E_CITY), frame + MODE_LIST, frame + MODE_COUNT);
    W2D_CALL(w2d_l19_e_vectorLines)(0, 0, l19e_rd16(dialog, L19E_CITY), l19e_rd16(frame, MODE_COUNT));
}

static void leave_steps(uint8_t *dialog)
{
    l19e_wr16(dialog, L19E_STEP, 0);
    W2D_CALL(w2d_l19_e_vectorMap)();
}

/* 2.2.4 9d28:0470: the vectoring buttons. 2 toggles show-all; 0 goes to (or back from) choosing the target, 1 to
   (or back from) choosing the cities; the help lines follow. */
void w2d_handleVectorModeButton(int16_t button, uint8_t *dialog, uint8_t *frame)
{
    int16_t step = l19e_rd16(dialog, L19E_STEP);
    if (button == 2) {
        l19e_wr16(dialog, L19E_ALL, (int16_t)(l19e_rd16(dialog, L19E_ALL) == 0));
        W2D_CALL(w2d_l19_e_vectorMap)();
    } else if (button == 0) {
        if (step == 0) {
            choose_target(dialog);
        } else if (step == 1) {
            leave_steps(dialog);
            W2D_CALL(w2d_l19_e_vectorHelp)(0);
        } else if (step == 2) {
            choose_target(dialog);
            W2D_CALL(w2d_l19_e_vectorHelp)(1);
        }
    } else if (button == 1) {
        if (step == 0) {
            choose_sources(dialog, frame);
            W2D_CALL(w2d_l19_e_vectorHelp)(1);
        } else if (step == 1) {
            choose_sources(dialog, frame);
            W2D_CALL(w2d_l19_e_vectorHelp)(0);
            W2D_CALL(w2d_l19_e_vectorHelp)(1);
        } else if (step == 2) {
            leave_steps(dialog);
            W2D_CALL(w2d_l19_e_vectorHelp)(1);
        }
    }
    W2D_CALL(w2d_l19_e_notifyView)();
}

/* The chosen cities fit when there are some, the target keeps room for them, and none of the four list words (set
   or not) is the target. */
static int chosen_fit(const uint8_t *frame, int16_t target)
{
    int16_t chosen = l19e_rd16(frame, CHOSEN_COUNT);
    if (chosen <= 0 || (int16_t)(chosen + l19e_rd16(frame, TARGET_COUNT)) > MAX_SOURCES)
        return 0;
    for (int k = 0; k < MAX_SOURCES; ++k)
        if (l19e_rd16(frame, CHOSEN_LIST + 2 * k) == target)
            return 0;
    return 1;
}

/* 2.2.4 9d28:059f: a click on the vectoring map. */
void w2d_handleVectorMapClick(int16_t x, int16_t y, int16_t button, uint8_t *dialog, uint8_t *game,
                              const uint8_t *keyboard, uint8_t *frame)
{
    if (button == LEFT_BUTTON && (keyboard[0] & SHIFT_KEYS) != 0) {
        W2D_CALL(w2d_l19_e_deliveryClick)(x, y, button);
        l19e_wr16(dialog, L19E_STEP, 0);
        return;
    }
    int16_t target = W2D_CALL(w2d_l19_e_nearestOwnCity)(x, y);
    W2D_CALL(w2d_l19_e_vectoringTo)(target, frame + TARGET_LIST, frame + TARGET_COUNT);
    W2D_CALL(w2d_l19_e_vectoringTo)(l19e_rd16(dialog, L19E_CITY), frame + CHOSEN_LIST, frame + CHOSEN_COUNT);
    if (l19e_rd16(dialog, L19E_STEP) == 2 && chosen_fit(frame, target)) {
        for (int16_t i = 0; i < l19e_rd16(frame, CHOSEN_COUNT); ++i) {
            int16_t source = l19e_rd16(frame, CHOSEN_LIST + 2 * i);
            l19e_wr16(game, l19e_city(source) + L19E_VECTOR_X, l19e_rd16(game, l19e_city(target) + L19E_X));
            l19e_wr16(game, l19e_city(source) + L19E_VECTOR_Y, l19e_rd16(game, l19e_city(target) + L19E_Y));
            W2D_CALL(w2d_l19_e_updateCity)(source);
        }
    }
    if (l19e_rd16(dialog, L19E_STEP) == 1)
        W2D_CALL(w2d_l19_e_deliveryClick)(x, y, button);
    int16_t shown = l19e_rd16(dialog, L19E_CITY);
    if (l19e_rd16(dialog, L19E_STEP) != 1 && target < FIRST_NON_CITY)
        shown = target;
    l19e_wr16(dialog, L19E_STEP, 0);
    W2D_CALL(w2d_l19_e_openCityDialog)(MODE_VECTORING, l19e_rd16(game, l19e_city(shown) + L19E_X),
                                       l19e_rd16(game, l19e_city(shown) + L19E_Y));
    W2D_CALL(w2d_l19_e_vectorMap)();
    W2D_CALL(w2d_l19_e_vectorHelp)(0);
    W2D_CALL(w2d_l19_e_vectorHelp)(1);
    W2D_CALL(w2d_l19_e_notifyView)();
}

/* 2.2.4 9d28:0724: the small map of the production and vectoring modes. */
void w2d_drawCityVectorStrategicMap(const uint8_t *dialog)
{
    int16_t city = l19e_rd16(dialog, L19E_CITY);
    switch (l19e_rd16(dialog, L19E_MODE)) {
    case MODE_PRODUCTION:
        W2D_CALL(w2d_l19_e_vectorLines)(0, 0, city, STANDARD);
        break;
    case MODE_VECTORING:
        if (l19e_rd16(dialog, L19E_ALL) != 0)
            W2D_CALL(w2d_l19_e_showCities)(0, 0, city);
        else
            W2D_CALL(w2d_l19_e_vectorLines)(0, 0, city, STANDARD);
        break;
    default:
        break;
    }
}
