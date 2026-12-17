#include "dlane15_c.h"

/* Army record `index` of a table that starts at the first army record. */
static uint8_t *army_at(uint8_t *armies, int16_t index)
{
    return armies + (int32_t)index * L15C_ARMY_SIZE;
}

static int16_t flags_of(const uint8_t *army)
{
    return l15c_rd16(army, L15C_FLAGS);
}

/* 2.2.4 6ac8:02f2 (no arguments). Armies of the side marked 0x20 are planned again, heroes first, then the rest
   (6fc5:0f7c, until the halt byte ds:0xa8 is set). A hero is released instead while the side has a city in posture
   7, and so is a weak flyer (strength under 4) once more than seven flyers were planned. Planned armies still of
   the side are counted in the plan: flyers at 0x24, the others at 0x22. units is the unit table ds:0x8160, six
   bytes per type (byte 0: flies). */
void w2d_replanReservedArmiesBlocks(const uint8_t *state, uint8_t *armies, uint8_t *plan, const uint8_t *units,
                                    const uint8_t *halt)
{
    int16_t side = l15c_rd16(state, L15C_SIDE);
    int16_t city = l15c_rd16(state, L15C_CITY_COUNT);
    int16_t defended = 0;
    while (city-- != 0) {
        if ((int8_t)state[L15C_CITY_OWNER + L15C_CITY_SIZE * (uint16_t)city] == side &&
            plan[(uint16_t)(L15C_POSTURE + city)] == 7)
            defended = 1;
    }
    l15c_wr16(plan, L15C_GROUND, 0);
    l15c_wr16(plan, L15C_FLYING, 0);
    for (int16_t pass = 0; pass < 2; ++pass) {
        int16_t index = l15c_rd16(state, L15C_ARMY_COUNT);
        while (index-- != 0) {
            uint8_t *army = army_at(armies, index);
            int hero = army[L15C_TYPE] == L15C_HERO;
            if (army[L15C_OWNER] != (uint8_t)side || l15c_rd16(army, L15C_X) == -1 || !(flags_of(army) & 0x20))
                continue;
            if (hero ? pass != 0 : pass == 0)
                continue;
            int flies = units[6 * (int8_t)army[L15C_TYPE]] != 0;
            if ((hero && defended) ||
                (flies && l15c_rd16(plan, L15C_FLYING) > 7 && (int8_t)army[L15C_STRENGTH] < 4)) {
                army[L15C_TASK] &= 0xf0;
                army[L15C_TARGET] &= 1;
                l15c_wr16(army, L15C_FLAGS, (int16_t)(flags_of(army) & 0xffdf));
                W2D_CALL(w2d_l15c_updateArmy)(army);
                continue;
            }
            W2D_CALL(w2d_l15c_replan)(index, -1);
            if (*halt)
                break;
            if ((int8_t)army[L15C_OWNER] == l15c_rd16(state, L15C_SIDE)) {
                uint32_t at = units[6 * (int8_t)army[L15C_TYPE]] ? L15C_FLYING : L15C_GROUND;
                l15c_wr16(plan, at, (int16_t)(l15c_rd16(plan, at) + 1));
            }
        }
    }
}

/* 2.2.4 6ac8:04f4 (no arguments). Each army of the side marked 0x100 loses the mark and is sent (1762:173b). A hero
   then gathers the party on its square (73a3:15e5 into the 16-byte group, which is the original's stack buffer) and
   orders it (6ac8:1338) while it has at least three moves; the order is final when 1338 answers 0 or 1. It stops on
   the halt byte, or when the hero stays where it was with fewer moves than its base. */
void w2d_dispatchPendingHeroGroupsBlocks(const uint8_t *state, uint8_t *armies, const uint8_t *halt, uint8_t *group)
{
    int16_t index = l15c_rd16(state, L15C_ARMY_COUNT);
    while (index-- != 0) {
        uint8_t *army = army_at(armies, index);
        if (army[L15C_OWNER] != state[L15C_SIDE] || l15c_rd16(army, L15C_X) == -1 || !(flags_of(army) & 0x100))
            continue;
        l15c_wr16(army, L15C_FLAGS, (int16_t)(flags_of(army) & 0xfeff));
        W2D_CALL(w2d_l15c_updateArmy)(army);
        if (army[L15C_TYPE] != L15C_HERO)
            continue;
        for (int16_t going = 1; going;) {
            uint8_t task = army[L15C_TASK];
            if (!W2D_CALL(w2d_l15c_gather)(l15c_rd16(army, L15C_X), l15c_rd16(army, L15C_Y), group, task >> 4 & 7,
                                           task & 15, 0))
                break;
            if ((int8_t)army[L15C_MOVES] < 3)
                break;
            int16_t x = l15c_rd16(army, L15C_X), y = l15c_rd16(army, L15C_Y);
            int16_t result = W2D_CALL(w2d_l15c_mission)(group);
            if (result == 0 || result == 1)
                going = 0;
            if (*halt)
                break;
            if (l15c_rd16(army, L15C_X) == x && l15c_rd16(army, L15C_Y) == y &&
                (int8_t)army[L15C_MOVES] < (int8_t)army[L15C_BASE])
                break;
        }
    }
}

