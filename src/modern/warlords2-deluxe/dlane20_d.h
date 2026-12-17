#ifndef WARLORDS2_DELUXE_DLANE20_D_H
#define WARLORDS2_DELUXE_DLANE20_D_H

#include <stdint.h>

#include "dlane20_d_calls.h"

/* Lane 20 group d (research/check-specs-deluxe-lane20d.tsv): segment 9fbe of Deluxe 2.2.4, the hero quests. A
   temple gives the side's hero a quest (0d08), game events advance or end it (20be), and a finished quest picks
   (1a08, 1d73), grants (1e2d) and shows (165e, 1722, 199b) its reward. Each routine takes the original's globals as
   blocks in the original byte layout: state is the game-state segment 3ba8, armies the army records at 2dc1:8880,
   map the tile words at 2dc1:0000 (terrain byte, then flags). Original callees are bound through dlane20_d_calls.c.

   The side's quest is the 12-byte record at 3ba8:0x1103 + 12 * side: active, type, hero (army index), target,
   amount, progress. Types: 0 kill a hero, 1 find an item, 2 kill a unit type, 3 kill armies of a side, 4 capture
   a city, 5 raze a city, 6 gain gold by pillage or sack. Rewards: 0 an item, 1 a ruin's map, 2 gold, 3 allies. */

/* dlane20_d_assign.c */
void w2d_assignHeroQuest(int16_t temple, uint8_t *state, const uint8_t *armies, const uint8_t *map,
                         const uint8_t *selected, const uint8_t *types, uint8_t *item_x, uint8_t *item_y);

/* dlane20_d_dialog.c */
void w2d_showQuestRewardDialog(int16_t kind, int16_t value, const uint8_t *state, const uint8_t *armies,
                               uint8_t *shown);
void w2d_setQuestRewardText(int16_t kind, int16_t value, const uint8_t *state, const uint8_t *armies,
                            const int16_t *strings, const int16_t *ally_type, uint8_t *text, uint32_t text_far);
void w2d_closeQuestRewardDialog(const uint8_t *armies, const uint8_t *selected, uint8_t *group, uint8_t *count,
                                const uint8_t *callback);

/* dlane20_d_reward.c */
int16_t w2d_chooseQuestReward(uint8_t *value, const uint8_t *state, const uint8_t *armies, const uint8_t *map,
                              const uint8_t *units);
int16_t w2d_isQuestRewardRuin(int16_t ruin, const uint8_t *state, const uint8_t *map);
void w2d_grantQuestReward(int16_t kind, int16_t value, uint8_t *state, const uint8_t *armies, uint8_t *ally_type,
                          const uint8_t *flag);

/* dlane20_d_progress.c */
uint8_t w2d_checkHeroQuest(int16_t kind, int16_t unused, int16_t amount, int16_t callback_offset,
                           int16_t callback_segment, uint8_t *state, const uint8_t *armies, const uint8_t *map,
                           const uint8_t *battle, uint8_t *saved_callback, const int16_t *strings, uint8_t *reward);

/* Shared layout (dlane20_d_*.c). */
enum {
    L20D_PLAYER = 0xd0, L20D_SIDE = 0x110, L20D_RAZING = 0x114, L20D_FOG = 0x116, L20D_HIDDEN = 0x124,
    L20D_ALIVE = 0x137, L20D_REVEAL = 0x159, L20D_NO_CITY_QUESTS = 0x15b, L20D_ARMY_COUNT = 0x181,
    L20D_GOLD = 0x185, L20D_SIDE_SIZE = 0x14, L20D_NAMES = 0x223, L20D_NAME_SIZE = 0x14, L20D_CLASSES = 0x710,
    L20D_RUIN_COUNT = 0x80f, L20D_RUINS = 0x811, L20D_RUIN_SIZE = 0x1f, L20D_RUIN_NAME = 4, L20D_RUIN_KIND = 0x18,
    L20D_RUIN_TREASURE = 0x1b, L20D_RUIN_SEEN = 0x1d,
    L20D_ITEMS = 0xce9, L20D_ITEM_SIZE = 0x1d, L20D_ITEM_COUNT = 22, L20D_ITEM_STATE = 0x16, L20D_ITEM_HERO = 0x17,
    L20D_QUESTS = 0x1103, L20D_QUEST_SIZE = 12, L20D_Q_TYPE = 2, L20D_Q_HERO = 4, L20D_Q_TARGET = 6,
    L20D_Q_AMOUNT = 8, L20D_Q_PROGRESS = 10,
    L20D_CITY_COUNT = 0x157b, L20D_CITIES = 0x157d, L20D_CITY_SIZE = 0x41, L20D_CITY_OWNER = 0x15,
    L20D_ARMY_BASE = 0x8880, L20D_ARMY_SIZE = 22, L20D_ARMY_TYPE = 4, L20D_ARMY_OWNER = 5, L20D_ARMY_NAME = 0xa,
    L20D_HERO_TYPE = 0x1c, L20D_CITY_CLASS = 0xa, L20D_NEUTRAL = 0xf, L20D_ROW = 0xe0,
    L20D_STATE_SEG = 0x3ba8, L20D_ARMY_SEG = 0x2dc1, L20D_DATA_SEG = 0x4573
};

#define L20D_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

static inline int16_t l20d_rd16(const uint8_t *block, int32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static inline void l20d_wr16(uint8_t *block, int32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

static inline int16_t l20d_abs16(int16_t value)
{
    return value < 0 ? (int16_t)-value : value;
}

/* The side's bit in a ruin's explored mask (SHL by the side's low byte, 16 bits). */
static inline uint16_t l20d_side_bit(const uint8_t *state)
{
    return (uint16_t)(1u << (state[L20D_SIDE] & 31));
}

static inline int32_t l20d_quest(const uint8_t *state)
{
    return L20D_QUESTS + L20D_QUEST_SIZE * l20d_rd16(state, L20D_SIDE);
}

static inline const uint8_t *l20d_army(const uint8_t *armies, int16_t index)
{
    return armies + L20D_ARMY_SIZE * index;
}

static inline const uint8_t *l20d_quest_hero(const uint8_t *state, const uint8_t *armies)
{
    return l20d_army(armies, l20d_rd16(state, l20d_quest(state) + L20D_Q_HERO));
}

/* The terrain class of the tile under (x, y): the class table 3ba8:0x710 by the tile's terrain byte. */
static inline uint8_t l20d_class_at(const uint8_t *state, const uint8_t *map, int16_t x, int16_t y)
{
    return state[L20D_CLASSES + map[(uint16_t)(y * L20D_ROW + x * 2)]];
}

static inline int32_t l20d_city(int16_t city)
{
    return L20D_CITIES + L20D_CITY_SIZE * city;
}

/* The far pointer to an army's name text (3ba8:0x223 + 20 * name byte). */
static inline uint32_t l20d_name_far(const uint8_t *army)
{
    return L20D_FAR(L20D_STATE_SEG, L20D_NAMES + L20D_NAME_SIZE * (int8_t)army[L20D_ARMY_NAME]);
}

/* 8f1a:09e0 takes the item's record by value (30 bytes pushed by __F_SPUSH from 3ba8:0xce9 + 29 * item). */
static inline uint8_t l20d_item_test(const uint8_t *state, int16_t item)
{
    const uint8_t *p = state + L20D_ITEMS + L20D_ITEM_SIZE * item;
    int16_t w[15];
    for (int k = 0; k < 15; ++k)
        w[k] = l20d_rd16(p, 2 * k);
    return W2D_CALL(w2d_l20_d_itemTest)(w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10], w[11],
                                        w[12], w[13], w[14]);
}

#endif
