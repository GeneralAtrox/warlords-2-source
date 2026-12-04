#include "pilot_d.h"

static uint16_t wordAt(const uint8_t *block, uint16_t byteOffset) {
    return (uint16_t)(block[byteOffset] | (block[byteOffset + 1] << 8));
}

static void setWord(uint8_t *block, uint16_t byteOffset, uint16_t value) {
    block[byteOffset] = (uint8_t)value;
    block[byteOffset + 1] = (uint8_t)(value >> 8);
}

static uint16_t absWord(uint16_t v) {
    uint16_t sign = (uint16_t)((int16_t)v >> 15);
    return (uint16_t)((v ^ sign) - sign);
}

/* 1.02 6087:0427 (FUN_6087_0427): plan records are 29 bytes, 22 of them from 3c04:0xcfd (+2 state, +3 army
   word, +5 x, +7 y). Every plan in state 1 aimed at tile (x,y) goes to state 3 and gets the index of the army
   record that the far pointer at ds:0x5e5e points at (-1 when none does). A tile whose terrain class is 10
   takes plans on the tile or its right/below neighbour; any other tile takes only plans exactly on it.
   terrain is 160:0 (word per tile, 0xe0 per row), tileTable 3c04:0x710, armyCount 3c04:0x181, armyPointer
   the 4 bytes at ds:0x5e5e (armies are 22-byte records from 160:0x8880;
   armiesSegment is that segment as the pointer holds it, relocated: the checker uses 0x1e1d). */
void w2c_assignPlansAtTile(int16_t x, int16_t y, const uint8_t *terrain, const uint8_t *tileTable,
                           uint8_t *plans, const uint8_t *armyCount, const uint8_t *armyPointer,
                           uint16_t armiesSegment) {
    int16_t wide = tileTable[terrain[(uint16_t)(y * 0xe0 + x * 2)]] == 10;
    if (wordAt(armyPointer, 0) == 0 && wordAt(armyPointer, 2) == 0) {
        return;
    }
    for (int16_t p = 0x16; p-- > 0;) {
        uint8_t *plan = plans + p * 0x1d;
        int16_t px = (int16_t)wordAt(plan, 5), py = (int16_t)wordAt(plan, 7);
        if (plan[2] != 1) {
            continue;
        }
        if (!wide) {
            if (px != x || py != y) {
                continue;
            }
        } else if (px < x || px > (int16_t)(x + 1) || py < y || py > (int16_t)(y + 1)) {
            continue;
        }
        plan[2] = 3;
        uint16_t i = wordAt(armyCount, 0);
        for (;;) {
            uint16_t before = i;
            i--;
            if (before == 0) {
                break;
            }
            if (wordAt(armyPointer, 2) == armiesSegment && (uint16_t)(i * 0x16 + 0x8880) == wordAt(armyPointer, 0)) {
                break;
            }
        }
        setWord(plan, 3, i);
    }
}

/* 1.02 4c49:104a (FUN_4c49_104a): direction is an (x,y) word pair. Looks it up in the 8 direction pairs at
   +0xbc of the workspace (451b:002a's block; 8 when absent), then replaces it with the pair at index
   (dice(1,5) + found - 2) % 8 (signed remainder, so it may step back one into +0xb8). */
void w2c_turnDirectionAtRandom(W2cRandom *r, int16_t *direction, const uint8_t *workspace) {
    int16_t i;
    for (i = 0; i < 8; i++) {
        if (wordAt(workspace, (uint16_t)(0xbc + i * 4)) == (uint16_t)direction[0] &&
            wordAt(workspace, (uint16_t)(0xbe + i * 4)) == (uint16_t)direction[1]) {
            break;
        }
    }
    int16_t k = (int16_t)(w2c_dice(r, 1, 5, (int16_t)(i - 2)) % 8);
    direction[0] = (int16_t)wordAt(workspace, (uint16_t)(0xbc + k * 4));
    direction[1] = (int16_t)wordAt(workspace, (uint16_t)(0xbe + k * 4));
}

/* 1.02 6087:1a3d (FUN_6087_1a3d): sides 0..7. targets are 8 words (-1 = side absent), counts 8 signed bytes,
   slots 8 rows of 22 plan indices (0xff = empty, read as plan -1 like the original). plans is 3c04:0xcfd,
   scenario the block behind the far pointer at ds:0x40ee. While some side with 2 or more plans has another
   present side with none, it hands that side one plan whose type byte equals type: the slot is cleared, the
   scenario word at +0x4c counts it, the plan's army word becomes the other side's target. Repeats until a
   pass moves nothing. */
void w2c_movePlansToEmptySides(const uint8_t *targets, uint8_t *counts, uint8_t *slots, int16_t type,
                               uint8_t *plans, uint8_t *scenario) {
    int16_t moved;
    do {
        moved = 0;
        for (int16_t from = 0; from < 8; from++) {
            if (wordAt(targets, (uint16_t)(from * 2)) == 0xffff || (int8_t)counts[from] < 2) {
                continue;
            }
            for (int16_t to = 0; to < 8; to++) {
                uint16_t target = wordAt(targets, (uint16_t)(to * 2));
                if (from == to || target == 0xffff || counts[to] != 0) {
                    continue;
                }
                for (int16_t s = 0; s < 0x16; s++) {
                    int16_t plan = (int8_t)slots[from * 0x16 + s];
                    if (plan == 0xff || (int8_t)plans[plan * 0x1d] != type) {
                        continue;
                    }
                    moved = 1;
                    slots[from * 0x16 + s] = 0xff;
                    setWord(scenario, 0x4c, (uint16_t)(wordAt(scenario, 0x4c) + 1));
                    setWord(plans + plan * 0x1d, 3, target);
                    counts[from]--;
                    counts[to]++;
                    break;
                }
            }
        }
    } while (moved);
}

/* 1.02 8c07:0af0 (FUN_8c07_0af0): 1 when one of the current side's armies (22-byte records from 160:0x8880,
   count at 3c04:0x181, side byte +5) is placed (x >= 0), has flag 0x1 and not 0x40, is not marked 0x200
   and lies within Manhattan distance 10000 of the point at ds:0x3250/0x3252 (distance 0 counts as 9000).
   The nearest one is only tracked, not returned. */
int16_t w2c_sideHasArmyInReachAlt(const uint8_t *armyCount, const uint8_t *currentSide, const uint8_t *armies,
                               const uint8_t *targetX, const uint8_t *targetY) {
    int16_t found = -1, best = 0x2710;
    for (int16_t n = (int16_t)wordAt(armyCount, 0); n-- > 0;) {
        const uint8_t *army = armies + (uint16_t)(n * 0x16);
        uint16_t flags = wordAt(army, 0xc);
        if (army[5] != currentSide[0] || (int16_t)wordAt(army, 0) < 0 || !(flags & 1) || (flags & 0x40)) {
            continue;
        }
        int16_t dist = (int16_t)(absWord((uint16_t)(wordAt(army, 0) - wordAt(targetX, 0))) +
                                 absWord((uint16_t)(wordAt(army, 2) - wordAt(targetY, 0))));
        if (dist == 0) {
            dist = 0x2328;
        }
        if (!(flags & 0x200) && dist < best) {
            found = n;
            best = dist;
        }
    }
    return found != -1 ? 1 : 0;
}