/* Each army of the side standing on the site with no task whose type carries others (unit byte 4) is marked 0x20
   and planned again (6fc5:0f7c). Returns 0 when the halt byte stops it, else 2. */
static int16_t replan_new_allies(const uint8_t *state, uint8_t *map, int16_t x, int16_t y, const uint8_t *units,
                                 const uint8_t *halt)
{
    int16_t index = l15c_rd16(state, L15C_ARMY_COUNT);
    while (index-- != 0) {
        uint8_t *army = army_at(map + L15C_ARMIES, index);
        if (army[L15C_OWNER] != state[L15C_SIDE] || (army[L15C_TASK] & 15) ||
            !units[6 * (int8_t)army[L15C_TYPE] + 4] || l15c_rd16(army, L15C_X) != x || l15c_rd16(army, L15C_Y) != y)
            continue;
        l15c_wr16(army, L15C_FLAGS, (int16_t)(flags_of(army) | 0x20));
        W2D_CALL(w2d_l15c_replan)(index, -1);
        if (*halt)
            return 0;
    }
    return 2;
}

/* 2.2.4 6ac8:17e0 (army, site). Returns 0 unless the army stands on the site with moves left, 2 if the square is no
   searchable site (a site class tile, a temple or one not yet searched). Otherwise the army becomes the selected one
   (far pointer ds:0x804c) and the site is searched (a979:0000); a temple asks for the quest news (9fbe:0d08) while
   quests are on and the side has none. A hero's party (ds:0x8028, ds:0x7fe8 entries) loses flag 0x40, and on an
   allied site of a hidden map the new allies there are planned. Returns 0 for any other army or on the halt byte. */
int16_t w2d_searchSiteAtArmyBlocks(int16_t army, int16_t site, const uint8_t *state, uint8_t *map, uint8_t *selected,
                                   const uint8_t *group, const uint8_t *group_count, const uint8_t *units,
                                   const uint8_t *halt)
{
    uint16_t ruin = (uint16_t)(L15C_RUIN_SIZE * site);
    int16_t x = l15c_rd16(state, L15C_RUIN_X + ruin), y = l15c_rd16(state, L15C_RUIN_Y + ruin);
    uint8_t *record = army_at(map + L15C_ARMIES, army);
    if (l15c_rd16(record, L15C_X) != x || l15c_rd16(record, L15C_Y) != y || !(int8_t)record[L15C_MOVES])
        return 0;
    const uint8_t *tile = map + (uint16_t)(0xe0 * y + 2 * x);
    if (state[L15C_CLASSES + tile[0]] != 11 || (state[L15C_RUIN_KIND + ruin] != 1 && (tile[1] >> 6 & 1)))
        return 2;
    l15c_wr16(selected, 0, (int16_t)(L15C_ARMIES + L15C_ARMY_SIZE * army));
    l15c_wr16(selected, 2, L15C_ARMY_SEGMENT);
    W2D_CALL(w2d_l15c_visit)();
    if (state[L15C_RUIN_KIND + ruin] == 1 && l15c_rd16(state, L15C_QUESTS_ON) &&
        !l15c_rd16(state, (uint16_t)(L15C_QUEST_DONE + L15C_QUEST_SIZE * l15c_rd16(state, L15C_SIDE))))
        W2D_CALL(w2d_l15c_questNews)(1);
    if (record[L15C_TYPE] != L15C_HERO)
        return 0;
    for (int16_t i = 0; i < l15c_rd16(group_count, 0); ++i) {
        uint16_t offset = (uint16_t)l15c_rd16(group, 4u * (uint16_t)i);
        if (!offset && !l15c_rd16(group, 4u * (uint16_t)i + 2))
            continue;
        uint8_t *member = map + offset;
        if (l15c_rd16(member, L15C_X) != -1)
            l15c_wr16(member, L15C_FLAGS, (int16_t)(flags_of(member) & 0xffbf));
    }
    if (!l15c_rd16(state, L15C_HIDDEN) || state[L15C_RUIN_KIND + ruin] != 5)
        return 2;
    return replan_new_allies(state, map, x, y, units, halt);
}
