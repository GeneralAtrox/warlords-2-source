#include "dlane15_c.h"

/* Item lists per hero: eight rows of 22 item numbers, 0xff for none. The original reads a list byte as a signed item
   number and compares it with 0xff, which never matches (6c6e:20ff, 1fae), so that test is left out here: an empty
   slot is item -1, whose kind byte is 3ba8:0ce0. */
enum { HEROES = 8, SLOTS = 22 };

static int8_t item_kind(const uint8_t *state, int16_t item)
{
    return (int8_t)state[(uint16_t)(L15C_ITEM_KIND + L15C_ITEM_SIZE * item)];
}

/* Gives the item to the hero, counts the handover in the plan (word 0x4c) and sends the item record (1762:1877). */
static void hand_over(uint8_t *state, uint8_t *plan, int16_t item, int16_t hero)
{
    l15c_wr16(plan, L15C_HANDED, (int16_t)(l15c_rd16(plan, L15C_HANDED) + 1));
    l15c_wr16(state, (uint16_t)(L15C_ITEM_HOLDER + L15C_ITEM_SIZE * item), hero);
    W2D_CALL(w2d_l15c_sendItem)(item);
}

/* 2.2.4 6c6e:2078 (heroes, counts, items, kind). Heroes (army numbers, -1 for none) holding two or more items of the
   kind, by their count at the start of their turn, give one to each hero holding none, until nothing moves. */
void w2d_passHeroItemsOfKindBlocks(const uint8_t *heroes, uint8_t *counts, uint8_t *items, int16_t kind,
                                   uint8_t *state, uint8_t *plan)
{
    for (int16_t settled = 0; !settled;) {
        settled = 1;
        for (int16_t from = 0; from < HEROES; ++from) {
            if (l15c_rd16(heroes, 2u * from) == -1 || (int8_t)counts[from] < 2)
                continue;
            for (int16_t to = 0; to < HEROES; ++to) {
                int16_t hero = l15c_rd16(heroes, 2u * to);
                if (from == to || hero == -1 || counts[to])
                    continue;
                for (int16_t slot = 0; slot < SLOTS; ++slot) {
                    uint8_t *entry = items + SLOTS * from + slot;
                    int16_t item = (int8_t)*entry;
                    if (item_kind(state, item) != kind)
                        continue;
                    settled = 0;
                    *entry = 0xff;
                    hand_over(state, plan, item, hero);
                    --counts[from];
                    ++counts[to];
                    break;
                }
            }
        }
    }
}

/* Moves one item of kind 1, 2 or 8 from each hero to the hero with the fewest such items, while one has fewer. */
static void even_out(const uint8_t *heroes, uint8_t *state, uint8_t *plan, uint8_t *items, uint8_t *common)
{
    for (int16_t settled = 0; !settled;) {
        settled = 1;
        for (int16_t from = 0; from < HEROES; ++from) {
            if (l15c_rd16(heroes, 2u * from) == -1 || !(int8_t)common[from])
                continue;
            int16_t fewest = (int8_t)common[from], to = -1;
            for (int16_t other = 0; other < HEROES; ++other) {
                if (from == other || l15c_rd16(heroes, 2u * other) == -1 || (int8_t)common[other] >= fewest)
                    continue;
                fewest = (int8_t)common[other];
                to = other;
            }
            if (to == -1)
                continue;
            for (int16_t slot = 0; slot < SLOTS; ++slot) {
                uint8_t *entry = items + SLOTS * from + slot;
                int16_t item = (int8_t)*entry;
                int8_t kind = item_kind(state, item);
                if (kind != 1 && kind != 2 && kind != 8)
                    continue;
                *entry = 0xff;
                settled = 0;
                hand_over(state, plan, item, l15c_rd16(heroes, 2u * to));
                --common[from];
                ++common[to];
                break;
            }
        }
    }
}

/* 2.2.4 6c6e:1db4 (heroes). The items of each hero are listed (9095:00cf mode 2: the count ds:0x87c4 and the item
   numbers ds:0x8b92) into the original's frame: items (bp-0xe6) and the counts per hero (bp-0x2e): kind 7, kind 5,
   kind 6, kinds 1, 2 and 8, all. Kinds 6, 5 and 7 are passed on (6c6e:2078), then the common kinds evened out. */
void w2d_shareHeroItemsBlocks(const uint8_t *heroes, uint8_t *state, uint8_t *plan, const uint8_t *armies,
                              const uint8_t *listed, const uint8_t *list, uint8_t *items, uint8_t *counts)
{
    uint8_t *kind7 = counts, *kind5 = counts + 8, *kind6 = counts + 16, *common = counts + 24, *all = counts + 32;
    for (int16_t hero = 0; hero < HEROES; ++hero) {
        kind7[hero] = kind5[hero] = kind6[hero] = common[hero] = all[hero] = 0;
        for (int16_t slot = SLOTS; slot-- != 0;)
            items[SLOTS * hero + slot] = 0xff;
    }
    for (int16_t hero = 0; hero < HEROES; ++hero) {
        int16_t army = l15c_rd16(heroes, 2u * hero);
        if (army == -1)
            continue;
        W2D_CALL(w2d_l15c_listItems)(2, 0, 0, armies + (int32_t)army * L15C_ARMY_SIZE);
        for (int16_t slot = 0; slot < l15c_rd16(listed, 0); ++slot) {
            int16_t item = l15c_rd16(list, 2u * slot);
            items[SLOTS * hero + slot] = (uint8_t)item;
            switch (item_kind(state, item)) {
            case 1: case 2: case 8: ++common[hero]; break;
            case 5: ++kind5[hero]; break;
            case 6: ++kind6[hero]; break;
            case 7: ++kind7[hero]; break;
            default: break;
            }
            ++all[hero];
        }
    }
    W2D_CALL(w2d_l15c_passItems)(heroes, kind6, items, 6);
    W2D_CALL(w2d_l15c_passItems)(heroes, kind5, items, 5);
    W2D_CALL(w2d_l15c_passItems)(heroes, kind7, items, 7);
    even_out(heroes, state, plan, items, common);
}
