#ifndef WARLORDS2_CLASSIC_LANE4_LAYOUT_H
#define WARLORDS2_CLASSIC_LANE4_LAYOUT_H

#include <stdint.h>

/* The scenario segment 3c04: per-side tables of words unless noted, then single words. */
enum { SCN_NAME_BYTES = 20, SCN_INK = 0xa0, SCN_EDGE = 0xb0, SCN_LEVEL = 0xc0, SCN_COMPUTER = 0xd0,
    SCN_ENHANCED = 0xf0, SCN_SIDE = 0x110, SCN_DIPLOMACY_ON = 0x11c, SCN_ACTIVE = 0x137, SCN_OBSERVE = 0x147,
    SCN_REPORTS_ON = 0x159, SCN_ITEMS = 0xce9, SCN_ITEM_BYTES = 29, SCN_RELATIONS = 0x153b };
#define L4_SCENARIO 0x2c040000u /* the scenario, 3c04:0 */
#define L4_SCREEN 0x3125342au /* the screen's drawing port, ds:0x342a */

static inline int16_t l4_word(const uint8_t *p, int offset)
{
    return (int16_t)(p[offset] | p[offset + 1] << 8);
}

static inline void l4_put(uint8_t *p, int offset, int value)
{
    p[offset] = (uint8_t)value;
    p[offset + 1] = (uint8_t)(value >> 8);
}

static inline uint32_t l4_long(const uint8_t *p, int offset)
{
    return (uint16_t)l4_word(p, offset) | (uint32_t)(uint16_t)l4_word(p, offset + 2) << 16;
}

static inline void l4_putLong(uint8_t *p, int offset, uint32_t value)
{
    l4_put(p, offset, (int)(value & 0xffff));
    l4_put(p, offset + 2, (int)(value >> 16));
}

/* A picture block: the memory handles of its planes, their addresses while locked, how many, and flags. */
enum { L4_PLANE_HANDLES = 0xa, L4_PLANE_AT = 0x1a, L4_PLANES = 0x34, L4_PICTURE_FLAGS = 0x35 };

/* How many planes must be locked before a copy: none without handles, or when flags 2 or 8 say they stay put. */
static inline int l4_planes(const uint8_t *picture)
{
    return l4_long(picture, L4_PLANE_HANDLES) && !(l4_word(picture, L4_PICTURE_FLAGS) & 10) ? picture[L4_PLANES] : 0;
}

/* A rectangle of four words, as the drawing calls take it. */
static inline uint64_t l4_rect(int x, int y, int width, int height)
{
    return (uint16_t)x | (uint64_t)(uint16_t)y << 16 | (uint64_t)(uint16_t)width << 32 | (uint64_t)(uint16_t)height << 48;
}

#endif
