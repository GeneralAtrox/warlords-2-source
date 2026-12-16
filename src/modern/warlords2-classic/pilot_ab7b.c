#include "pilot_ab7.h"

#include <string.h>

#include "pilot_c.h"
#include "pilot_r.h"
#include "pilot_h.h"
#include "pilot_z.h"
#include "pilot_z2.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* A far pointer entry (offset word, segment word) of the lists is null when both words are zero. */
static int entry_set(const uint8_t *entry)
{
    return word16(entry, 0) != 0 || word16(entry, 2) != 0;
}

static uint8_t *army_at(uint8_t *armies, const uint8_t *entry)
{
    return armies + (uint16_t)(word16(entry, 0) - 0x8880);
}

/* 1.02 8c07:06eb (FUN_8c07_06eb, select_army_stack_for_movement): selects the armies of the current side that
   stand on `army`'s tile and share its group (a group other than 0), or `army` itself: sets flag 0x200 (word +0xc)
   on them, lists them (state+0x40, far pointers to the records) and makes the one with the highest rank
   (types[type], the current side's army-type table, signed bytes; the first found from the last record down
   wins ties; record 0 when none) the leader (ds:0x5e62). Then stack_movement_mode, the rank sort (1b62:09ce) and
   the screen updates (89e0:0000, 828e:0af3, 8c07:0955 with 1); the centring call 8611:05b4 follows for a side
   without a computer type, or when ds:0x159 is set and ds:0x3254 is clear or the leader's tile class (8611:1055,
   tileTable) is not 0x0e. Returns 0 at once when it is not a computer turn and the armies on the tile have sunk
   (1b62:0ea0); otherwise 1. */
int16_t w2c_selectArmyGroupBlock(uint8_t *army, uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                 const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *word159,
                                 const uint8_t *word3254, const uint8_t *tileTable, const uint8_t *types,
                                 uint8_t **leader, uint8_t *state, uint8_t *twoMarked)
{
    uint8_t *list = state + 0x40;
    const uint8_t *rank = types + (uint16_t)(w2c_armyTypeRecordOffset((int16_t)word16(side, 0)) - 0x60b);
    int16_t taken = 0, best = 0, n;
    int8_t bestRank = -1;
    uint16_t group;

    if (w2c_isComputerTurn(side, sideTypes, humanOverride) == 0 &&
        W2C_CALL(w2c_armiesSunkBlocksab7)((int16_t)word16(army, 0), (int16_t)word16(army, 2)) != 0)
        return 0;
    group = army[0x11];
    memset(list, 0, 32);
    for (n = (int16_t)word16(armyCount, 0) - 1; n >= 0; n--) {
        uint8_t *a = armies + (uint16_t)(n * 0x16);
        if (word16(a, 0) != word16(army, 0) || word16(a, 2) != word16(army, 2) || a[5] != side[0])
            continue;
        if (!((a[0x11] == group && group != 0) || a == army))
            continue;
        put16(a, 0xc, (uint16_t)(word16(a, 0xc) | 0x200));
        put16(list, (uint16_t)(4 * taken), (uint16_t)(0x8880 + n * 0x16));
        put16(list, (uint16_t)(4 * taken + 2), 0x1e1d);
        taken++;
        if ((int8_t)rank[(int8_t)a[4]] > bestRank) {
            bestRank = (int8_t)rank[(int8_t)a[4]];
            best = n;
        }
    }
    *leader = armies + (uint16_t)(best * 0x16);
    W2C_CALL(w2c_stackMovementModeBlocksab7)();
    w2c_sortCurrentStackByRankBlock(twoMarked, state, armies, types);
    W2C_CALL(w2c_clearSelectionMarksBlocksab7)();
    W2C_CALL(w2c_hideStackMarkerBlocksab7)();
    W2C_CALL(w2c_refreshSelectionBlocksab7)(1);
    if (word16(sideTypes, (uint16_t)(2 * word16(side, 0))) == 0 ||
        (word16(word159, 0) != 0 &&
         (word16(word3254, 0) == 0 ||
          tileTable[(uint16_t)W2C_CALL(w2c_hiddenNeighbourMaskBlocksab7)((int16_t)word16(*leader, 0),
                                                                         (int16_t)word16(*leader, 2), 1)] != 0x0e)))
        W2C_CALL(w2c_centreOnStackBlocksab7)();
    return 1;
}

