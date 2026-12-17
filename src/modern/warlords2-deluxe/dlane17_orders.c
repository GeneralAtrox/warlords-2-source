/* The AI's temporary group uses DOS far addresses in the army segment.
   The holes at offsets 4..63 and 96..99 in the working block remain untouched. */
#include "dlane17.h"
#include "dlane16_terrain.h"
#include "computer_neutral.h"

void w2d_setTestGroup(const int16_t *list, const uint8_t *armies, uint8_t *mode, uint8_t *group)
{
    int count = 0, least = 100;
    memset(group + 64, 0, 32);
    for (int i = 0; i < 8; ++i) {
        if (list[i] == -1) continue;
        int index = list[i] * 22;
        int moves = (int8_t)armies[index + 7];
        if (moves < least) least = moves;
        rmPutWord(group + 64 + count * 4, 0x8880 + index);
        rmPutWord(group + 66 + count * 4, 0x2dc1);
        ++count;
    }
    *mode = (uint8_t)(count > 1);
    rmPutWord(group, count);
    rmPutWord(group + 2, least);
    memcpy(group + 100, group + 64, 4);
}

int16_t w2d_collectAiGroup(int16_t x, int16_t y, int16_t *out, int16_t minimum, const uint8_t *side,
                           const int16_t *count, const uint8_t *armies, uint8_t *mode, uint8_t *group)
{
    int16_t list[8], n = 0;
    memset(list, 0xff, sizeof list);
    for (int16_t i = *count; i-- > 0;) {
        const uint8_t *army = armies + i * 22;
        if (army[5] != *side || rmWord(army) != x || rmWord(army + 2) != y) continue;
        if (minimum && (int8_t)army[7] < minimum) continue;
        list[n++] = i;
        if (n == 8) break;
    }
    if (n) w2d_setTestGroup(list, armies, mode, group);
    if (out) memcpy(out, list, sizeof list);
    return n;
}

int16_t w2d_collectAssignedGroup(int16_t x, int16_t y, int16_t *out, int16_t task, int16_t id,
                                 int16_t minimum, const uint8_t *side, const int16_t *count,
                                 const uint8_t *armies, uint8_t *mode, uint8_t *group)
{
    int16_t list[8], n = 0;
    memset(list, 0xff, sizeof list);
    for (int16_t i = *count; i-- > 0;) {
        const uint8_t *army = armies + i * 22;
        if (army[5] != *side || rmWord(army) != x || rmWord(army + 2) != y) continue;
        if (((army[14] >> 4) & 7) != task || (army[14] & 15) != id) continue;
        if (minimum && (int8_t)army[6] < minimum) continue;
        list[n++] = i;
        if (n == 8) break;
    }
    if (n) w2d_setTestGroup(list, armies, mode, group);
    if (out) memcpy(out, list, sizeof list);
    return n;
}

void w2d_setAiDestination(uint8_t *army, int16_t kind, int16_t id, const uint8_t *state)
{
    if (kind == 4) return;
    W2DPoint origin = rmPoint(army), dest = {-1, -1};
    if (kind == 1) {
        const uint8_t *city = state + 0x157d + 65 * id;
        dest = rmPoint(city);
        if ((int8_t)city[21] == rmWord(state + 0x110)) {
            ++dest.x;
            ++dest.y;
        } else {
            dest = w2d_nearestCityCorner(origin, dest);
        }
    } else if (kind == 2) {
        dest = rmPoint(state + 0xd02 + 29 * id);
    } else if (kind == 3) {
        dest = rmPoint(state + 0x811 + 31 * id);
    }
    if (dest.x == -1) dest.x = origin.x;
    if (dest.y == -1) dest.y = origin.y;
    rmPutPoint(army + 18, dest);
    W2D_CALL(w2d_l17_updateArmy)(army);
}

void w2d_updateHiddenCityFlag(int16_t city, uint8_t *plan, const uint8_t *cities, const uint8_t *flags)
{
    W2DPoint p = rmPoint(cities + 65 * city);
    for (int x = p.x - 1; x <= p.x + 2; ++x)
        for (int y = p.y - 1; y <= p.y + 2; ++y)
            if (flags[y * RM_WIDTH + x] & 0x20)
                plan[0x11e + city] &= 0xfe;
}

void w2d_updateHiddenStatus(const int16_t *hidden, const int16_t *count, uint8_t *plan)
{
    if (!*hidden) return;
    for (int16_t i = *count; i-- > 0;)
        if (plan[0x11e + i] & 1)
            W2D_CALL(w2d_l17_revealCity)(i);
}

void w2d_updateCitySearchStatus(const int16_t *count, uint8_t *plan, uint8_t *links)
{
    W2D_CALL(w2d_l17_refreshHidden)();
    for (int16_t i = *count; i-- > 0;) {
        if (plan[0x56 + i] != 2) continue;
        W2D_CALL(w2d_l17_neutralLinks)(i, links, NULL);
        for (int j = 5; j >= 0; --j) {
            if (links[j] == 255 || (plan[0x11e + links[j]] & 1)) continue;
            plan[0x56 + i] = 3;
            break;
        }
        memset(links, 0, 6);
    }
}

void w2d_saveStrategyPlans(int16_t file, const uint32_t *routes)
{
    for (int16_t i = 0; i < 8; ++i) {
        uint32_t plan = W2D_CALL(w2d_l17_sidePlan)(i);
        W2D_CALL(w2d_l17_writePlan)(file, plan, 1068);
    }
    W2D_CALL(w2d_l17_mapRoutes)();
    W2D_CALL(w2d_l17_writePlan)(file, *routes, 1200);
}

void w2d_loadStrategyPlans(int16_t file, const uint32_t *routes)
{
    for (int16_t i = 0; i < 8; ++i) {
        uint32_t plan = W2D_CALL(w2d_l17_sidePlan)(i);
        W2D_CALL(w2d_l17_readPlan)(file, plan, 1068);
    }
    W2D_CALL(w2d_l17_mapRoutes)();
    W2D_CALL(w2d_l17_readPlan)(file, *routes, 1200);
    W2D_CALL(w2d_l17_clearPaths)();
}

int16_t w2d_scanGarrisonTarget(int16_t x, int16_t y, const int16_t *scan)
{
    W2D_CALL(w2d_l17_scan)(15, x, y, scan[1], scan[0]);
    return W2D_CALL(w2d_l17_alternate)(x, y, 1);
}

int16_t w2d_chooseGarrisonTarget(int16_t city, int16_t x, int16_t y, const uint8_t *state,
                                 const int16_t *army, const int16_t *scan)
{
    int16_t odds = W2D_CALL(w2d_l17_predict)(x, y);
    int owner = state[0x1592 + 65 * city];
    int16_t attack = (int16_t)(owner == 15 || (state[0x153b + owner * 8 + rmWord(state + 0x110)] & 3) == 2);
    int human = rmWord(state + 0xd0 + 2 * owner) == 0;
    if (rmWord(state + 0x116) && human) attack = 1;
    if (owner != 15 && human && W2D_CALL(w2d_l17_aiDice)(1, 4, -1) == 0) attack = 1;
    if (attack && odds > 50) return city;
    W2D_CALL(w2d_l17_scan)(15, army[0], army[1], scan[1], scan[0]);
    int16_t other = W2D_CALL(w2d_l17_alternate)(x, y, attack);
    return other == -1 ? city : other;
}
