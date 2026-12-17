#include "dlane17.h"
#include "dlane16_terrain.h"
#include "production.h"
#include "scenario_garrison.h"

static int treasury(const uint8_t *state)
{
    return rmWord(state + 0x185 + rmWord(state + 0x110) * 20);
}

int16_t w2d_startAiProduction(int16_t city, int16_t type, int16_t rally,
    int16_t order, uint8_t *state)
{
    uint8_t *c = state + 0x157d + city * 65;
    int slot = w2d_findCityProductionSlot((const W2DCityRecord *)c, type);
    if (treasury(state) < (int8_t)c[38 + slot] + 30 && W2D_CALL(w2d_l17_cityTotal)() > 5)
        return 0;
    c[44] = (uint8_t)type;
    c[45] = c[26 + slot];
    if (rally)
        W2D_CALL(w2d_l17_restoreRally)(city, order);
    else
        rmPutWord(c + 49, 0);
    W2D_CALL(w2d_l17_updateCity)(city);
    return 1;
}

int16_t w2d_chooseAiProduction(int16_t city, int16_t mode, int16_t rally,
    int16_t query, const uint8_t *state, const uint8_t *traits)
{
    int side = rmWord(state + 0x110);
    int advantage = rmWord(state + 0xf0 + 2 * side);
    const W2DCityRecord *c = (const W2DCityRecord *)(state + 0x157d + 65 * city);
    int16_t type = (int16_t)w2d_bestCityProductionType(c, mode, (const uint8_t (*)[6])traits, advantage);
    if (query)
        return type;
    if (type == -1)
        return 0;
    W2D_CALL(w2d_l17_startProduction)(city, type, (int16_t)(rally != -1), rally == -1 ? 0 : rally);
    return 1;
}

int16_t w2d_weakestProductionSlot(int16_t city, const uint8_t *state, const uint8_t *traits)
{
    const uint8_t *c = state + 0x157d + city * 65;
    int16_t worst = -1;
    int low = 10;
    for (int16_t i = 0; i < 4; ++i) {
        int type = (int8_t)c[22 + i];
        int score;
        if (type == -1)
            return i;
        score = (int8_t)c[30 + i] + (traits[6 * type + 5] == 1 ? 2 : 0);
        if (score < low) {
            low = score;
            worst = i;
        }
    }
    return worst;
}

void w2d_buyAiProduction(int16_t city, uint8_t *state, const uint8_t *traits, uint8_t *plan, uint8_t *stats)
{
    uint8_t *c = state + 0x157d + city * 65;
    int16_t slot = W2D_CALL(w2d_l17_replaceSlot)(city);
    W2D_CALL(w2d_l17_openUnits)();
    for (int16_t type = 0; type < 29; ++type) {
        int16_t id;
        if (!traits[6 * type] || traits[6 * type + 4])
            continue;
        /* 1439 and 143b converge even when this unit is already installed. */
        id = W2D_CALL(w2d_l17_getPrice)(type, stats, stats + 2, stats + 4, stats + 6, stats + 8);
        if ((int16_t)(rmWord(stats + 6) + 30) > treasury(state))
            continue;
        W2D_CALL(w2d_l17_buyUnit)(city, slot, id);
        W2D_CALL(w2d_l17_syncCity)(city);
        plan[0x11e + city] |= 2;
        c[45] = 0;
        rmPutWord(c + 49, 0);
        W2D_CALL(w2d_l17_updateCity)(city);
        break;
    }
    W2D_CALL(w2d_l17_closeUnits)();
    memset(stats, 0, 10);
}

void w2d_rmAddAllyProduction(uint8_t *cities, int16_t *count, uint32_t *seed, uint8_t *stats)
{
    uint8_t picked[100] = {0};
    int left = *count < 31 ? w2d_scenarioDice(seed, 1, 4, 0) : w2d_scenarioDice(seed, 2, 3, 0);
    for (int tries = 0; left > 0 && tries < 100; ++tries) {
        int index = w2d_scenarioDice(seed, 1, *count, -1);
        uint8_t *c = cities + index * 65;
        int slot;
        int16_t type;
        if (picked[index])
            continue;
        slot = w2d_countCityProduction((const W2DCityRecord *)c);
        if (slot >= 4)
            continue;
        type = W2D_CALL(w2d_l17_chooseAlly)(1);
        W2D_CALL(w2d_l17_unitStats)(type, stats);
        c[22 + slot] = (uint8_t)type;
        c[26 + slot] = stats[24];
        c[38 + slot] = stats[26];
        c[30 + slot] = stats[22];
        c[34 + slot] = stats[28];
        picked[index] = 1;
        --left;
    }
    memset(stats, 0, 62);
}

void w2d_rmAddCapitalProduction(uint8_t *state, const uint8_t *traits, uint32_t *seed, uint8_t *stats)
{
    for (int side = 0; side < 8; ++side) {
        const uint8_t *home = state + 0x189 + 20 * side;
        int city = W2D_CALL(w2d_l17_getCity)(rmWord(home), rmWord(home + 2));
        uint8_t *types;
        int slot = 0, attempts = 0;
        if (city < 0)
            continue;
        types = state + 0x1593 + city * 65;
        while (slot < 3 && (int8_t)types[slot] >= 0)
            ++slot;
        while (attempts < 40) {
            int16_t type = w2d_scenarioDice(seed, 1, 28, -1);
            if (type == 5 || traits[6 * type + 4])
                continue;
            ++attempts;
            if (memchr(types, type, 4))
                continue;
            W2D_CALL(w2d_l17_unitStats)(type, stats);
            if (rmWord(stats + 22) >= 5) {
                if (attempts < 40)
                    types[slot] = (uint8_t)type;
                break;
            }
        }
    }
    memset(stats, 0, 62);
}