/* 1.02 8c07:08fb (skip_selected_armies): without a leader returns 0. Otherwise sets flag 0x40 (word +0xc) on the
   leader, or with several armies selected (ds:0x2bda) on every listed army (the list at ds:0x5e3e), then clears
   ds:0x2ea6 and redraws the board (8611:006c). Returns 1. */
int16_t w2c_markSelectedArmiesDoneBlock(uint8_t **leader, uint8_t *armies, const uint8_t *twoMarked,
                                        const uint8_t *list, uint8_t *word2ea6)
{
    if (*leader == NULL)
        return 0;
    if (word16(twoMarked, 0) == 0) {
        put16(*leader, 0xc, (uint16_t)(word16(*leader, 0xc) | 0x40));
    } else {
        for (int16_t i = 7; i >= 0; i--) {
            if (entry_set(list + 4 * i)) {
                uint8_t *a = army_at(armies, list + 4 * i);
                put16(a, 0xc, (uint16_t)(word16(a, 0xc) | 0x40));
            }
        }
        put16(word2ea6, 0, 0);
        W2C_CALL(w2c_redrawBoardBlocksab7)();
    }
    return 1;
}

/* 1.02 8c07:019b (update_army_selection_and_tutorial, also reached as auto_tutorial_hook_5): after the stack
   marker is hidden (828e:0af3) and the input polled (177b:003d), picks the next available army of the side
   (8c07:040e, nearest to ds:0x3250). None: the leader (ds:0x5e62) is cleared and the chord sounds; else its group
   is selected (8c07:06eb) and the ding sounds. Then the group panel (89e0:0356) and the buttons (8065:0174) are
   redrawn. With the tutorial on (3c04:0x12e) up to three one-time hints show, each by a bit of the byte at
   3c04:0x134: 0x08 at once (string 3:0x19), 0x10 when a city not owned by the side lies beside the leader (the
   eight offsets dx, dy; string 4:0x19), 0x80 when the leader is a type 0x1c army on a tile whose class
   (classes[tiles[y * 0xe0 + x * 2]]) is 0x0b (string 5:0x19). Returns 1. */
int16_t w2c_selectNextArmyBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *word159,
                                const uint8_t *word3254, const uint8_t *tileTable, const uint8_t *types,
                                uint8_t **leader, uint8_t *state, uint8_t *twoMarked, uint8_t *pos,
                                uint8_t *tutorialFlag, uint8_t *tutorialBits, const uint8_t *cities,
                                const uint8_t *dx, const uint8_t *dy, const uint8_t *tiles,
                                const uint8_t *classes)
{
    static const uint8_t nobody[0x20] = {0};
    uint32_t found;

    W2C_CALL(w2c_hideStackMarkerBlocksab7)();
    W2C_CALL(w2c_pollInputBlocksab7)();
    found = w2c_findNextAvailableArmyBlock(side, armyCount, armies, pos, 0x1e1d);
    if (found == 0) {
        *leader = NULL;
        W2C_CALL(w2c_soundChordBlocksab7)();
    } else {
        w2c_selectArmyGroupBlock(armies + (uint16_t)((uint16_t)found - 0x8880), armies, armyCount, side, sideTypes,
                                 humanOverride, word159, word3254, tileTable, types, leader, state, twoMarked);
        W2C_CALL(w2c_soundDingBlocksab7)();
    }
    W2C_CALL(w2c_drawGroupPanelBlocksab7)();
    W2C_CALL(w2c_refreshCommandButtonsBlocksab7)();
    if (word16(tutorialFlag, 0) != 0) {
        /* With no army left the original reads the record at 0000:0000 (zeros in practice); so do we. */
        const uint8_t *at = *leader != NULL ? *leader : nobody;
        if ((tutorialBits[0] & 8) == 0) {
            tutorialBits[0] |= 8;
            W2C_CALL(w2c_showMessageBlocksab7)(W2C_CALL(w2c_getFileStringBlocksab7)(0x30019));
        }
        if ((tutorialBits[0] & 0x10) == 0) {
            for (int16_t i = 0; i < 8; i++) {
                int16_t x = (int16_t)(word16(at, 0) + word16(dx, (uint16_t)(2 * i)));
                int16_t y = (int16_t)(word16(at, 2) + word16(dy, (uint16_t)(2 * i)));
                int16_t city = w2c_getCityAtBlock(x, y, cities);
                if (city >= 0 && (int8_t)cities[(uint16_t)(2 + city * 0x41 + 0x15)] != (int16_t)word16(side, 0)) {
                    tutorialBits[0] |= 0x10;
                    W2C_CALL(w2c_showMessageBlocksab7)(W2C_CALL(w2c_getFileStringBlocksab7)(0x40019));
                    break;
                }
            }
        }
        if ((int8_t)tutorialBits[0] >= 0 &&
            classes[tiles[(uint16_t)(word16(at, 2) * 0xe0 + word16(at, 0) * 2)]] == 0x0b &&
            at[4] == 0x1c) {
            tutorialBits[0] |= 0x80;
            W2C_CALL(w2c_showMessageBlocksab7)(W2C_CALL(w2c_getFileStringBlocksab7)(0x50019));
        }
    }
    return 1;
}

