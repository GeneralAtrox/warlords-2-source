#include "dlane20_d.h"

/* A finished quest's reward (Deluxe 2.2.4, segment 9fbe): the choice of an item, a ruin's map, allies or gold
   (1a08 with the ruin test 1d73), and granting it (1e2d). */

enum { REWARD_ITEM = 0, REWARD_RUIN = 1, REWARD_GOLD = 2, REWARD_ALLIES = 3 };
enum { UNIT_SIZE = 6, UNIT_KINDS = 0x1c, UNIT_ALLY = 4, UNIT_HOME = 0, ALLY_SPECIAL = 2, PLAYER_COMPUTER = 1,
       RICH = 600, GOLD_CAP = 30000, FAR_AWAY = 10000, ITEM_HELD = 3, HERO_EXPERIENCE = 10, EVENT_QUEST_DONE = 2 };

/* Whether item i may be given: on no one (state 0), the item test passes, and items 0..7 belong to their side. */
static int item_free(const uint8_t *state, int16_t item, int16_t side)
{
    if (state[L20D_ITEMS + L20D_ITEM_SIZE * item + L20D_ITEM_STATE] != 0)
        return 0;
    if (!l20d_item_test(state, item))
        return 0;
    return item >= 8 || side == item;
}

/* 2.2.4 9fbe:1d73: whether ruin i can be the map reward: it holds a treasure (+0x1b), the side has not explored
   it (bit side of +0x1d), its kind (+0x18) is neither 0 nor 1 and its tile's flag 0x40 is clear. */
int16_t w2d_isQuestRewardRuin(int16_t ruin, const uint8_t *state, const uint8_t *map)
{
    int32_t at = L20D_RUINS + L20D_RUIN_SIZE * ruin;
    int16_t x = l20d_rd16(state, at), y = l20d_rd16(state, at + 2);
    if (l20d_rd16(state, at + L20D_RUIN_TREASURE) == 0)
        return 0;
    if ((uint16_t)l20d_rd16(state, at + L20D_RUIN_SEEN) & l20d_side_bit(state))
        return 0;
    if (state[at + L20D_RUIN_KIND] == 0)
        return 0;
    if (state[at + L20D_RUIN_KIND] == 1)
        return 0;
    if (map[(uint16_t)((uint16_t)(y * L20D_ROW + x * 2) + 1)] & 0x40)
        return 0;
    return 1;
}

/* The nearest map-reward ruin to the hero (largest of the two axis distances). */
static int16_t nearest_ruin(const uint8_t *state, const uint8_t *hero)
{
    int16_t best = FAR_AWAY, at = 0;
    for (int16_t i = 0; l20d_rd16(state, L20D_RUIN_COUNT) > i; ++i) {
        if (!W2D_CALL(w2d_l20_d_rewardRuin)(i))
            continue;
        int32_t r = L20D_RUINS + L20D_RUIN_SIZE * i;
        int16_t dx = l20d_abs16((int16_t)(l20d_rd16(state, r) - l20d_rd16(hero, 0)));
        int16_t dy = l20d_abs16((int16_t)(l20d_rd16(state, r + 2) - l20d_rd16(hero, 2)));
        int16_t d = dx > dy ? dx : dy;
        if (d < best) {
            best = d;
            at = i;
        }
    }
    return at;
}

/* 2.2.4 9fbe:1a08: picks the reward of the side's finished quest and writes its value: an item (one in three
   when one is free; the n-th free item), else a ruin's map (one in three when no item is free and a ruin
   qualifies; the nearest), else allies (1d3+2; only when the hero stands in a city or no ally unit
   type is special, and when the side has 600 gold or a coin toss says so), else gold (2d1000+1000). Answers the
   kind. A computer side on a hidden or fogged map gets no item or ruin. units is the 6-byte table ds:0x8160. */
int16_t w2d_chooseQuestReward(uint8_t *value, const uint8_t *state, const uint8_t *armies, const uint8_t *map,
                              const uint8_t *units)
{
    int16_t side = l20d_rd16(state, L20D_SIDE), allies = 1, items = 0, ruins = 0, i;
    const uint8_t *hero = l20d_quest_hero(state, armies);
    if (l20d_class_at(state, map, l20d_rd16(hero, 0), l20d_rd16(hero, 2)) != L20D_CITY_CLASS)
        for (i = 0; i < UNIT_KINDS; ++i)
            if (units[UNIT_SIZE * i + UNIT_ALLY] == ALLY_SPECIAL && units[UNIT_SIZE * i + UNIT_HOME] == 0)
                allies = 0;
    for (i = 0; i < L20D_ITEM_COUNT; ++i)
        if (item_free(state, i, side))
            ++items;
    for (i = 0; l20d_rd16(state, L20D_RUIN_COUNT) > i; ++i)
        if (W2D_CALL(w2d_l20_d_rewardRuin)(i))
            ++ruins;
    if ((l20d_rd16(state, L20D_HIDDEN) != 0 || l20d_rd16(state, L20D_FOG) != 0) &&
        l20d_rd16(state, L20D_PLAYER + 2 * side) == PLAYER_COMPUTER)
        items = ruins = 0;
    if (items > 0 && W2D_CALL(w2d_l20_d_dice)(1, 3, 0) == 1) {
        int16_t pick = W2D_CALL(w2d_l20_d_dice)(1, items, 0), found = 0;
        for (i = 0; i < L20D_ITEM_COUNT; ++i)
            if (item_free(state, i, side) && ++found == pick)
                break;
        l20d_wr16(value, 0, i);
        return REWARD_ITEM;
    }
    if (items <= 0 && ruins > 0 && W2D_CALL(w2d_l20_d_dice)(1, 3, 0) == 1) {
        l20d_wr16(value, 0, nearest_ruin(state, hero));
        return REWARD_RUIN;
    }
    if (allies && (l20d_rd16(state, L20D_GOLD + L20D_SIDE_SIZE * side) >= RICH ||
                   W2D_CALL(w2d_l20_d_dice)(1, 2, -1) != 0)) {
        l20d_wr16(value, 0, W2D_CALL(w2d_l20_d_dice)(1, 3, 2));
        return REWARD_ALLIES;
    }
    l20d_wr16(value, 0, W2D_CALL(w2d_l20_d_dice)(2, 1000, 1000));
    return REWARD_GOLD;
}

