#include "dlane15_e.h"

enum { TERRAIN_CLASSES = 0x710, CITY_CLASS = 10, TARGETS = 0xe, POLICY = 0x5a, RAZE_FIRST = 1, SACK = 2,
       PILLAGE = 4 };

static const uint8_t *city_record(const uint8_t *state, int16_t city)
{
    return state + L15E_CITIES + L15E_CITY_SIZE * city;
}

static int16_t square_class(const uint8_t *state, const uint8_t *tiles, int16_t city)
{
    const uint8_t *at = city_record(state, city);
    uint16_t square = (uint16_t)(l15e_rd16(at, 2) * 0xe0 + l15e_rd16(at, 0) * 2);
    return (int8_t)state[TERRAIN_CLASSES + tiles[square]];
}

static const uint8_t *formation_record(const uint8_t *plan, int16_t formation)
{
    return plan + L15E_RECORDS + L15E_RECORD_SIZE * formation;
}

/* A target that is not a city square is swapped for the nearest of the formation's city targets. */
static int16_t nearest_city_target(int16_t formation, int16_t lead, int16_t target, const uint8_t *plan,
                                   const uint8_t *state, const uint8_t *tiles, const uint8_t *armies)
{
    int16_t nearest = 1000, best = -1, i;

    for (i = 0; i < 6; ++i) {
        int16_t city = l15e_rd16(formation_record(plan, formation), TARGETS + 2 * i), range;
        const uint8_t *army = armies + L15E_ARMY_SIZE * lead;
        if (city == -1)
            continue;
        range = W2D_CALL(w2d_l15e_distance)(l15e_rd16(army, 0), l15e_rd16(army, 2), l15e_rd16(city_record(state, city), 0),
                                            l15e_rd16(city_record(state, city), 2));
        if (range < nearest && square_class(state, tiles, city) == CITY_CLASS) {
            best = city;
            nearest = range;
        }
    }
    return best != -1 ? best : target;
}

/* 71cd:10a5. Sends the troops at the target. A lost stack or a failed attack ends the push (3); a city taken from a
   rival is razed first when the policy says so and more targets remain (going on to the next target razing names),
   else sacked or pillaged by the policy unless it is the side's capital, and settled (1). */
int16_t w2d_pressAssaultOnCityBlocks(int16_t formation, uint8_t *troops, int16_t target, const uint8_t *plan,
                                     const uint8_t *state, const uint8_t *tiles, const uint8_t *armies,
                                     const uint8_t *abort, const uint8_t *selected)
{
    int16_t lead = l15e_rd16(troops, 0);

    if (lead != -1 && square_class(state, tiles, target) != CITY_CLASS)
        target = nearest_city_target(formation, lead, target, plan, state, tiles, armies);
    for (;;) {
        const uint8_t *record = formation_record(plan, formation);
        int16_t goals = 0, prior, side, capital, i;
        const uint8_t *city;
        for (i = 0; i < 6; ++i)
            if (l15e_rd16(record, TARGETS + 2 * i) != -1)
                ++goals;
        for (i = 0; i < 8; ++i) {
            int16_t id = l15e_rd16(troops, 2 * i);
            if (id != -1 && (int8_t)armies[L15E_ARMY_SIZE * id + 5] != l15e_rd16(state, L15E_SIDE))
                l15e_wr16(troops, 2 * i, -1);
        }
        prior = (int8_t)city_record(state, target)[L15E_CITY_OWNER];
        W2D_CALL(w2d_l15e_assault)(troops, 1, target, 0);
        if (W2D_CALL(w2d_l15e_conquer)(l15e_rd16(selected, 0x12), l15e_rd16(selected, 0x14), 1) == 1) {
            W2D_CALL(w2d_l15e_loseStack)(1);
            W2D_CALL(w2d_l15e_checkCommanders)(formation);
            W2D_CALL(w2d_l15e_deselect)();
            return 3;
        }
        if (abort[0])
            return 3;
        W2D_CALL(w2d_l15e_checkCommanders)(formation);
        city = city_record(state, target);
        side = l15e_rd16(state, L15E_SIDE);
        if ((int8_t)city[L15E_CITY_OWNER] != side || side == prior) {
            W2D_CALL(w2d_l15e_deselect)();
            return 3;
        }
        capital = l15e_rd16(city, 0) == l15e_rd16(state, L15E_CAPITALS + 20 * side) &&
                  l15e_rd16(city, 2) == l15e_rd16(state, L15E_CAPITALS + 2 + 20 * side);
        record = formation_record(plan, formation);
        if (!capital && goals > 1 && (l15e_rd16(record, POLICY) & RAZE_FIRST)) {
            target = W2D_CALL(w2d_l15e_raze)(target, 0);
            if (target == -1) {
                W2D_CALL(w2d_l15e_deselect)();
                return 1;
            }
            continue;
        }
        if (!capital && (l15e_rd16(record, POLICY) & SACK))
            W2D_CALL(w2d_l15e_sack)(target);
        else if (!capital && (l15e_rd16(record, POLICY) & PILLAGE))
            W2D_CALL(w2d_l15e_pillage)(target);
        W2D_CALL(w2d_l15e_settle)(formation, target);
        if (abort[0])
            return 3;
        W2D_CALL(w2d_l15e_deselect)();
        return 1;
    }
}
