#ifndef WARLORDS2_DELUXE_DLANE23_G_H
#define WARLORDS2_DELUXE_DLANE23_G_H

#include <stdint.h>

#include "dlane23_g_calls.h"

/* Lane 23 group g (research/check-specs-deluxe-lane23g.tsv): the resign dialog (0x17, segment a6d2) and the
   pillage/sack report (dialog 0xb, segment a929) of Deluxe 2.2.4. Each routine takes the original's globals as
   blocks in the original byte layout; the original callees are bound through dlane23_g_calls.c. event is the
   dialog event (word 0 its type, word 1 its message). */

#define L23G_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L23G_DATA(offset) L23G_FAR(0x4573, offset)

enum { L23G_EVENT_KEY = 5, L23G_EVENT_BUTTON = 9, L23G_EVENT_HELP = 0x12, L23G_KEY_CAPTURE = 0xf1 };
enum { L23G_PHASE_OPENED = 2, L23G_PHASE_ON_TOP = 16, L23G_CURSOR_POINTER = 1 };

static __inline int16_t l23g_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

/* dlane23_g_resign.c */
void w2d_doResign(const int16_t *side, const int16_t *counts, const int16_t *strings);
void w2d_resignSide(int16_t burn, const int16_t *strings, const uint8_t *game, const uint8_t *armies,
    uint8_t *map, uint8_t *selection);
void w2d_resignCancel(void);
void w2d_resignLegal(void);
int16_t w2d_resignEvent(const int16_t *event);
void w2d_resignCursor(void);
void w2d_resignPrePost(int16_t phase);
void w2d_resignDraw(void);

/* dlane23_g_sack.c */
void w2d_openSack(int16_t type, const int16_t *strings, const int16_t *city, const uint8_t *loss,
    const int16_t *side, uint8_t *record, uint8_t *text);
void w2d_sackLegal(void);
int16_t w2d_sackEvent(const int16_t *event);
void w2d_sackCursor(void);
void w2d_sackPrePost(int16_t phase);
void w2d_sackDraw(void);

#endif
