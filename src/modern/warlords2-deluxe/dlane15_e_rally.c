#include "dlane15_e.h"

#include <string.h>

static uint8_t *formation_record(uint8_t *plan, int16_t formation)
{
    return plan + L15E_RECORDS + L15E_RECORD_SIZE * formation;
}

static int8_t city_owner(const uint8_t *state, uint16_t city)
{
    return (int8_t)state[L15E_CITIES + L15E_CITY_SIZE * city + L15E_CITY_OWNER];
}

static int16_t city_word(const uint8_t *state, int16_t city, int16_t field)
{
    return l15e_rd16(state, L15E_CITIES + L15E_CITY_SIZE * (uint32_t)(uint16_t)city + (uint32_t)field);
}

/* 71cd:0694. Cancels the formation with the highest turn counter, the oldest campaign (the last one on a tie). */
void w2d_cancelOldestAssaultBlocks(uint8_t *plan)
{
    int16_t oldest = -1, age = -1;
    int16_t i = l15e_rd16(plan, L15E_GROUPS);

    while (i-- != 0) {
        int16_t counter = l15e_rd16(formation_record(plan, i), 0);
        if (counter != 0 && counter > age) {
            age = counter;
            oldest = i;
        }
    }
    if (oldest != -1)
        W2D_CALL(w2d_l15e_cancelPlan)(oldest, 2);
}

/* 71cd:033d. Moves a formation's rally to the nearest neighbouring city of the side that is no other formation's
   rally (1). With none the campaign is cancelled (0). */
int16_t w2d_moveAssaultRallyBlocks(int16_t formation, uint8_t *plan, const uint8_t *state, uint8_t *work)
{
    int16_t best = -1, nearest = 1000;
    int16_t rally = l15e_rd16(formation_record(plan, formation), 4);
    int16_t x = city_word(state, rally, 0), y = city_word(state, rally, 2);
    int16_t i = 6;

    W2D_CALL(w2d_l15e_neighbors)(rally, 0, work, work + 6);
    while (i-- != 0) {
        int16_t city = work[i], range;
        if (city == 0xff)
            continue;
        if (city_owner(state, (uint16_t)city) != l15e_rd16(state, L15E_SIDE))
            continue;
        if (W2D_CALL(w2d_l15e_isRally)(city))
            continue;
        range = W2D_CALL(w2d_l15e_distance)(city_word(state, city, 0), city_word(state, city, 2), x, y);
        if (range < nearest) {
            nearest = range;
            best = city;
        }
    }
    memset(work, 0, 12);
    if (best != -1) {
        l15e_wr16(formation_record(plan, formation), 4, best);
        return 1;
    }
    W2D_CALL(w2d_l15e_cancelPlan)(formation, 1);
    return 0;
}

/* 71cd:18ff. For each former rally of the formation still held by the side with no rival city within 25 of it: its
   garrison is arranged, and when more than three spare armies stand beside it they march to the current rally. */
void w2d_forwardRallyReservesBlocks(int16_t formation, const uint8_t *plan, const uint8_t *state,
                                    const uint8_t *abort, const uint8_t *selected, uint8_t *work)
{
    const uint8_t *record = plan + L15E_RECORDS + L15E_RECORD_SIZE * formation;
    int16_t rally = l15e_rd16(record, 4);
    int16_t speed = l15e_rd16(record, 0x58);
    int16_t slot;

    for (slot = 0; slot < 6; ++slot) {
        int16_t city = l15e_rd16(plan + L15E_RECORDS + L15E_RECORD_SIZE * formation, 0x46 + 2 * slot);
        int16_t threats = 0, n = 6, spare;
        if (city == -1 || city == rally || city_owner(state, (uint16_t)city) != l15e_rd16(state, L15E_SIDE))
            continue;
        W2D_CALL(w2d_l15e_neighbors)(city, 0, work, work + 6);
        while (n-- != 0) {
            uint8_t other = work[n];
            int8_t owner;
            if (other == 0xff)
                continue;
            owner = city_owner(state, other);
            if (owner == L15E_NEUTRAL || owner == l15e_rd16(state, L15E_SIDE))
                continue;
            if (work[6 + n] < 25)
                ++threats;
        }
        memset(work, 0, 12);
        if (threats != 0)
            continue;
        W2D_CALL(w2d_l15e_garrison)(city, 1);
        if (abort[0])
            return;
        spare = W2D_CALL(w2d_l15e_gather)((int16_t)(city_word(state, city, 0) + 1), city_word(state, city, 2),
                                          work + 12, 0, 0, speed);
        if (spare > 3) {
            W2D_CALL(w2d_l15e_assault)(work + 12, 1, rally, 0);
            W2D_CALL(w2d_l15e_moveSelected)(l15e_rd16(selected, 0x12), l15e_rd16(selected, 0x14), 0);
            if (abort[0]) {
                memset(work + 12, 0, 16);
                return;
            }
        }
        memset(work + 12, 0, 16);
    }
}
