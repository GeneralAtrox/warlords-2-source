#include "dlane15_a.h"

#include <string.h>

enum { ARMY_TABLE = 0x8880, ARMY_SEGMENT = 0x2dc1, GROUPS = 0x24a, GROUP = 0x24c, GROUP_SIZE = 0x5c,
       GROUP_SOURCES = 6, CITY_RALLY = 49, GROUP_SLOTS = 8, CLEARED = 0x20 };

/* 2.2.4 6634:094a. Every active assault formation of the plan (count at +0x24a, 0x5c-byte records from +0x24c,
   last first) stops drawing troops from city: each of its four source slots (record +6, last first) naming the
   city becomes -1, and when the city's rally word (+49 of its 65-byte record) is set it is cleared and the city
   record sent (1762:17d9). */
void w2d_releaseAssaultSourceCityBlocks(int16_t city, uint8_t *plan, uint8_t *state)
{
    for (uint16_t group = (uint16_t)l15a_rd16(plan, GROUPS); group-- != 0;) {
        uint8_t *record = plan + GROUP + (uint16_t)(group * GROUP_SIZE);
        if (!l15a_rd16(record, 0))
            continue;
        for (uint32_t slot = 4; slot-- > 0;) {
            if (l15a_rd16(record, GROUP_SOURCES + 2 * slot) != city)
                continue;
            l15a_wr16(record, GROUP_SOURCES + 2 * slot, -1);
            uint32_t rally = L15A_CITIES + (uint16_t)(city * L15A_CITY_SIZE) + CITY_RALLY;
            if (l15a_rd16(state, rally)) {
                l15a_wr16(state, rally, 0);
                W2D_CALL(w2d_l15a_updateCity)(city);
            }
        }
    }
}

/* The army record a far pointer of the original names (it always points into the table 2dc1:8880). */
static const uint8_t *army_at(const uint8_t *armies, uint16_t offset)
{
    return armies + (uint16_t)(offset - ARMY_TABLE);
}

/* 2.2.4 67c5:0000. group is the selected group ds:0x8028: eight far pointers, then the dword ds:0x8048 and the
   selected army's far pointer ds:0x804c. Each army of the group is found in the table (army count 3ba8:0x181,
   searched downwards; -1 when absent), deleted through 67c5:017b without redrawing, and its pointer cleared. The
   two dwords are cleared after the loop. With redraw set the map square of the last army met is redrawn
   (67c5:1603, skipped when its x is -1). The status panel is refreshed (1762:1be4). */
void w2d_disbandSelectedGroupBlocks(int16_t redraw, uint8_t *group, const uint8_t *state, const uint8_t *armies)
{
    int16_t x = -1, y = -1;
    for (uint32_t i = 0; i < GROUP_SLOTS; ++i) {
        uint8_t *entry = group + 4 * i;
        uint16_t offset = (uint16_t)l15a_rd16(entry, 0), segment = (uint16_t)l15a_rd16(entry, 2);
        if (!offset && !segment)
            continue;
        int16_t index = l15a_rd16(state, L15A_ARMY_COUNT);
        for (;;) {
            int16_t previous = index--;
            if (!previous)
                break;
            if (segment == ARMY_SEGMENT && offset == (uint16_t)(index * L15A_ARMY_SIZE + ARMY_TABLE))
                break;
        }
        const uint8_t *army = army_at(armies, offset);
        x = l15a_rd16(army, 0);
        y = l15a_rd16(army, 2);
        if (index != -1)
            W2D_CALL(w2d_l15a_deleteArmy)(index, 0);
        memset(entry, 0, 4);
    }
    memset(group + CLEARED, 0, 8);
    if (redraw && x != -1)
        W2D_CALL(w2d_l15a_redrawAt)(x, y);
    W2D_CALL(w2d_l15a_refreshPanel)();
}

/* 2.2.4 67c5:00e5. list holds eight army indexes, -1 for none, taken last first: each army is deleted through
   67c5:017b without redrawing. With redraw set the square of the last one deleted is redrawn (67c5:1603, skipped
   when its x is -1), then the status panel is refreshed (1762:1be4). */
void w2d_disbandArmyListBlocks(const uint8_t *list, int16_t redraw, const uint8_t *armies)
{
    int16_t x = -1, y = -1;
    for (uint32_t i = 8; i-- > 0;) {
        int16_t id = l15a_rd16(list, 2 * i);
        if (id == -1)
            continue;
        const uint8_t *army = armies + (uint16_t)(id * L15A_ARMY_SIZE);
        x = l15a_rd16(army, 0);
        y = l15a_rd16(army, 2);
        W2D_CALL(w2d_l15a_deleteArmy)(id, 0);
    }
    if (redraw && x != -1)
        W2D_CALL(w2d_l15a_redrawAt)(x, y);
    W2D_CALL(w2d_l15a_refreshPanel)();
}

/* 2.2.4 67c5:1603. Redraws the map (bb3d:002d) when the square lies in the viewport (3ba8:0x175 top y, 0x177
   left x, 0x179 bottom y, 0x17b right x, inclusive), unless the side to move has level 1 and its watch word
   (3ba8:0x147) is clear. */
void w2d_redrawMapSquareIfShownBlocks(int16_t x, int16_t y, const uint8_t *state)
{
    uint32_t side = 2u * (uint16_t)l15a_rd16(state, L15A_SIDE);
    if (!l15a_rd16(state, L15A_WATCH + side) && l15a_rd16(state, L15A_LEVELS + side) == 1)
        return;
    if (l15a_rd16(state, L15A_VIEW_LEFT) > x || l15a_rd16(state, L15A_VIEW_RIGHT) < x ||
        l15a_rd16(state, L15A_VIEW_TOP) > y || l15a_rd16(state, L15A_VIEW_BOTTOM) < y)
        return;
    W2D_CALL(w2d_l15a_redrawMap)();
}
