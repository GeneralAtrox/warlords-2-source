#ifndef WARLORDS2_DELUXE_DLANE24_H
#define WARLORDS2_DELUXE_DLANE24_H

#include <stdint.h>

#include "dlane24_calls.h"

/* Lane 24 (research/check-specs-deluxe-lane24.tsv): map, report and in-game dialog routines of Deluxe 2.2.4.
   Each routine takes the original's globals as blocks in the original byte layout, its stack buffers as blocks
   (NAME_far is the far address the original passes on), and reaches other routines through dlane24_calls.c.
   game is the game-state segment 3ba8, strings the game text file's handle ds:0x00af, viewer the side at this
   machine ds:0x783b, quiet the open-dialog count ds:0x37e2, event the dialog event (word 0 its type, word 1 its
   message, words 7-8 the point). */

#define L24_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L24_DATA(offset) L24_FAR(0x4573, offset)

enum { L24_EVENT_KEY = 5, L24_EVENT_BUTTON = 9, L24_EVENT_TEXT = 0xe, L24_EVENT_HELP = 0x12 };
enum { L24_KEY_CAPTURE = 0xf1, L24_KEY_TAB = 9 };
enum { L24_PHASE_OPENED = 2, L24_PHASE_REDRAW = 0x10 };
enum { L24_BUTTON_UP = 0, L24_BUTTON_OFF = 2, L24_BUTTON_LIT = 0xa };
enum { L24_SIDE = 0x110, L24_SIDES = 8 };

static __inline int16_t l24_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l24_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

static __inline uint32_t l24_rd32(const uint8_t *block, uint32_t at)
{
    return (uint32_t)(uint16_t)l24_rd16(block, at) | (uint32_t)(uint16_t)l24_rd16(block, at + 2) << 16;
}

static __inline void l24_wr32(uint8_t *block, uint32_t at, uint32_t value)
{
    l24_wr16(block, at, (int16_t)value);
    l24_wr16(block, at + 2, (int16_t)(value >> 16));
}

#endif
