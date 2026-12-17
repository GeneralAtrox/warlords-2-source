#include "dlane14_a.h"

#include <string.h>

enum { PRIORITY_ROW = 29, NEUTRAL = 15, NEUTRAL_ROW = 8, MAX_STRENGTH = 9, ANY_LAND_TYPE = 100, NO_OWNER = 255 };

/* 2.2.4 76ab:0000. Adds to an army's strength byte, capped at 9 (a signed byte compare, so a wrapped sum stays). */
void w2d_addArmyStrength(W2DArmy *army, int16_t amount)
{
    army->bytes8to11[0] = (uint8_t)(army->bytes8to11[0] + amount);
    if ((int8_t)army->bytes8to11[0] > MAX_STRENGTH)
        army->bytes8to11[0] = MAX_STRENGTH;
}

/* 2.2.4 76ab:002a. W3 GetDispPri (War3/ds.cpp:690): a side's row of 29 display priorities; the neutral side 15 uses
   row 8. */
const int8_t *w2d_getDispPri(const int8_t *priorities, int16_t side)
{
    return priorities + PRIORITY_ROW * (side == NEUTRAL ? NEUTRAL_ROW : side);
}

/* 2.2.4 76ab:004c. The record number of an army, searched from the top of the table down; 0 when it is not one. */
int16_t w2d_armyNumber(const W2DArmy *armies, int16_t count, const W2DArmy *army)
{
    for (int16_t i = count; i-- > 0;) {
        if (&armies[i] == army)
            return i;
    }
    return 0;
}

/* 2.2.4 76ab:0261. The lowest army at a square, or none, and then the square's occupied bit 0x10 is cleared. */
W2DArmy *w2d_findArmyOrClearTile(W2DArmy *armies, int16_t count, uint8_t *tiles, const W2DPoint *at)
{
    W2DArmy *found = NULL;
    for (int16_t i = count; i-- > 0;) {
        if (armies[i].position.x == at->x && armies[i].position.y == at->y)
            found = &armies[i];
    }
    if (!found)
        tiles[(uint16_t)(at->y * 2 * W2D_MAP_WIDTH + at->x * 2) + 1] &= 0xef;
    return found;
}

/* 2.2.4 76ab:02fa. Sends a new army's record with its number as command 0x11 (w2d_sendAddArmyRecord). */
void w2d_announceNewArmy(const W2DArmy *armies, const W2DArmy *army)
{
    int16_t index = (int16_t)(army - armies);
    W2D_CALL(w2d_l14_aAddArmy)((const uint8_t *)army, index);
}

/* 2.2.4 76ab:0426. Command 0x13's receiver: the record replaces army number index, as W3 kCommUpdateArmy
   (War3/comms.cpp:1206) does. */
void w2d_storeArmyRecord(W2DArmy *armies, int16_t index, const W2DArmy *record)
{
    memcpy(&armies[index], record, sizeof *record);
}

/* 2.2.4 76ab:044c. W3 msgAddArmy (War3/army.cpp:62): the first free record of the table, raised into the army count
   and initialised in place for the current side by the live allocator; none when all are in use. */
W2DArmy *w2d_msgAddArmy(W2DProduction *p)
{
    W2DArmyMap *map = p->world->map;
    W2DArmy probe;
    int16_t index;
    memset(&probe, 0, sizeof probe);
    if (!w2d_prepareNewArmy(p, &probe, &index))
        return NULL;
    if (map->army_count <= index)
        map->army_count = (int16_t)(index + 1);
    w2d_prepareNewArmy(p, &map->armies[index], &index);
    return &map->armies[index];
}

/* 2.2.4 76ab:0886. Whether an army of a type stands at a square. Type 100 asks for any army but types 5, 8 and 9;
   any other type compares its low byte. */
uint8_t w2d_stackHasArmyType(const W2DArmy *armies, int16_t count, int16_t x, int16_t y, int16_t type)
{
    for (int16_t i = count; i-- > 0;) {
        const W2DArmy *army = &armies[i];
        if (army->position.x != x || army->position.y != y)
            continue;
        if (type == ANY_LAND_TYPE) {
            if (army->type != 5 && army->type != 8 && army->type != 9)
                return 1;
        } else if (army->type == (int8_t)type) {
            return 1;
        }
    }
    return 0;
}

/* 2.2.4 76ab:0b85. An army's owner, or 255 when the record's position is 0, 0 (the original tests the record, not
   the pointer). */
int16_t w2d_armyOwner(const W2DArmy *army)
{
    if (army->position.x == 0 && army->position.y == 0)
        return NO_OWNER;
    return army->owner;
}

/* 2.2.4 76ab:10d8. A square check that 2.2.4 has switched off: false for every square (callers ab5f:0703 with an
   army's square, b77b:0550 with -1, -1). */
uint8_t w2d_squareCheckDisabled(int16_t x, int16_t y)
{
    (void)x;
    (void)y;
    return 0;
}
