#ifndef WARLORDS2_DELUXE_DLANE15_C_H
#define WARLORDS2_DELUXE_DLANE15_C_H

#include <stdint.h>

#include "dlane15_c_calls.h"

/* Lane 15 group C: computer standing orders and hero planning (W2.EXE 2.2.4 segments 6ac8 and 6c6e), decompiled in
   block form (research/check-specs-deluxe-lane15c.tsv). state is the game-state segment 3ba8, armies the army
   records 2dc1:8880 (map is 2dc1:0000: the tiles, then the army records), plan the side's plan behind the far
   pointer ds:0xb22. The original callees are bound through dlane15_c_calls.c. */

static __inline int16_t l15c_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l15c_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* Game-state offsets (segment 3ba8). */
enum { L15C_SIDE = 0x110, L15C_QUESTS_ON = 0x11e, L15C_HIDDEN = 0x124, L15C_ARMY_COUNT = 0x181,
       L15C_CLASSES = 0x710, L15C_RUIN_X = 0x811, L15C_RUIN_Y = 0x813, L15C_RUIN_KIND = 0x829, L15C_RUIN_SIZE = 31,
       L15C_ITEM_KIND = 0xcfd, L15C_ITEM_HOLDER = 0xd00, L15C_ITEM_SIZE = 29, L15C_QUEST_DONE = 0x1103,
       L15C_QUEST_TYPE = 0x1105, L15C_QUEST_CITY = 0x1109, L15C_QUEST_SIZE = 12, L15C_CITY_COUNT = 0x157b,
       L15C_CITY_X = 0x157d, L15C_CITY_Y = 0x157f, L15C_CITY_OWNER = 0x1592, L15C_CITY_SIZE = 65 };

/* The 22-byte army record, its place in segment 2dc1 and the plan offsets. */
enum { L15C_ARMIES = 0x8880, L15C_ARMY_SEGMENT = 0x2dc1, L15C_ARMY_SIZE = 22, L15C_HERO = 28, L15C_X = 0, L15C_Y = 2,
       L15C_TYPE = 4, L15C_OWNER = 5, L15C_BASE = 6, L15C_MOVES = 7, L15C_STRENGTH = 8, L15C_FLAGS = 12,
       L15C_TASK = 14, L15C_TARGET = 15, L15C_ORDER_X = 18, L15C_ORDER_Y = 20, L15C_GROUND = 0x22, L15C_FLYING = 0x24,
       L15C_HANDED = 0x4c, L15C_POSTURE = 0x56, L15C_MARKS = 0x11e, L15C_GARRISON = 0x182 };

/* dlane15_c_armies.c */
void w2d_replanReservedArmiesBlocks(const uint8_t *state, uint8_t *armies, uint8_t *plan, const uint8_t *units,
                                    const uint8_t *halt);
void w2d_dispatchPendingHeroGroupsBlocks(const uint8_t *state, uint8_t *armies, const uint8_t *halt, uint8_t *group);
int16_t w2d_searchSiteAtArmyBlocks(int16_t army, int16_t site, const uint8_t *state, uint8_t *map, uint8_t *selected,
                                   const uint8_t *group, const uint8_t *group_count, const uint8_t *units,
                                   const uint8_t *halt);

/* dlane15_c_hero.c */
int16_t w2d_sendHeroAgainstCityBlocks(int16_t slot, const uint8_t *heroes, const uint8_t *armies, const uint8_t *plan,
                                      const uint8_t *selected, uint8_t *group);
int16_t w2d_pursueHeroQuestCityBlocks(int16_t slot, const uint8_t *heroes, const uint8_t *state,
                                      const uint8_t *armies, const uint8_t *plan, const uint8_t *selected,
                                      const uint8_t *halt, const uint8_t *bonus, const uint8_t *text,
                                      const uint8_t *format, uint8_t *group, uint8_t *distance);

/* dlane15_c_items.c */
void w2d_passHeroItemsOfKindBlocks(const uint8_t *heroes, uint8_t *counts, uint8_t *items, int16_t kind,
                                   uint8_t *state, uint8_t *plan);
void w2d_shareHeroItemsBlocks(const uint8_t *heroes, uint8_t *state, uint8_t *plan, const uint8_t *armies,
                              const uint8_t *listed, const uint8_t *list, uint8_t *items, uint8_t *counts);

#endif
