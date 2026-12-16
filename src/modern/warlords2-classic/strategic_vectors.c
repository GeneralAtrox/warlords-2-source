#include "strategic_vectors.h"
#include "lane7_calls.h"
#include "strategic_paint.h"
#include <string.h>

enum { CITY_COUNT = 0x157b, CITIES = 0x157d, CITY_BYTES = 65, CITY_OWNER = 0x15, CITY_MAKING = 0x2d, CITY_VECTOR = 0x31,
    VECTOR_X = 0x33, VECTOR_Y = 0x35, TO_STANDARD = -2, ALL_CITIES = 100, MOST_SOURCES = 4 };
enum { PICTURE_MAP = 7, PICTURE_SIGNS = 9, PEN_OUT = 7, PEN_IN = 8 };
/* The signs of a city: making armies or not, then who gets and who sends, then the chosen one. */
enum { SIGN_MAKING = 0, SIGN_TARGET = 1, SIGN_SOURCE = 2, SIGN_IDLE = 3, SIGN_CHOSEN = 4, SIGN_IDLE_TARGET = 5,
    SIGN_IDLE_CHOSEN = 6 };

typedef struct { const uint8_t *scenario, *marks; } Signs;
typedef struct { int16_t x, y; } Point;

static const uint8_t *city_of(const Signs *s, int16_t city)
{
    return s->scenario + CITIES + CITY_BYTES * city;
}

/* Where a city's lines begin. */
static Point middle(const uint8_t *city)
{
    Point p = {(int16_t)(2 * l4_word(city, 0) + 2), (int16_t)(2 * l4_word(city, 2) + 2)};
    return p;
}

static int making(const uint8_t *city)
{
    return (int8_t)city[CITY_MAKING] > 0;
}

static int own(const Signs *s, const uint8_t *city)
{
    return (int8_t)city[CITY_OWNER] == l4_word(s->scenario, SCN_SIDE);
}

static int to_standard(const uint8_t *city)
{
    return l4_word(city, CITY_VECTOR) && l4_word(city, VECTOR_X) == TO_STANDARD;
}

static int to_city(const uint8_t *city)
{
    return l4_word(city, CITY_VECTOR) && l4_word(city, VECTOR_X) != TO_STANDARD;
}

static void city_sign(const Signs *s, const uint8_t *city, int kind)
{
    const uint8_t *mark = s->marks + STRATEGIC_VECTOR_MARKS + 8 * kind;
    int16_t x = (int16_t)(2 * l4_word(city, 0) - 2), shift = x & 7;
    W2C_CALL(w2c_l4LoadPicture)(PICTURE_SIGNS);
    w2c_strategicSign(mark, mark + 4, shift, STRATEGIC_WORKSPACE, x - shift, 2 * l4_word(city, 2) - 1);
}

static void line(int16_t pen, Point from, Point to)
{
    W2C_CALL(w2c_l4Pen)(pen);
    W2C_CALL(w2c_l7LineIn)(STRATEGIC_WORKSPACE, from.x, from.y, to.x, to.y, 0);
}

static void background(const uint8_t *area, const uint8_t *whole, const uint8_t *scenario)
{
    W2C_CALL(w2c_l4LoadPicture)(PICTURE_MAP);
    W2C_CALL(w2c_l7LockSet)(PICTURE_MAP);
    w2c_strategicBackground(area, whole, scenario);
    W2C_CALL(w2c_l7UnlockSet)(PICTURE_MAP);
}

static int16_t sources_of(int16_t city, int16_t *sources)
{
    uint64_t found = 0;
    int16_t count = 0;
    W2C_CALL(w2c_l7VectoringTo)(city, &found, &count);
    for (int i = 0; i < MOST_SOURCES; ++i) sources[i] = (int16_t)(found >> 16 * i);
    return count;
}

static int16_t standard(const Signs *s, Point *at)
{
    return W2C_CALL(w2c_l7StandardAt)(l4_word(s->scenario, SCN_SIDE), &at->x, &at->y);
}

static Point doubled(Point p)
{
    Point q = {(int16_t)(2 * p.x), (int16_t)(2 * p.y)};
    return q;
}

static int16_t target_city(const uint8_t *city)
{
    return W2C_CALL(w2c_l7CityAt)(l4_word(city, VECTOR_X), l4_word(city, VECTOR_Y));
}

static void target_sign(const Signs *s, const uint8_t *target)
{
    city_sign(s, target, making(target) ? SIGN_TARGET : SIGN_IDLE_TARGET);
}

