#include "dlane17.h"
#include "dlane16_terrain.h"
#include "scenario_world.h"

static int suitable(int terrain, const uint8_t *kind)
{
    return terrain == 7 || (terrain == 4 && kind[1]) || (terrain == 5 && kind[3]);
}

static void setUnit(uint8_t *city, int slot, const uint8_t *unit)
{
    city[22 + slot] = unit[0];
    city[26 + slot] = unit[10];
    city[38 + slot] = unit[12];
    city[30 + slot] = unit[8];
    city[34 + slot] = unit[14];
}

void w2d_rmSetProduction(int16_t index, int16_t level, uint8_t *cities, const uint8_t *kind,
    const int16_t *option, const uint8_t *traits, uint8_t *ws, uint32_t *seed)
{
    uint8_t *city = cities + index * 65;
    uint8_t *units = ws + 0x1d82;
    int zone = rmWord(city) / 28 + 4 * (rmWord(city + 2) / 78);
    int region = rmWord(ws + 0x1d72 + zone * 2);
    int n = 0;
    int limit = level / 2 + w2d_scenarioDice(seed, 1, 4, -1) + !!kind[1] + !!kind[3];
    if (limit > 4) limit = 4;
    if (limit < 1) limit = 0;
    W2D_CALL(w2d_l17_openUnits)();
    for (int i = 0; i < 29; ++i) {
        uint8_t *unit = units + 16 * i;
        W2D_CALL(w2d_l17_readUnit)(rmWord(unit), unit + 10, unit + 8, unit + 12, unit + 14);
    }
    W2D_CALL(w2d_l17_closeUnits)();
    for (int i = 0; i < 29 && n < limit; ++i) {
        uint8_t *unit = units + 16 * i;
        int type = rmWord(unit), terrain = rmWord(unit + 6);
        if (!*option && traits[6 * type + 4]) continue;
        if (w2d_scenarioDice(seed, 1, 10, -1) >= rmWord(unit + 2)) continue;
        if (type == 5 && !kind[0]) continue;
        if (suitable(terrain, kind) || (terrain == 3 && kind[0]) || rmWord(unit + 4) == region)
            setUnit(city, n++, unit);
    }
    if (!n)
        setUnit(city, n++, units);
    if (level > 6 && w2d_scenarioDice(seed, 1, 10, -1) < 5 && n < 4) {
        for (int i = 0; i < n; ++i)
            if (traits[6 * city[22 + i]]) limit = n;
        for (int i = 0; i < 29 && n < limit; ++i) {
            uint8_t *unit = units + i * 16;
            int type = rmWord(unit);
            if (traits[6 * type] && !traits[6 * type + 4] &&
                (rmWord(unit + 4) == region || suitable(rmWord(unit + 6), kind))) {
                setUnit(city, n++, unit);
                break;
            }
        }
    }
    for (; n < 4; ++n)
        city[22 + n] = 0xff;
}

void w2d_rmPopulateCities(int16_t *count, uint8_t *cities, uint8_t *kind, uint8_t *ws,
    const int16_t *option)
{
    static const int16_t terrain[] = {3, 4, 0, 5, 8};
    for (int16_t i = 0; i < *count; ++i) {
        int16_t x = rmWord(cities + 65 * i), y = rmWord(cities + 65 * i + 2);
        int16_t level;
        for (int k = 0; k < 5; ++k) {
            kind[k] = 0;
            for (int corner = 0; corner < 4; ++corner) {
                if (w2d_rmTypeAdjoins(ws, (int16_t)(x + corner % 2), (int16_t)(y + corner / 2), terrain[k])) {
                    kind[k] = 1;
                    break;
                }
            }
        }
        level = W2D_CALL(w2d_l17_cityValue)(i);
        W2D_CALL(w2d_l17_describeCity)(i, level);
        W2D_CALL(w2d_l17_production)(i, level);
    }
    if (*option)
        W2D_CALL(w2d_l17_allies)();
    W2D_CALL(w2d_l17_capitalUnits)();
}