/* 1.02 8c07:03a6 (clear_selected_army_flag): without a leader returns 0. Otherwise polls the input (177b:003d),
   clears flag bit 0 (word +0xc) and sets +0x11 to 1 on the leader, or with several selected (ds:0x2bda) on every
   listed army (ds:0x5e3e), then selects the next army (8c07:019b) and returns its result. */
int16_t w2c_defendSelectedArmiesBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                                      const uint8_t *sideTypes, const uint8_t *humanOverride,
                                      const uint8_t *word159, const uint8_t *word3254, const uint8_t *tileTable,
                                      const uint8_t *types, uint8_t **leader, uint8_t *state, uint8_t *twoMarked,
                                      uint8_t *pos, uint8_t *tutorialFlag, uint8_t *tutorialBits,
                                      const uint8_t *cities, const uint8_t *dx, const uint8_t *dy,
                                      const uint8_t *tiles, const uint8_t *classes)
{
    if (*leader == NULL)
        return 0;
    W2C_CALL(w2c_pollInputBlocksab7)();
    if (word16(twoMarked, 0) == 0) {
        put16(*leader, 0xc, (uint16_t)(word16(*leader, 0xc) & 0xfffe));
        (*leader)[0x11] = 1;
    } else {
        for (int16_t i = 7; i >= 0; i--) {
            const uint8_t *entry = state + 0x40 + 4 * i;
            if (entry_set(entry)) {
                uint8_t *a = army_at(armies, entry);
                put16(a, 0xc, (uint16_t)(word16(a, 0xc) & 0xfffe));
                a[0x11] = 1;
            }
        }
    }
    return w2c_selectNextArmyBlock(armies, armyCount, side, sideTypes, humanOverride, word159, word3254, tileTable,
                                   types, leader, state, twoMarked, pos, tutorialFlag, tutorialBits, cities, dx, dy,
                                   tiles, classes);
}

/* 1.02 8c07:0393 (run_army_selection_tutorial_hook): polls the input (177b:003d), marks the selected armies done
   (8c07:08fb) and selects the next army (8c07:019b); returns that result. */
int16_t w2c_skipArmyGroupBlock(uint8_t *armies, const uint8_t *armyCount, const uint8_t *side,
                               const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *word159,
                               const uint8_t *word3254, const uint8_t *tileTable, const uint8_t *types,
                               uint8_t **leader, uint8_t *state, uint8_t *twoMarked, uint8_t *pos,
                               uint8_t *tutorialFlag, uint8_t *tutorialBits, const uint8_t *cities,
                               const uint8_t *dx, const uint8_t *dy, const uint8_t *tiles,
                               const uint8_t *classes, uint8_t *word2ea6)
{
    W2C_CALL(w2c_pollInputBlocksab7)();
    w2c_markSelectedArmiesDoneBlock(leader, armies, twoMarked, state + 0x40, word2ea6);
    return w2c_selectNextArmyBlock(armies, armyCount, side, sideTypes, humanOverride, word159, word3254, tileTable,
                                   types, leader, state, twoMarked, pos, tutorialFlag, tutorialBits, cities, dx, dy,
                                   tiles, classes);
}
