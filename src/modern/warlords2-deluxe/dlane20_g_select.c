#include "dlane20_g.h"

#include <string.h>

/* Army selection of Deluxe 2.2.4 segment ab5f: the "next group" search over the side's armies, the commands that
   end a group's moves (quit, defend) and the step to the next army with a standing order. W3 0.10b
   War3/select.cpp keeps the same names: fActive is flag bit 1, fQuit 0x40 and fUsedLoop 0x200. */

enum { ACTIVE = 1, QUIT = 0x40, USED_LOOP = 0x200, GROUP_DEFEND = 1 };
enum { FAR_AWAY = 10000, ON_CURSOR = 9000 };

typedef struct {
    int16_t fresh, used;
} Candidates;

static int16_t abs16(int16_t value)
{
    return (int16_t)(value < 0 ? -(int32_t)value : value);
}

static int16_t distance_to(const uint8_t *army, const uint8_t *cursor)
{
    int16_t dx = (int16_t)(l20g_rd16(army, L20G_X) - l20g_rd16(cursor, 0));
    int16_t dy = (int16_t)(l20g_rd16(army, L20G_Y) - l20g_rd16(cursor, 2));
    return (int16_t)(abs16(dx) + abs16(dy));
}

static uint32_t army_pointer(int16_t index)
{
    return (uint32_t)L20G_ARMY_SEGMENT << 16 | (uint16_t)(L20G_ARMY_TABLE + L20G_RECORD * index);
}

/* The three copies of the scan in the original (043b, 0ab5, 0bbf) agree instruction for instruction: armies of the
   side on the map, active and not quit, counting down from the army count; the nearest to the cursor in each tier
   (used in this loop or not) wins, a later index keeping a tie. */
static Candidates scan_groups(const uint8_t *armies, const uint8_t *game, const uint8_t *cursor)
{
    Candidates found = { -1, -1 };
    int16_t fresh_distance = FAR_AWAY, used_distance = FAR_AWAY;
    uint16_t index = (uint16_t)l20g_rd16(game, L20G_GAME_ARMIES);
    while (index-- != 0) {
        const uint8_t *army = armies + L20G_RECORD * index;
        uint16_t flags = (uint16_t)l20g_rd16(army, L20G_FLAGS);
        if (army[L20G_OWNER] != game[L20G_GAME_SIDE] || l20g_rd16(army, L20G_X) < 0 || !(flags & ACTIVE) ||
            (flags & QUIT))
            continue;
        int16_t distance = distance_to(army, cursor);
        if (!distance)
            distance = ON_CURSOR;
        if (flags & USED_LOOP) {
            if (distance < used_distance) {
                found.used = (int16_t)index;
                used_distance = distance;
            }
        } else if (distance < fresh_distance) {
            found.fresh = (int16_t)index;
            fresh_distance = distance;
        }
    }
    return found;
}

/* 2.2.4 ab5f:043b (W3 select.cpp:435 findNextGroup, testOnly FALSE): the next army to select. The cursor moves to
   it; when only armies already used in this loop remain, the loop starts again (every army of the side loses
   0x200). */
uint32_t w2d_findNextGroup(uint8_t *armies, const uint8_t *game, uint8_t *cursor)
{
    Candidates found = scan_groups(armies, game, cursor);
    int16_t chosen = found.fresh;
    if (chosen == -1) {
        if (found.used == -1)
            return 0;
        chosen = found.used;
    }
    const uint8_t *army = armies + L20G_RECORD * (uint16_t)chosen;
    l20g_wr16(cursor, 0, l20g_rd16(army, L20G_X));
    l20g_wr16(cursor, 2, l20g_rd16(army, L20G_Y));
    if (found.fresh == -1) {
        uint16_t index = (uint16_t)l20g_rd16(game, L20G_GAME_ARMIES);
        while (index-- != 0) {
            uint8_t *other = armies + L20G_RECORD * index;
            if (other[L20G_OWNER] == game[L20G_GAME_SIDE])
                l20g_wr16(other, L20G_FLAGS, (int16_t)(l20g_rd16(other, L20G_FLAGS) & ~USED_LOOP));
        }
    }
    return army_pointer(chosen);
}

/* 2.2.4 ab5f:0ab5 (findNextGroup with testOnly TRUE): whether any army is left to select. */
uint8_t w2d_anyNextGroup(const uint8_t *armies, const uint8_t *game, const uint8_t *cursor)
{
    Candidates found = scan_groups(armies, game, cursor);
    return (uint8_t)(found.fresh != -1 || found.used != -1);
}

/* 2.2.4 ab5f:0bbf: whether an army not yet used in this loop is left. */
uint8_t w2d_anyUnusedGroup(const uint8_t *armies, const uint8_t *game, const uint8_t *cursor)
{
    return (uint8_t)(scan_groups(armies, game, cursor).fresh != -1);
}

/* 2.2.4 ab5f:0362: the next army with a standing order (ab5f:05e3) becomes the selection, or nothing is selected. */
void w2d_selectNextStandingArmy(uint8_t *selected)
{
    W2D_CALL(w2d_l20_g_clearPath)();
    W2D_CALL(w2d_l20_g_stopAnim)();
    uint32_t army = W2D_CALL(w2d_l20_g_nextStanding)();
    if (!army) {
        memset(selected, 0, 4);
        W2D_CALL(w2d_l20_g_blankInfo)();
    } else {
        W2D_CALL(w2d_l20_g_selectArmy)(army);
        W2D_CALL(w2d_l20_g_stackInfo)();
    }
    W2D_CALL(w2d_l20_g_legalButtons)();
    W2D_CALL(w2d_l20_g_notifyView)();
}

/* 2.2.4 ab5f:03b3 (W3 select.cpp:105 msgCommandQuitGroup): the group quits through comm, then the next group. */
void w2d_msgCommandQuitGroup(void)
{
    W2D_CALL(w2d_l20_g_sendClearPath)();
    W2D_CALL(w2d_l20_g_sendQuit)();
    W2D_CALL(w2d_l20_g_nextGroup)();
}

static void defend(uint8_t *armies, uint32_t pointer)
{
    uint8_t *army = armies + ((uint16_t)pointer - L20G_ARMY_TABLE);
    l20g_wr16(army, L20G_FLAGS, (int16_t)(l20g_rd16(army, L20G_FLAGS) & ~ACTIVE));
    army[L20G_GROUP_ID] = GROUP_DEFEND;
}

/* 2.2.4 ab5f:03c6 (W3 select.cpp:126 msgDefendGroup): the selected army, or in group mode each group cell, stops
   being active and joins the defenders (group id 1); then the next group. */
int16_t w2d_msgDefendGroup(const uint8_t *cells, uint8_t *armies, const uint8_t *mode)
{
    uint32_t selected = l20g_far(cells + L20G_SELECTED);
    if (!selected)
        return 0;
    W2D_CALL(w2d_l20_g_stopAnim)();
    if (!*mode) {
        defend(armies, selected);
    } else {
        for (int i = L20G_GROUP_SIZE; i-- > 0;) {
            uint32_t member = l20g_far(cells + 4 * i);
            if (member)
                defend(armies, member);
        }
    }
    W2D_CALL(w2d_l20_g_nextGroup)();
    return 1;
}
