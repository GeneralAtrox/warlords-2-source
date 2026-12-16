#ifndef WARLORDS2_CLASSIC_LANE6_HD_LOCAL_H
#define WARLORDS2_CLASSIC_LANE6_HD_LOCAL_H

#include "lane6_calls.h"
#include "lane6_hero.h"
#include <string.h>

/* The army record (2e1d:0x8880, 22 bytes): place, type, side, level, the hero's slot in the scenario tables. */
enum { HD_ARMY_X = 0, HD_ARMY_Y = 2, HD_ARMY_TYPE = 4, HD_ARMY_SIDE = 5, HD_ARMY_LEVEL = 8, HD_ARMY_HERO = 10,
    HD_HERO_TYPE = 0x1c, HD_ARMIES_AT = 0x8880 };

/* The far value of army `index`, as the original passes it on (2e1d -> 0x1e1d). */
static inline uint32_t hd_army_far(int16_t index)
{
    return 0x1e1d0000u | (uint16_t)(HD_ARMIES_AT + L6_ARMY_BYTES * index);
}

/* The army record a far address from the stack list names, by its linear distance from the table. */
static inline const uint8_t *hd_far_army(const uint8_t *armies, uint32_t far)
{
    return armies + (int32_t)((far >> 16) - 0x1e1d) * 16 + (int32_t)(far & 0xffff) - HD_ARMIES_AT;
}

/* The shown hero's army index. */
static inline int16_t hd_shown_army(const uint8_t *hero, const uint8_t *heroes)
{
    return l6_word(heroes, 2 * l6_word(hero, L6_HERO_INDEX));
}

/* The caller's buffer for formatted lines; the original formats on its stack, so it is left cleared. */
enum { HD_WORK_BYTES = 0x60 };

/* A rectangle of four words, as the drawing calls take it. */
static inline uint64_t hd_rect(int x, int y, int width, int height)
{
    return (uint16_t)x | (uint64_t)(uint16_t)y << 16 | (uint64_t)(uint16_t)width << 32 | (uint64_t)(uint16_t)height << 48;
}

#endif