/* Whether a city can take the armies of needed more; the chosen one is always there. */
static int has_room(int16_t i, int16_t city, int16_t needed)
{
    int16_t sources[MOST_SOURCES];
    if (needed < -1) return 1;
    return sources_of(i, sources) + (needed == -1 ? 1 : needed) <= MOST_SOURCES || i == city;
}

static void chosen_vectors(const Signs *s, int16_t chosen)
{
    const uint8_t *city = city_of(s, chosen);
    Point from = middle(city), at;
    int16_t sources[MOST_SOURCES];
    if (to_standard(city) && standard(s, &at)) {
        W2C_CALL(w2c_l4Figure)(at.x, at.y, 1);
        line(PEN_OUT, from, doubled(at));
    }
    if (to_city(city)) {
        const uint8_t *target = city_of(s, target_city(city));
        target_sign(s, target);
        line(PEN_OUT, from, middle(target));
    }
    int16_t count = sources_of(chosen, sources);
    for (int i = 0; i < count; ++i) {
        city_sign(s, city_of(s, sources[i]), SIGN_SOURCE);
        line(PEN_IN, from, middle(city_of(s, sources[i])));
    }
}

void w2c_drawSingleCityVectorMap(const uint8_t *area, int16_t city, int16_t needed, const uint8_t *whole,
    const uint8_t *marks, const uint8_t *scenario, uint8_t *work)
{
    const Signs s = {scenario, marks};
    Point at;
    background(area, whole, scenario);
    for (int16_t i = 0; i < l4_word(scenario, CITY_COUNT); ++i) {
        const uint8_t *one = city_of(&s, i);
        if (!own(&s, one) || !has_room(i, city, needed)) continue;
        if (i == city) city_sign(&s, one, making(one) ? SIGN_CHOSEN : SIGN_IDLE_CHOSEN);
        else city_sign(&s, one, making(one) ? SIGN_MAKING : SIGN_IDLE);
    }
    if (city >= 0) chosen_vectors(&s, city);
    if (standard(&s, &at) && !(city >= 0 && to_standard(city_of(&s, city)))) W2C_CALL(w2c_l4Figure)(at.x, at.y, 0);
    memset(work, 0, 0x30);
}

/* One city with all its lines; those at their other ends are then drawn too. */
static void city_vectors(const Signs *s, int16_t i, uint8_t *drawn)
{
    const uint8_t *city = city_of(s, i);
    int16_t sources[MOST_SOURCES], count = sources_of(i, sources);
    if (count > 0) target_sign(s, city);
    else city_sign(s, city, l4_word(city, CITY_VECTOR) ? SIGN_SOURCE : making(city) ? SIGN_MAKING : SIGN_IDLE);
    if (to_city(city)) {
        int16_t target = target_city(city);
        drawn[target] = 1;
        target_sign(s, city_of(s, target));
        line(PEN_OUT, middle(city_of(s, target)), middle(city));
    }
    for (int j = 0; j < count; ++j) {
        drawn[sources[j]] = 1;
        city_sign(s, city_of(s, sources[j]), SIGN_SOURCE);
        line(PEN_IN, middle(city_of(s, sources[j])), middle(city));
    }
}

void w2c_drawAllCitiesVectorMap(const uint8_t *area, int16_t chosen, const uint8_t *whole, const uint8_t *marks,
    const uint8_t *scenario, uint8_t *work)
{
    const Signs s = {scenario, marks};
    int planted = 0;
    Point at;
    background(area, whole, scenario);
    for (int16_t i = 0; i < l4_word(scenario, CITY_COUNT); ++i) {
        if (!own(&s, city_of(&s, i)) || work[i]) continue;
        city_vectors(&s, i, work);
        planted |= to_standard(city_of(&s, i));
    }
    if (standard(&s, &at)) {
        W2C_CALL(w2c_l4Figure)(at.x, at.y, (int16_t)planted);
        for (int16_t i = 0; planted && i < ALL_CITIES; ++i)
            if (to_standard(city_of(&s, i)) && own(&s, city_of(&s, i))) line(PEN_IN, middle(city_of(&s, i)), doubled(at));
    }
    if (chosen >= 0) {
        Point p = middle(city_of(&s, chosen));
        w2c_strategicFrame(p.x - 5, p.y - 4, p.y + 7, p.x + 6, 11, 11);
    }
    memset(work, 0, 0xf8);
}
