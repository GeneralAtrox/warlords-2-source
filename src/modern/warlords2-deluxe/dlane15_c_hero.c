#include "dlane15_c.h"

/* The hero planner's table (far pointer argument): army indices at 0, home cities at 0xc, the chosen enemy city at
   0x38. Hero planning reads and orders the hero's army record. */
enum { HEROES_CITY = 0xc, HEROES_ENEMY = 0x38 };

static const uint8_t *hero_army(const uint8_t *heroes, int16_t slot, const uint8_t *armies)
{
    return armies + (int32_t)l15c_rd16(heroes, 2u * (uint16_t)slot) * L15C_ARMY_SIZE;
}

/* Moves the selected army (far pointer ds:0x804c into the army records) to its order (6e89:0000). */
static void move_selected(const uint8_t *armies, const uint8_t *selected)
{
    const uint8_t *army = armies + ((uint16_t)l15c_rd16(selected, 0) - L15C_ARMIES);
    W2D_CALL(w2d_l15c_move)(l15c_rd16(army, L15C_ORDER_X), l15c_rd16(army, L15C_ORDER_Y), 0);
}

/* 2.2.4 6c6e:0e7b (slot, heroes). The hero of the slot gathers the party on its square (73a3:15e5 into the 16-byte
   group, the original's stack buffer) and attacks the chosen enemy city (73a3:0c3b with mode 1, then the move).
   A hero whose whole home garrison is the party stays while an enemy army is nearer than 10 squares (15 after
   turn 5). The result is always 0. */
int16_t w2d_sendHeroAgainstCityBlocks(int16_t slot, const uint8_t *heroes, const uint8_t *armies, const uint8_t *plan,
                                      const uint8_t *selected, uint8_t *group)
{
    const uint8_t *army = hero_army(heroes, slot, armies);
    int16_t city = l15c_rd16(heroes, HEROES_ENEMY);
    int16_t home = l15c_rd16(heroes, HEROES_CITY + 2u * (uint16_t)slot);
    uint8_t task = army[L15C_TASK];
    int16_t x = l15c_rd16(army, L15C_X), y = l15c_rd16(army, L15C_Y);
    int16_t party = W2D_CALL(w2d_l15c_gather)(x, y, group, task >> 4 & 7, task & 15, 12);
    if (!party)
        return 0;
    if (home != -1 && plan[(uint16_t)(L15C_GARRISON + home)] == party) {
        int16_t enemy = W2D_CALL(w2d_l15c_nearest)(x, y, -1);
        int16_t safe = W2D_CALL(w2d_l15c_turn)() > 5 ? 15 : 10;
        if (safe > enemy)
            return 0;
    }
    W2D_CALL(w2d_l15c_assault)(group, 1, city, 0);
    move_selected(armies, selected);
    return 0;
}

/* 2.2.4 6c6e:0fbc (slot, heroes). The side's quest (12-byte records at 0x1103: type +2, city +6) of type 4 or 5
   names a city not marked taken (plan 0x11e bit 0). The hero gathers up to eight armies on its square (73a3:14ec);
   it needs one, or two for an owned city after turn 7. Unless the hero is already ordered to that city, the
   attack must be forecast at 75 or more (73a3:1833). The debug line is formatted (ds:0x99ee from ds:0xce7, with
   the distance word left in the original's frame when it was not measured, and ds:0x7fe6, ds:0x7fe4) and noted
   (73a3:1986), then the party attacks the city. Returns 1 unless the halt byte ds:0xa8 is set. */
int16_t w2d_pursueHeroQuestCityBlocks(int16_t slot, const uint8_t *heroes, const uint8_t *state,
                                      const uint8_t *armies, const uint8_t *plan, const uint8_t *selected,
                                      const uint8_t *halt, const uint8_t *bonus, const uint8_t *text,
                                      const uint8_t *format, uint8_t *group, uint8_t *distance)
{
    const uint8_t *army = hero_army(heroes, slot, armies);
    uint16_t quest = (uint16_t)(L15C_QUEST_SIZE * l15c_rd16(state, L15C_SIDE));
    int16_t type = l15c_rd16(state, (uint16_t)(L15C_QUEST_TYPE + quest));
    if (type != 4 && type != 5)
        return 0;
    int16_t city = l15c_rd16(state, (uint16_t)(L15C_QUEST_CITY + quest));
    uint16_t record = (uint16_t)(L15C_CITY_SIZE * city);
    int16_t cx = l15c_rd16(state, (uint16_t)(L15C_CITY_X + record));
    int16_t cy = l15c_rd16(state, (uint16_t)(L15C_CITY_Y + record));
    if (plan[(uint16_t)(L15C_MARKS + city)] & 1)
        return 0;
    int16_t needed = state[(uint16_t)(L15C_CITY_OWNER + record)] == 15 || W2D_CALL(w2d_l15c_turn)() < 8 ? 1 : 2;
    int16_t x = l15c_rd16(army, L15C_X), y = l15c_rd16(army, L15C_Y);
    if (W2D_CALL(w2d_l15c_gatherParty)(x, y, group, 8) < needed)
        return 0;
    if ((army[L15C_TASK] & 15) != 1 || (army[L15C_TARGET] >> 1 & 0x7f) != city) {
        l15c_wr16(distance, 0, W2D_CALL(w2d_l15c_distance)(cx, cy, x, y));
        if (W2D_CALL(w2d_l15c_predict)(l15c_rd16(state, (uint16_t)(L15C_CITY_X + record)),
                                       l15c_rd16(state, (uint16_t)(L15C_CITY_Y + record))) < 75)
            return 0;
    }
    W2D_CALL(w2d_l15c_format)(text, format, (int16_t)(city + 1), l15c_rd16(distance, 0), l15c_rd16(bonus, 2),
                              l15c_rd16(bonus, 0));
    W2D_CALL(w2d_l15c_note)(text, x, y);
    W2D_CALL(w2d_l15c_assault)(group, 1, city, 0);
    move_selected(armies, selected);
    return !*halt;
}
