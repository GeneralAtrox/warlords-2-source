#ifndef WARLORDS2_DELUXE_DLANE23_B_H
#define WARLORDS2_DELUXE_DLANE23_B_H

#include <stdint.h>

#include "dlane23_b_calls.h"

/* Lane 23 group b (research/check-specs-deluxe-lane23b.tsv): Deluxe 2.2.4 segment 91a2, the main screen's
   buttons, its message and progress box and the end-of-game check. Each routine takes the original's globals as
   blocks in the original byte layout; the original callees are bound through dlane23_b_calls.c. game is the
   game-state segment 3ba8 (side to move 0x110, computer levels 0xd0, alive flags 0x137, view top/left 0x175/0x177,
   bottom/right 0x179/0x17b, centre x/y 0x17d/0x17f), selected the far pointer cell ds:0x804c, armies the army
   table 2dc1:8880 (22-byte records: x/y at 0/2, order x/y at 0x12/0x14). */

#define L23B_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L23B_DATA(offset) L23B_FAR(0x4573, offset)

enum { L23B_ARMY_TABLE = 0x8880, L23B_ARMY_X = 0, L23B_ARMY_Y = 2, L23B_ORDER_X = 0x12, L23B_ORDER_Y = 0x14 };
enum { L23B_SIDE = 0x110, L23B_LEVELS = 0xd0, L23B_ALIVE = 0x137 };
enum { L23B_VIEW_TOP = 0x175, L23B_VIEW_LEFT = 0x177, L23B_VIEW_BOTTOM = 0x179, L23B_VIEW_RIGHT = 0x17b };
enum { L23B_CENTRE_X = 0x17d, L23B_CENTRE_Y = 0x17f };

static __inline int16_t l23b_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l23b_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The far pointer a four-byte cell holds, offset word first. */
static __inline uint32_t l23b_far(const uint8_t *cell)
{
    return L23B_FAR(l23b_rd16(cell, 2), l23b_rd16(cell, 0));
}

/* The byte offset in the army table of the record a far pointer cell names, -1 for 0000:0000. */
static __inline int32_t l23b_slot(const uint8_t *cell)
{
    if (l23b_far(cell) == 0)
        return -1;
    return (uint16_t)(l23b_rd16(cell, 0) - L23B_ARMY_TABLE);
}

/* dlane23_b_buttons.c */
void w2d_dragMapView(int16_t x, int16_t y, uint8_t *dragging, int16_t *anchor, const uint8_t *game);
void w2d_pressNextButton(void);
void w2d_pressQuitGroupButton(const uint8_t *selected);
void w2d_pressDeactivateButton(void);
void w2d_pressDeselectButton(void);
void w2d_showControlsHelp(void);
void w2d_centreSelectedArmy(const uint8_t *selected, const uint8_t *armies);
void w2d_doTogglePath(const uint8_t *selected, const uint8_t *armies, const uint8_t *game);
void w2d_cancelGroupPath(const uint8_t *selected, const uint8_t *group, uint8_t *armies, int16_t *moves,
    const uint8_t *network, const uint8_t *local);

/* dlane23_b_message.c */
void w2d_showSideMessage(const uint8_t *text, int16_t wait, int16_t side, const int16_t *dialogs,
    const uint8_t *box, const uint8_t *game, const uint8_t *colours, uint8_t *last);
void w2d_drawProgressFrame(const int16_t *dialogs, const uint8_t *shown, uint8_t *framed);
void w2d_drawSideProgress(int16_t percent, const int16_t *dialogs, const uint8_t *shown, const uint8_t *framed,
    const uint8_t *game);

/* dlane23_b_end.c */
uint8_t w2d_checkGameEnd(uint8_t *game, const uint8_t *tiles, const int16_t *counts, const int16_t *strings,
    uint8_t *work);

#endif
