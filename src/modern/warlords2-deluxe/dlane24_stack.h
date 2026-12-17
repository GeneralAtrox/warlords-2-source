#ifndef WARLORDS2_DELUXE_DLANE24_STACK_H
#define WARLORDS2_DELUXE_DLANE24_STACK_H

#include "dlane24.h"

/* The stack under the selected group, as the panel and the stack dialog of Deluxe 2.2.4 (segment aeed) hold it.

   stack is ds:0x990a..0x999d: for each of the 8 places a far army pointer, a local group number, a mark (in the
   selected group or not) and a bracket (L24_BRACKET_*), and a copy of all that for the dialog's Cancel button.
   count is ds:0x2ab2, the armies there; selected ds:0x804c, the group's first army; layout the panel's places
   ds:0x2a06..0x2ab1; types ds:0x8160, six flag bytes for each army type; armies the 22-byte army records that
   start at 2dc1:8880. */

enum {
    L24_SAVED_TOP = 0, L24_SAVED_BRACKET = 2, L24_SAVED_MARK = 0x12, L24_SAVED_GROUP = 0x1a, L24_SAVED_ARMY = 0x2a,
    L24_TOP = 0x4a, L24_GROUP = 0x4c, L24_ARMY = 0x5c, L24_MARK = 0x7c, L24_BRACKET = 0x84, L24_PLACES = 8
};
enum { L24_BRACKET_NONE = -1, L24_BRACKET_OFF = 0, L24_BRACKET_ON = 1 };
enum {
    L24_ARMY_TYPE = 4, L24_ARMY_SIDE = 6, L24_ARMY_MOVES = 7, L24_ARMY_STRENGTH = 8, L24_ARMY_RANK = 0xa, L24_ARMY_ID = 0xb,
    L24_ARMY_FLAGS = 0xc, L24_ARMY_MISSION = 0x11, L24_ARMY_ORDER_X = 0x12, L24_ARMY_ORDER_Y = 0x14
};
enum { L24_FLAG_SELECTED = 1, L24_FLAG_SHIP = 0x1000, L24_TYPE_HERO = 0x1c, L24_TYPE_SIZE = 6 };
enum { L24_TYPE_FLIES, L24_TYPE_FIRST, L24_TYPE_SECOND, L24_TYPE_PLAIN = 4 };
enum { L24_ARMIES = 0x8880, L24_HERO_CLASS = 0x593, L24_GOLD = 0x185, L24_LIMIT = 0x112 };
enum {
    L24_SLOT = 0, L24_ICON = 0x20, L24_ICON_PLACE = 0x40, L24_TEXT_PLACE = 0x50, L24_MOVES_BOX = 0x60, L24_BADGE_BOX = 0x68,
    L24_MOVES_PLACE = 0x70, L24_BADGE_BOX_PLACE = 0x74, L24_DIGIT_PLACE = 0x78, L24_BADGE_FLIES = 0x80, L24_BADGE_SECOND = 0x88,
    L24_BADGE_FIRST = 0x90, L24_BADGE_BOTH = 0x98, L24_BADGE_SHIP = 0xa0, L24_BADGE_PLACE = 0xa8
};
enum { L24_PANEL = 2, L24_PANEL_X = 0xf, L24_PANEL_Y = 0x192, L24_PANEL_W = 0x16a, L24_PANEL_H = 0x44 };
enum { L24_PICTURE_PARTS = 0x6f, L24_PICTURE_BADGES = 0x8d, L24_PICTURE_GREY = 0x83, L24_PICTURE_SIDE = 0x7a };

/* The army record a far pointer of the original names. */
static __inline uint8_t *l24_army(const uint8_t *armies, uint32_t pointer)
{
    return (uint8_t *)armies + (uint16_t)pointer - L24_ARMIES;
}

/* The army at one place of the stack. */
static __inline uint8_t *l24_place(const uint8_t *armies, const uint8_t *stack, int16_t place)
{
    return l24_army(armies, l24_rd32(stack, L24_ARMY + 4 * place));
}

/* The army's picture: a hero of the second class has the one after the hero's. */
static __inline int16_t l24_armyPicture(const uint8_t *army, const uint8_t *game)
{
    const int16_t type = (int8_t)army[L24_ARMY_TYPE];
    return (int16_t)(type + (type == L24_TYPE_HERO
        && l24_rd16(game, L24_HERO_CLASS + 2 * (int8_t)army[L24_ARMY_RANK]) == 1));
}

/* The colour of a place's group: the picture row of its frame. */
static __inline int16_t l24_groupColor(const uint8_t *stack, const uint8_t *game, int16_t place)
{
    return (int16_t)((int16_t)(l24_rd16(game, L24_SIDE) + l24_rd16(stack, L24_GROUP + 2 * place)) % L24_SIDES + 2);
}

#endif
