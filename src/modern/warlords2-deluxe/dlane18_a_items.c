#include "dlane18_a.h"

/* Item hand-over helpers of the item dialog (8b30:09e3 and 0b50 call them). The 22 map items are 29-byte records in
   segment 3ba8; items 0-7 are the sides' standards. */

enum { ITEM_STATE = 0xcff, ITEM_HOLDER = 0xd00, ITEM_X = 0xd02, ITEM_Y = 0xd04, ITEM_SIZE = 29, STANDARDS = 8 };
enum { LOST = 0, ON_GROUND = 1, CARRIED = 3 };
enum { ARMY_COUNT = 0x181, ARMY_SIZE = 22, ROAD_ROW = 0x70, PLANTED = 0x40 };
enum { TILE_ROW = 0xe0, TILE_SIZE = 2, TILE_CLASSES = 0x710, WATER = 2 };

static uint16_t item_at(int16_t item, uint16_t field)
{
    return (uint16_t)(field + ITEM_SIZE * item);
}

/* 2.2.4 89e7:071c. The army takes the item. The holder is set only when army is one of the army records; taking a
   standard clears the planted mark on the army's square. */
void w2d_giveItemToArmyBlocks(const uint8_t *army, int16_t item, uint8_t *state, const uint8_t *armies, uint8_t *roads)
{
    if (item < 0)
        return;
    state[item_at(item, ITEM_STATE)] = CARRIED;
    for (int16_t index = l18a_rd16(state, ARMY_COUNT); index-- != 0;) {
        if (army == armies + (uint16_t)(ARMY_SIZE * index)) {
            l18a_wr16(state, item_at(item, ITEM_HOLDER), index);
            break;
        }
    }
    if (item < STANDARDS)
        roads[(uint16_t)(l18a_rd16(army, 2) * ROAD_ROW + l18a_rd16(army, 0))] &= (uint8_t)~PLANTED;
}

/* 2.2.4 89e7:079b. The item is put down at the square: lost in water (with a sound for a side that hears it), else
   left lying there. */
void w2d_dropItemAtBlocks(const uint8_t *at, int16_t item, uint8_t *state, const uint8_t *tiles)
{
    const int16_t x = l18a_rd16(at, 0), y = l18a_rd16(at, 2);
    const uint8_t terrain = tiles[(uint16_t)(y * TILE_ROW + x * TILE_SIZE)];
    const int16_t terrain_class = (int8_t)state[TILE_CLASSES + terrain];
    if (item < 0)
        return;
    if (terrain_class == WATER) {
        state[item_at(item, ITEM_STATE)] = LOST;
        if (!W2D_CALL(w2d_l18a_quietSide)())
            W2D_CALL(w2d_l18a_lostSound)();
    } else {
        state[item_at(item, ITEM_STATE)] = ON_GROUND;
        l18a_wr16(state, item_at(item, ITEM_HOLDER), 0);
        l18a_wr16(state, item_at(item, ITEM_X), x);
        l18a_wr16(state, item_at(item, ITEM_Y), y);
    }
}
