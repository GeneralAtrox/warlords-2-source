#include "random_map.h"
#include "pilot_r.h"
#include "startup.h"

static void setSlot(uint8_t *city, int slot, const uint8_t *row)
{
    city[22 + slot] = row[0];
    city[26 + slot] = row[10];
    city[30 + slot] = row[8];
    city[34 + slot] = row[14];
    city[38 + slot] = row[12];
}

static int eligible(const uint8_t *row, const uint8_t *nearby, int home, int extra)
{
    int terrain = w2c_bridgeWord(row, 6);
    if (!extra && w2c_bridgeWord(row, 0) == 5 && !nearby[0]) return 0;
    return w2c_bridgeWord(row, 4) == home || terrain == 7 ||
           (terrain == RM_FOREST && nearby[2]) || (terrain == RM_HILL && nearby[6]) ||
           (!extra && terrain == RM_SHORE && nearby[0]);
}

/* 513d:161d. Selection is in RANDOM.DAT order. The 29 cached rows
   are refreshed before each city, including when it gets the fallback. */
void w2c_randomMapCityProduction(W2cRandom *r, uint8_t *ws, uint8_t *cities, int16_t index, int16_t value,
                                 const uint8_t *nearby, const uint8_t *traits, const int16_t *allies,
                                 uint8_t **types, uint8_t **locked)
{
    uint8_t *city = cities + 65 * index;
    W2cPoint p = w2c_bridgePoint(city, 0);
    int sector = p.x / 28 + 4 * (p.y / 78);
    int home = w2c_bridgeWord(ws, 0x1d72 + 2u * sector);
    int count = value / 2 + w2c_dice(r, 1, 4, -1) + nearby[2] + nearby[6];
    if (count > 4) count = 4;
    if (count < 1) count = 0;
    *locked = *types;
    uint8_t *rows = ws + 0x1d82;
    for (int i = 0; i < 29; ++i) {
        uint8_t *row = rows + 16 * i;
        uint8_t stats[W2C_TYPE_BYTES] = {0};
        w2c_armytypeLookup(*locked, w2c_bridgeWord(row, 0), stats);
        for (unsigned field = 0; field < 4; ++field)
            w2c_bridgePut(row, 8 + field * 2, w2c_bridgeWord(stats, 22 + field * 2));
    }
    int used = 0;
    for (int i = 0; i < 29 && used < count; ++i) {
        const uint8_t *row = rows + i * 16;
        int type = w2c_bridgeWord(row, 0);
        if ((unsigned)type >= 29 || (!*allies && traits[type * 6 + 4])) continue;
        if (w2c_dice(r, 1, 10, -1) < w2c_bridgeWord(row, 2) && eligible(row, nearby, home, 0))
            setSlot(city, used++, row);
    }
    if (!used) setSlot(city, used++, rows);
    if (value > 6 && w2c_dice(r, 1, 10, -1) < 5 && used < 4) {
        for (int i = 0; i < used; ++i)
            if (traits[city[22 + i] * 6]) count = used;
        for (int i = 0; i < 29 && used < count; ++i) {
            const uint8_t *row = rows + 16 * i;
            int type = w2c_bridgeWord(row, 0);
            if ((unsigned)type < 29 && traits[6 * type] && !traits[6 * type + 4] &&
                eligible(row, nearby, home, 1)) {
                setSlot(city, used++, row);
                break;
            }
        }
    }
    while (used < 4) city[22 + used++] = 255;
}

void w2c_configureRandomCities(W2cRandom *r, uint8_t *ws, uint8_t *scenario, uint8_t *nearby,
                               const uint8_t *traits, const int16_t *allies, uint8_t **handle, uint8_t **locked)
{
    static const int16_t terrain[] = {RM_SHORE, RM_FOREST, 0, RM_HILL, RM_MARSH};
    uint8_t *cities = scenario + RM_CITIES;
    int n = w2c_bridgeWord(scenario, RM_COUNT);
    for (int16_t i = 0; i < n; ++i) {
        for (int j = 0; j < 10; ++j) nearby[j] = 0;
        uint8_t *city = cities + i * 65;
        W2cPoint p = w2c_bridgePoint(city, 0);
        for (int j = 0; j < 5; ++j) {
            for (int k = 0; k < 4; ++k) {
                if (w2c_terrainNear((int16_t)(p.x + k % 2), (int16_t)(p.y + k / 2), terrain[j], ws)) {
                    nearby[2 * j] = 1;
                    break;
                }
            }
        }
        int16_t value = w2c_randomCityValue(r, cities, nearby, i);
        w2c_randomMapCityEconomy(r, ws, nearby, cities, i, value);
        w2c_randomMapCityProduction(r, ws, cities, i, value, nearby, traits,
                                    allies, handle, locked);
    }
    if (*allies)
        w2c_randomAddProduction(r, traits + 4, *handle, scenario + RM_COUNT, cities);
    w2c_grantCapitalUnitType(r, scenario + RM_SIDES, cities, traits + 4, handle, locked);
}