/* The map reward: the ruin becomes explored for the side; the site and the side's view are redrawn and the
   map revealed when the 0x159 option is on and ds:0x2f6e is clear, or the side is played by a person. */
static void grant_ruin(uint8_t *state, int16_t ruin, const uint8_t *flag)
{
    int32_t at = L20D_RUINS + L20D_RUIN_SIZE * ruin;
    int16_t side = l20d_rd16(state, L20D_SIDE);
    l20d_wr16(state, at + L20D_RUIN_SEEN, (int16_t)((uint16_t)l20d_rd16(state, at + L20D_RUIN_SEEN) |
                                                    l20d_side_bit(state)));
    if ((l20d_rd16(state, L20D_REVEAL) != 0 && *flag == 0) || l20d_rd16(state, L20D_PLAYER + 2 * side) == 0) {
        W2D_CALL(w2d_l20_d_showSite)(l20d_rd16(state, at), l20d_rd16(state, at + 2));
        W2D_CALL(w2d_l20_d_viewSide)(l20d_rd16(state, L20D_SIDE));
        W2D_CALL(w2d_l20_d_revealSide)(l20d_rd16(state, L20D_SIDE));
    }
}

/* 2.2.4 9fbe:1e2d: grants a reward (table 9fbe:20b6): gold up to 30000, the item to the quest hero (state 3),
   the ruin's map, or `value` allies of a type chosen for the hero (ds:0x9817) beside the hero. Then the quest
   event (kind 2) goes in the record with the hero's square and name, and the hero gains 10 experience. */
void w2d_grantQuestReward(int16_t kind, int16_t value, uint8_t *state, const uint8_t *armies, uint8_t *ally_type,
                          const uint8_t *flag)
{
    int16_t side = l20d_rd16(state, L20D_SIDE);
    int32_t gold = L20D_GOLD + L20D_SIDE_SIZE * side, item = L20D_ITEMS + L20D_ITEM_SIZE * value;
    switch (kind) {
    case REWARD_GOLD: {
        int32_t total = (int32_t)l20d_rd16(state, gold) + value;
        if (total > GOLD_CAP)
            total = GOLD_CAP;
        l20d_wr16(state, gold, (int16_t)total);
        W2D_CALL(w2d_l20_d_sendSide)(l20d_rd16(state, L20D_SIDE));
        break;
    }
    case REWARD_ITEM:
        state[item + L20D_ITEM_STATE] = ITEM_HELD;
        l20d_wr16(state, item + L20D_ITEM_HERO, l20d_rd16(state, l20d_quest(state) + L20D_Q_HERO));
        W2D_CALL(w2d_l20_d_sendItem)(value);
        break;
    case REWARD_RUIN:
        grant_ruin(state, value, flag);
        break;
    case REWARD_ALLIES:
        l20d_wr16(ally_type, 0, W2D_CALL(w2d_l20_d_allyType)());
        for (int16_t i = 0; i < value; ++i) {
            const uint8_t *hero = l20d_quest_hero(state, armies);
            W2D_CALL(w2d_l20_d_placeAlly)(l20d_rd16(ally_type, 0), l20d_rd16(hero, 0), l20d_rd16(hero, 2));
        }
        break;
    default:
        break;
    }
    const uint8_t *hero = l20d_quest_hero(state, armies);
    W2D_CALL(w2d_l20_d_addEvent)(l20d_rd16(state, L20D_SIDE), EVENT_QUEST_DONE, l20d_rd16(hero, 0),
                                 l20d_rd16(hero, 2), l20d_name_far(hero));
    int16_t index = l20d_rd16(state, l20d_quest(state) + L20D_Q_HERO);
    W2D_CALL(w2d_l20_d_heroStat)(L20D_FAR(L20D_ARMY_SEG, L20D_ARMY_BASE + L20D_ARMY_SIZE * index),
                                 HERO_EXPERIENCE);
}
