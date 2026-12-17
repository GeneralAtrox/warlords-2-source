#include "dlane15_e.h"

#include <string.h>

/* 71cd:1c7c. After a conquest the computer pillages the city when its policy allows it: always outside mode 2, when
   the former owner is a side with no level, or on an even roll when the pillage is worth 300 gold or more. */
void w2d_pillageComputerCityBlocks(int16_t city, const uint8_t *state, uint8_t *text)
{
    const uint8_t *record = state + L15E_CITIES + L15E_CITY_SIZE * city;
    int16_t amount = W2D_CALL(w2d_l15e_findPillageAmount)(city);
    int16_t side = l15e_rd16(state, L15E_SIDE);
    int pillage = 0;
    uint8_t former;

    if (l15e_rd16(state, L15E_MODES + 2 * side) != 2)
        pillage = 1;
    former = record[L15E_CITY_FORMER];
    if (former != L15E_NEUTRAL && l15e_rd16(state, L15E_LEVELS + 2 * former) == 0)
        pillage = 1;
    if (W2D_CALL(w2d_l15e_dice)(1, 2, -1) && amount >= 300)
        pillage = 1;
    if (!pillage || amount == 0)
        return;
    W2D_CALL(w2d_l15e_format)(text, L15E_DS(0xe39), record + L15E_CITY_NAME);
    W2D_CALL(w2d_l15e_report)(text);
    W2D_CALL(w2d_l15e_sendPillage)(side, city);
}

/* 71cd:1a8f. Unless forced, a city with three or more of the side's own cities within 45 of it is left alone (-1).
   With the raze option on, a city worth less than 900 gold is razed and the next target near it returned; any other
   city is sacked and -1 returned. */
int16_t w2d_razeComputerCityBlocks(int16_t city, int16_t forced, const uint8_t *state, uint8_t *text, uint8_t *work)
{
    const uint8_t *record = state + L15E_CITIES + L15E_CITY_SIZE * city;
    int16_t amount = W2D_CALL(w2d_l15e_findSackAmount)(city);
    int16_t side;

    if (!forced) {
        int16_t own = 0;
        int16_t i = 6;
        W2D_CALL(w2d_l15e_neighbors)(city, 0, work, work + 6);
        while (i-- != 0) {
            uint8_t neighbor = work[i];
            if (neighbor == 0xff)
                continue;
            if ((int8_t)state[L15E_CITIES + L15E_CITY_SIZE * neighbor + L15E_CITY_OWNER] != l15e_rd16(state, L15E_SIDE))
                continue;
            if (work[6 + i] < 45)
                ++own;
        }
        memset(work, 0, 12);
        if (own >= 3)
            return -1;
    }
    if (amount >= 900 || l15e_rd16(state, L15E_RAZE) == 0) {
        W2D_CALL(w2d_l15e_sack)(city);
        return -1;
    }
    W2D_CALL(w2d_l15e_format)(text, L15E_DS(0xe12), record + L15E_CITY_NAME);
    W2D_CALL(w2d_l15e_report)(text);
    side = l15e_rd16(state, L15E_SIDE);
    W2D_CALL(w2d_l15e_sendRaze)(side, city, 1);
    return W2D_CALL(w2d_l15e_retarget)(l15e_rd16(record, 0), l15e_rd16(record, 2));
}
