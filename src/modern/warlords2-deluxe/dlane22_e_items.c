#include "dlane22_e.h"

#include "pilot_da.h"

/* The query that fills the pick list's scratch (Deluxe 2.2.4 9095:00cf): the count, up to 30 slots and a 32-byte
   name per slot. The items an army carries (operation 2) are pilot_da.c's w2d_itemQueryScratch, the army its far
   pointer names w2d_armyIndexFromFar; the rest is here. */

enum { ARMY_SEGMENT = 0x2dc1, ARMY_BANK = 0x8880, ROWS = 30, NAME_SIZE = 32, NAME_AT = 10 };
enum { ITEMS = 0xce9, ITEM_COUNT = 22, ITEM_SIZE = 29, STATUS = 22, ITEM_X = 25, ITEM_Y = 27, ON_GROUND = 1 };
enum { CLEAR = 0, CARRIED = 2, GROUND = 3, HERE = 6, ARMY_SETS = 8, CITY_SETS = 9, SHIELD_SETS = 10 };
/* The original's frame (bp-0x5e..bp-1): the shield, city and army records, the flag byte and the army word. */
enum { SHIELD_RECORD = 0x00, CITY_RECORD = 0x1e, ARMY_RECORD = 0x3c, FLAG = 0x5b, ARMY_WORD = 0x5c };

static uint16_t rd16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* Appends the items lying on the ground at (x, y). */
static void list_ground(const uint8_t *game, int16_t x, int16_t y, uint8_t *count, uint8_t *list, uint8_t *names)
{
    for (int16_t i = 0; i < ITEM_COUNT; ++i) {
        const uint8_t *item = game + ITEMS + ITEM_SIZE * i;
        if ((int16_t)rd16(item, ITEM_X) != x || (int16_t)rd16(item, ITEM_Y) != y || item[STATUS] != ON_GROUND)
            continue;
        const uint16_t n = rd16(count, 0);
        wr16(list, (uint16_t)(2 * n), (uint16_t)i);
        W2D_CALL(w2d_l22_e_strcpy)(names + (uint16_t)(NAME_SIZE * n), item);
        wr16(count, 0, (uint16_t)(n + 1));
    }
}

/* One reader's sets: names until the reader fails, each first letter upper-cased. The failed read's name is
   copied too, but not counted. */
static void list_sets(int16_t mode, uint8_t *frame, uint8_t *count, uint8_t *list, uint8_t *names)
{
    const uint16_t at = mode == SHIELD_SETS ? SHIELD_RECORD : mode == CITY_SETS ? CITY_RECORD : ARMY_RECORD;
    for (int16_t i = 0;; ++i) {
        uint8_t found;
        if (mode == SHIELD_SETS)
            found = W2D_CALL(w2d_l22_e_readShield)((int16_t)(i + 1), frame + at);
        else if (mode == CITY_SETS)
            found = W2D_CALL(w2d_l22_e_readCity)((int16_t)(i + 1), frame + at);
        else
            found = W2D_CALL(w2d_l22_e_readArmy)((int16_t)(i + 1), frame + at);
        frame[FLAG] = (uint8_t)(found == 0);
        uint8_t *name = names + (uint16_t)(NAME_SIZE * i);
        W2D_CALL(w2d_l22_e_strcpy)(name, frame + at + NAME_AT);
        if (frame[FLAG])
            return;
        wr16(count, 0, (uint16_t)(rd16(count, 0) + 1));
        wr16(list, (uint16_t)(2 * i), (uint16_t)i);
        name[0] = (uint8_t)W2D_CALL(w2d_l22_e_toUpper)((int8_t)name[0]);
    }
}

/* 2.2.4 9095:00cf: the operation's list (11-entry jump table at 9095:0493); any other only clears the count. */
void w2d_buildPickList(int16_t mode, int16_t x, int16_t y, uint16_t offset, uint16_t segment,
    const uint8_t *game, const uint8_t *armies, uint8_t *frame, uint8_t *count, uint8_t *list, uint8_t *names)
{
    frame[FLAG] = 0;
    wr16(count, 0, 0);
    switch (mode) {
    case CLEAR:
        for (int16_t i = 0; i < ROWS; ++i) {
            wr16(list, (uint16_t)(2 * i), 0);
            names[NAME_SIZE * i] = 0;
        }
        break;
    case CARRIED:
    case HERE: {
        const int16_t army = w2d_armyIndexFromFar(game, offset, segment, ARMY_SEGMENT);
        wr16(frame, ARMY_WORD, (uint16_t)army);
        if (mode == HERE) {
            const uint8_t *record = armies + (uint16_t)(offset - ARMY_BANK);
            x = (int16_t)rd16(record, 0);
            y = (int16_t)rd16(record, 2);
        }
        w2d_itemQueryScratch(game, army, count, list, names);
        if (mode == HERE)
            list_ground(game, x, y, count, list, names);
        break;
    }
    case GROUND:
        list_ground(game, x, y, count, list, names);
        break;
    case ARMY_SETS:
    case CITY_SETS:
    case SHIELD_SETS:
        list_sets(mode, frame, count, list, names);
        break;
    default:
        break;
    }
}
