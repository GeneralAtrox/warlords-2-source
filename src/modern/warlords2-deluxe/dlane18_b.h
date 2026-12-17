#ifndef WARLORDS2_DELUXE_DLANE18_B_H
#define WARLORDS2_DELUXE_DLANE18_B_H

#include <stdint.h>

#include "dlane18_b_calls.h"

/* Lane 18 group b (research/check-specs-deluxe-lane18b.tsv): the hero dialog of Deluxe 2.2.4 (overlay segment
   8b30, dialog 0x11), the counterpart of W3 0.10b War3/Herolst.cpp. One hero of the side is shown at a time with the
   armies on its square, its strength and command, its level and experience, and two item lists: the items it carries
   and the items on its square. Each routine takes the original's globals as blocks in the original byte layout; the
   original callees are bound through dlane18_b_calls.c.

   dialog   ds:0x1d1e, 5 bytes: hero count, current hero, a byte cleared before each redraw.
   lists    ds:0x85d4, 0x8c bytes: the heroes' army numbers, the selected item and its list, the two item lists.
   state    the game-state segment 3ba8 (army count 0x181, hero names 0x223, hero pictures 0x593, levels 0x5e3,
            items 0xce9, 29 bytes each).
   armies   the army records at 2dc1:8880, 22 bytes each.
   side     ds:0x783b, the side playing. occupants ds:0x8008, the eight far pointers w2d_collectArmiesAt writes.
   text     a text buffer in the original's stack frame, text_far its far address (for xSetStrv). */

enum {
    L18B_COUNT = 0, L18B_CURRENT = 2, L18B_FRESH = 4,
    L18B_HEROES = 0x00, L18B_SELECTED = 0x14, L18B_WHICH = 0x16, L18B_GROUND_COUNT = 0x18,
    L18B_CARRIED_COUNT = 0x1a, L18B_GROUND = 0x1c, L18B_CARRIED = 0x58,
    L18B_ARMY_SEGMENT = 0x2dc1, L18B_ARMY_BANK = 0x8880, L18B_ARMY_SIZE = 22, L18B_HERO_TYPE = 0x1c,
    L18B_STATE_SEGMENT = 0x3ba8, L18B_ARMY_COUNT = 0x181, L18B_HERO_NAMES = 0x223, L18B_HERO_PICTURES = 0x593,
    L18B_HERO_LEVELS = 0x5e3, L18B_ITEMS = 0xce9, L18B_ITEM_SIZE = 29, L18B_ITEM_TYPE = 20, L18B_ITEM_BONUS = 21,
    L18B_ITEM_PLACE = 22, L18B_ITEM_HOLDER = 23, L18B_CARRIED_ITEM = 3, L18B_DIALOG = 0x11, L18B_MAX_STRENGTH = 9
};

#define L18B_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L18B_DATA(offset) L18B_FAR(0x4573, offset)

static __inline int16_t l18b_rd16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l18b_wr16(uint8_t *block, uint32_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* The army number of the current hero and the far address of its record. */
static __inline int16_t l18b_hero(const uint8_t *dialog, const uint8_t *lists)
{
    return l18b_rd16(lists, (uint32_t)(int32_t)(L18B_HEROES + 2 * l18b_rd16(dialog, L18B_CURRENT)));
}

static __inline uint16_t l18b_record(int16_t army)
{
    return (uint16_t)(L18B_ARMY_BANK + L18B_ARMY_SIZE * army);
}

/* dlane18_b_dialog.c */
void w2d_openHeroDialog(uint8_t *dialog, uint8_t *lists, const uint8_t *state, const uint8_t *armies,
                        const int16_t *side);
void w2d_drawHeroDialog(const uint8_t *dialog, const uint8_t *lists, const uint8_t *state, const uint8_t *armies,
                        const int16_t *side, const int16_t *windows, const int16_t *strings,
                        const uint8_t *occupants, uint8_t *count, uint8_t *text, uint32_t text_far);
void w2d_heroDialogNext(uint8_t *dialog);
void w2d_heroDialogPrevious(uint8_t *dialog);
void w2d_heroDialogPickNearest(int16_t x, int16_t y, uint8_t *dialog, const uint8_t *lists, const uint8_t *armies);
void w2d_drawHeroDialogMap(const uint8_t *dialog, const uint8_t *lists, const uint8_t *armies);

/* dlane18_b_items.c. found_count ds:0x87c4 and found ds:0x8b92 are the item query's results; special the runtime
   text ds:0x8d8a, note the 16-byte bonus text in the describing routine's frame. */
void w2d_listHeroDialogItems(uint8_t *lists, const int16_t *found_count, const uint8_t *found, const uint8_t *state,
                             uint8_t *text);
void w2d_describeHeroItem(int16_t item, uint8_t *out, const uint8_t *state, const uint8_t *special, uint8_t *note);
void w2d_heroDialogDropItem(const uint8_t *dialog, const uint8_t *lists);
void w2d_heroDialogTakeItem(const uint8_t *dialog, const uint8_t *lists);
void w2d_heroDialogItemTaken(int16_t offset, int16_t segment, int16_t item, const uint8_t *dialog,
                             const uint8_t *lists, const uint8_t *armies, uint8_t *text);
void w2d_heroDialogItemDropped(int16_t offset, int16_t segment, int16_t item, const uint8_t *dialog,
                               const uint8_t *lists, const uint8_t *armies, uint8_t *text);
int16_t w2d_heroItemStrengthArmyBlocks(int16_t offset, int16_t segment, const uint8_t *state);
int16_t w2d_heroItemCommandArmyBlocks(int16_t offset, int16_t segment, const uint8_t *state);

/* dlane18_b_event.c. active is ds:0x783d (the side may act), event the 9-word dialog event. */
void w2d_heroDialogDone(void);
void w2d_heroDialogArmyPopup(int16_t slot, int16_t x, int16_t y, const uint8_t *dialog, const uint8_t *lists,
                             const uint8_t *state, const uint8_t *armies, const int16_t *strings,
                             const uint8_t *occupants, uint8_t *count);
void w2d_heroDialogLegal(const uint8_t *dialog, const uint8_t *lists);
int16_t w2d_heroDialogEvent(int16_t *event, const uint8_t *active, uint8_t *lists);
void w2d_heroDialogCursor(void);
void w2d_heroDialogPrePost(int16_t phase);
void w2d_heroDialogDraw(void);

#endif
