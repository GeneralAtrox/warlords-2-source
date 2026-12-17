#ifndef WARLORDS2_DELUXE_DLANE20_E_H
#define WARLORDS2_DELUXE_DLANE20_E_H

#include <stdint.h>

#include "dlane20_e_calls.h"

/* Lane 20 group e (research/check-specs-deluxe-lane20e.tsv): segment a979 of Deluxe 2.2.4, searching the site
   under the selected army and the sage's dialog. Each routine takes the original's globals as blocks in the
   original byte layout; the original callees are bound through dlane20_e_calls.c. selected and hero are the far
   pointer cells ds:0x804c and ds:0x8048, map the army segment 2dc1 (tiles from 0, army records from 0x8880),
   armies the records alone, state the game-state segment 3ba8, spot the square ds:0x98bc (y, x), strings the
   text file handle ds:0x00af and text the line buffer ds:0x999e. */

/* dlane20_e_site.c */
void w2d_searchSelectedArmySite(const uint8_t *selected, const uint8_t *hero, const uint8_t *state,
                                const uint8_t *map, uint8_t *spot);

/* dlane20_e_sage.c */
void w2d_showSageWelcome(int16_t site, const uint8_t *hero, const uint8_t *armies, const int16_t *strings,
                         uint8_t *text);
void w2d_takeSageGold(uint8_t *state, const int16_t *strings, uint8_t *text);
void w2d_closeSageDialog(void);
void w2d_chooseSageItem(void);
void w2d_showSageChoices(const int16_t *strings);
void w2d_revealSageMapArea(int16_t x, int16_t y, const uint8_t *state);

/* Shared layout (dlane20_e_*.c). Far values as the original pushes them: game state 3ba8, data segment 4573. */
#define L20E_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L20E_GAME_FAR(offset) L20E_FAR(0x3ba8, offset)
#define L20E_DATA(offset) L20E_FAR(0x4573, offset)

enum {
    L20E_SIDE_TO_MOVE = 0x110, L20E_GOLD = 0x185, L20E_SIDE_SIZE = 0x14, L20E_NAMES = 0x223, L20E_NAME_SIZE = 20,
    L20E_ARMIES = 0x8880, L20E_HERO_NAME = 0x0a, L20E_TEXT_BUFFER = 0x999e
};

static inline int16_t l20e_rd16(const uint8_t *block, int32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static inline void l20e_wr16(uint8_t *block, int32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* A far pointer cell (offset, segment) is null when all four bytes are zero. */
static inline int l20e_null(const uint8_t *cell)
{
    return (cell[0] | cell[1] | cell[2] | cell[3]) == 0;
}

/* The hero's name in the game state, as the far pointer the original passes on (16-bit arithmetic). */
static inline uint32_t l20e_hero_name(const uint8_t *hero)
{
    return L20E_GAME_FAR((uint16_t)((int8_t)hero[L20E_HERO_NAME] * L20E_NAME_SIZE + L20E_NAMES));
}

#endif
