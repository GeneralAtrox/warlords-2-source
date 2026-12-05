#include "pilot_ab7.h"

#include <string.h>

W2C_CALLEE_HOOK(void, w2c_arrangeGroupPortraitsBlocksab7, (int16_t flag))
W2C_CALLEE_HOOK(void, w2c_drawGroupPanelBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_refreshCommandButtonsBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_stackMovementModeBlocksab7, (void))
W2C_CALLEE_HOOK(uint8_t, w2c_freeArmyGroupIdBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_showStackBlocksab7, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_showStackGroupBlocksab7, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_showStackSingleBlocksab7, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_redrawBoardBlocksab7, (void))

W2C_CALLEE_HOOK(void, w2c_pollInputBlocksab7, (void))
W2C_CALLEE_HOOK(int16_t, w2c_armiesSunkBlocksab7, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_clearSelectionMarksBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_hideStackMarkerBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_refreshSelectionBlocksab7, (int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_hiddenNeighbourMaskBlocksab7, (int16_t x, int16_t y, int16_t flag))
W2C_CALLEE_HOOK(void, w2c_centreOnStackBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_soundChordBlocksab7, (void))
W2C_CALLEE_HOOK(void, w2c_soundDingBlocksab7, (void))
W2C_CALLEE_HOOK(uint32_t, w2c_getFileStringBlocksab7, (uint32_t id))
W2C_CALLEE_HOOK(void, w2c_showMessageBlocksab7, (uint32_t text))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* The army record a far pointer (offset word, segment word) in one of the lists names: records sit at
   2e1d:0x8880 in the block `armies`. */
static uint8_t *army_at(uint8_t *armies, const uint8_t *far)
{
    return armies + (uint16_t)(word16(far, 0) - 0x8880);
}

/* 1.02 89e0:000a (FUN_89e0_000a): after the tile's selection changed. Makes the first selected army the leader
   (ds:0x5e62), lists the selected armies (state: count word, far pointers at +0x40), sets bit 0 of their flags
   (+0xc) and moves them all to the leader's tile (+0x12, +0x14). Then renumbers the groups: the tile's armies
   come in runs of the same group word; a run of one army gets group 0 (selected) or 2... see the types below:
   alone and selected 0, alone and not selected 2, several and selected 1, several and not selected 3; type 0 and
   2 become group id 0, type 3 id 1, type 1 takes one of the ids the armies already held (not 0 or 1, from the
   last found down) or a fresh one (1b62:0cde). Then stack_movement_mode; when flag is 0 and the leader's tile
   and ds:0x2eaa are as before it shows the stack (8611:0238 and 828e:0b27, or 828e:0afd for a single army),
   otherwise it redraws the board (8611:006c). */
void w2c_applyGroupPortraitsBlock(int16_t flag, uint8_t **leader, uint8_t *armies, uint8_t *panel,
                                  const uint8_t *count, uint8_t *state, uint8_t *twoMarked,
                                  const uint8_t *word2eaa)
{
    uint8_t *selected = panel, *group = panel + 0x10, *list = panel + 0x20, *picked = state + 0x40;
    int16_t oldX = (int16_t)word16(*leader, 0x12), oldY = (int16_t)word16(*leader, 0x14);
    uint16_t oldMark = word16(word2eaa, 0);
    int16_t n = (int16_t)word16(count, 0), taken = 0, i, e = 0, k = -1, at;
    uint16_t ids[8], size[8], flags[8];
    uint8_t id;

    *leader = NULL;
    memset(picked, 0, 32);
    for (i = 0; i < n; i++) {
        if (word16(selected, (uint16_t)(2 * i)) == 0)
            continue;
        uint8_t *army = army_at(armies, list + 4 * i);
        if (*leader == NULL)
            *leader = army;
        memcpy(picked + 4 * taken, list + 4 * i, 4);
        taken++;
        put16(army, 0xc, (uint16_t)(word16(army, 0xc) | 1));
    }
    put16(state, 0, (uint16_t)taken);
    put16(twoMarked, 0, taken > 1);
    for (i = 1; i < taken; i++) {
        uint8_t *army = army_at(armies, picked + 4 * i);
        put16(army, 0x12, word16(*leader, 0x12));
        put16(army, 0x14, word16(*leader, 0x14));
    }
    for (i = 0; i < n; i++) {
        id = army_at(armies, list + 4 * i)[0x11];
        if (id == 0 || id == 1)
            continue;
        for (at = 0; at < e && ids[at] != id; at++) {
        }
        if (at == e)
            ids[e++] = id;
    }
    for (i = 0; i < n; i++) {
        if (i == 0 || word16(group, (uint16_t)(2 * i)) != word16(group, (uint16_t)(2 * i - 2))) {
            k++;
            size[k] = 0;
            flags[k] = word16(army_at(armies, list + 4 * i), 0xc) & 1;
        }
        size[k]++;
    }
    k++;
    for (i = 0; i < k; i++)
        flags[i] = size[i] == 1 ? (flags[i] == 0 ? 2 : 0) : (flags[i] == 0 ? 3 : 1);
    at = 0;
    for (i = 0; i < k; i++) {
        if (flags[i] == 2 || flags[i] == 0) {
            id = 0;
        } else if (flags[i] == 3) {
            id = 1;
        } else {
            e--;
            id = e <= 0 ? W2C_CALL(w2c_freeArmyGroupIdBlocksab7)() : (uint8_t)ids[e];
        }
        for (uint16_t j = 0; j < size[i]; j++, at++)
            army_at(armies, list + 4 * at)[0x11] = id;
    }
    W2C_CALL(w2c_stackMovementModeBlocksab7)();
    if (flag == 0 && (int16_t)word16(*leader, 0x12) == oldX && (int16_t)word16(*leader, 0x14) == oldY &&
        word16(word2eaa, 0) == oldMark) {
        W2C_CALL(w2c_showStackBlocksab7)((int16_t)word16(*leader, 0), (int16_t)word16(*leader, 2));
        if ((int16_t)word16(state, 0) > 1)
            W2C_CALL(w2c_showStackGroupBlocksab7)((int16_t)word16(*leader, 0), (int16_t)word16(*leader, 2));
        else
            W2C_CALL(w2c_showStackSingleBlocksab7)((int16_t)word16(*leader, 0), (int16_t)word16(*leader, 2));
        return;
    }
    W2C_CALL(w2c_redrawBoardBlocksab7)();
}

/* The tail every group command shares: refresh the portraits (89e0:17e7 with `flag`), renumber and show the
   stack (89e0:000a), redraw the panel (89e0:0356) and the command buttons (8065:0174). */
static void refresh_panel(int16_t flag, uint8_t **leader, uint8_t *armies, uint8_t *panel, const uint8_t *count,
                          uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa)
{
    W2C_CALL(w2c_arrangeGroupPortraitsBlocksab7)(flag);
    w2c_applyGroupPortraitsBlock(0, leader, armies, panel, count, state, twoMarked, word2eaa);
    W2C_CALL(w2c_drawGroupPanelBlocksab7)();
    W2C_CALL(w2c_refreshCommandButtonsBlocksab7)();
}

/* 1.02 89e0:0910 (FUN_89e0_0910): selects every army of the tile whose group word is the one of army `slot`. */
void w2c_selectGroupPortraitBlock(int16_t slot, uint8_t **leader, uint8_t *armies, uint8_t *panel,
                                  const uint8_t *count, uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa)
{
    uint16_t wanted = word16(panel, (uint16_t)(0x10 + 2 * slot));
    for (int16_t i = 0; i < (int16_t)word16(count, 0); i++)
        put16(panel, (uint16_t)(2 * i), word16(panel, (uint16_t)(0x10 + 2 * i)) == wanted);
    refresh_panel(0, leader, armies, panel, count, state, twoMarked, word2eaa);
}

/* 1.02 89e0:0963 (FUN_89e0_0963): toggles army `slot`. Not selected: it is selected and takes the group of the
   first selected army. Selected: when its group has other armies it is deselected and given the lowest group
   number no army of the tile holds; alone in its group nothing changes. */
void w2c_toggleGroupArmyBlock(int16_t slot, uint8_t **leader, uint8_t *armies, uint8_t *panel,
                              const uint8_t *count, uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa)
{
    int16_t n = (int16_t)word16(count, 0), i, used[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    if (word16(panel, (uint16_t)(2 * slot)) == 0) {
        uint16_t first = 0;
        for (i = 0; i < n; i++) {
            if (word16(panel, (uint16_t)(2 * i)) != 0) {
                first = word16(panel, (uint16_t)(0x10 + 2 * i));
                break;
            }
        }
        put16(panel, (uint16_t)(0x10 + 2 * slot), first);
        put16(panel, (uint16_t)(2 * slot), 1);
    } else {
        for (i = 0; i < n; i++)
            used[word16(panel, (uint16_t)(0x10 + 2 * i))]++;
        if (used[word16(panel, (uint16_t)(0x10 + 2 * slot))] != 1) {
            for (i = 0; i < 8 && used[i] != 0; i++) {
            }
            put16(panel, (uint16_t)(2 * slot), 0);
            put16(panel, (uint16_t)(0x10 + 2 * slot), (uint16_t)i);
        }
    }
    refresh_panel(1, leader, armies, panel, count, state, twoMarked, word2eaa);
}

/* 1.02 89e0:0a55 (FUN_89e0_0a55): with a leader, puts every army of the tile in group 0 and selects them all. */
void w2c_joinTileGroupsBlock(uint8_t **leader, uint8_t *armies, uint8_t *panel, const uint8_t *count,
                             uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa)
{
    if (*leader == NULL)
        return;
    for (int16_t i = 0; i < (int16_t)word16(count, 0); i++) {
        put16(panel, (uint16_t)(0x10 + 2 * i), 0);
        put16(panel, (uint16_t)(2 * i), 1);
    }
    refresh_panel(1, leader, armies, panel, count, state, twoMarked, word2eaa);
}

/* 1.02 89e0:0a99 (FUN_89e0_0a99): gives each army of the tile its own group number (its place) and selects the first. */
void w2c_splitTileGroupsBlock(uint8_t **leader, uint8_t *armies, uint8_t *panel, const uint8_t *count,
                              uint8_t *state, uint8_t *twoMarked, const uint8_t *word2eaa)
{
    for (int16_t i = 0; i < (int16_t)word16(count, 0); i++) {
        put16(panel, (uint16_t)(0x10 + 2 * i), (uint16_t)i);
        put16(panel, (uint16_t)(2 * i), 0);
    }
    put16(panel, 0, 1);
    refresh_panel(1, leader, armies, panel, count, state, twoMarked, word2eaa);
}
