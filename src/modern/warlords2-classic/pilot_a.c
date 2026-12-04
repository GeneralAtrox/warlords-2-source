#include "pilot_a.h"
#include <string.h>

static int16_t wordAt(const uint8_t *block, uint16_t byteOffset) {
    uint16_t v = (uint16_t)(block[byteOffset] | (block[byteOffset + 1] << 8));
    return (int16_t)v;
}

/* 1.02 4c49:0fed (FUN_4c49_0fed): Chebyshev distance, the larger of |x1-x2| and |y1-y2| in 16-bit arithmetic. */
int16_t w2c_chebyshevDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    int16_t dx = (int16_t)(x1 - x2), dy = (int16_t)(y1 - y2);
    int16_t mx = (int16_t)(dx >> 15), my = (int16_t)(dy >> 15);
    int16_t ax = (int16_t)((dx ^ mx) - mx), ay = (int16_t)((dy ^ my) - my);
    return ay < ax ? ax : ay;
}

/* 1.02 623c:0d88 (FUN_623c_0d88): adds one to each cell that is still below its limit. */
void w2c_stepCellsTowardLimits(int16_t limitX, int16_t limitY, int16_t *x, int16_t *y) {
    if (*x < limitX) {
        *x = (int16_t)(*x + 1);
    }
    if (*y < limitY) {
        *y = (int16_t)(*y + 1);
    }
}

/* 1.02 5db9:09ab (is_computer_turn): 1 when the current side is computer-controlled (type word 1) or the flag is set.
   currentSide is 3c04:0x110, sideTypes 3c04:0xd0 (8 words), humanOverride DGROUP ds:0x836. */
int16_t w2c_isComputerTurn(const uint8_t *currentSide, const uint8_t *sideTypes, const uint8_t *humanOverride) {
    uint16_t side = (uint16_t)wordAt(currentSide, 0);
    if (wordAt(sideTypes, (uint16_t)(side * 2)) == 1 || wordAt(humanOverride, 0) != 0) {
        return 1;
    }
    return 0;
}

/* 1.02 1550:002e (FUN_1550_002e): copies count 5-byte records, skipping each stride bytes after every record. */
void w2c_copyFiveByteRecords(const uint8_t *src, uint8_t *dst, int16_t count, int16_t unused,
                             int16_t srcStride, int16_t dstStride) {
    uint16_t left = (uint16_t)count;
    (void)unused;
    do {
        memcpy(dst, src, 5);
        src += 5 + srcStride;
        dst += 5 + dstStride;
        left = (uint16_t)(left - 1);
    } while (left != 0);
}

/* 1.02 1b62:064c (FUN_1b62_064c): 1 if an army on (x,y) has the given type (100 = any type except 5, 8, 9).
   armyCount is 3c04:0x181; armies is the 22-byte records at 2e1d:0x8880, searched from the last one down. */
int16_t w2c_armyOfTypeAtTile(const uint8_t *armyCount, const uint8_t *armies, int16_t x, int16_t y, int16_t type) {
    uint16_t n = (uint16_t)wordAt(armyCount, 0);
    while (n != 0) {
        const uint8_t *a;
        n--;
        a = armies + (uint16_t)(n * 0x16);
        if (wordAt(a, 0) != x || wordAt(a, 2) != y) {
            continue;
        }
        if (type == 100) {
            if (a[4] != 5 && a[4] != 8 && a[4] != 9) {
                return 1;
            }
        } else if (a[4] == (uint8_t)type) {
            return 1;
        }
    }
    return 0;
}

/* 1.02 5132:006b (FUN_5132_006b): rolls dice(3,50,20) into the first word of each of the 8 side records
   (sides is 3c04:0x185, 0x14 bytes apart). */
void w2c_rollSideStartValues(W2cRandom *r, uint8_t *sides) {
    int16_t i;
    for (i = 0; i < 8; i++) {
        int16_t v = w2c_dice(r, 3, 0x32, 0x14);
        sides[i * 0x14] = (uint8_t)v;
        sides[i * 0x14 + 1] = (uint8_t)((uint16_t)v >> 8);
    }
}

/* 1.02 1a8b:0b9a (FUN_1a8b_0b9a): fills out[0..8] with the terrain type of the 9 neighbours of (x,y)
   (255 off the map, 0 where the flag byte has bits 0x1f set). deltas is ds:0x2b26: y words from +2, x words from +0x14.
   terrainTable is 3c04:0x710, flags the 112x156 flag map, terrain the 156x224 terrain map. Always returns 1. */
int16_t w2c_neighbourTerrain(int16_t x, int16_t y, int16_t *out, const uint8_t *deltas,
                             const uint8_t *terrainTable, const uint8_t *flags, const uint8_t *terrain) {
    int16_t k;
    for (k = 8; k >= 0; k--) {
        int16_t nx, ny;
        out[k] = 0xff;
        nx = (int16_t)(x + wordAt(deltas, (uint16_t)(0x14 + 2 * k)));
        ny = (int16_t)(y + wordAt(deltas, (uint16_t)(2 + 2 * k)));
        if (nx < 0 || nx >= 0x70 || ny < 0 || ny >= 0x9c) {
            continue;
        }
        if ((flags[ny * 0x70 + nx] & 0x1f) == 0) {
            out[k] = (int8_t)terrainTable[terrain[ny * 0xe0 + nx * 2]];
        } else {
            out[k] = 0;
        }
    }
    return 1;
}

/* 1.02 57ea:1c9d (FUN_57ea_1c9d): when *state is 0 and the army's flag word lacks 0x1000, scans the 3x3 tiles around
   (x,y) and, for the last one in x-then-y order with flag bit 0x20 set, sets *state = 2 and outputs (x,y).
   armies is the 22-byte records at 2e1d:0x8880 (flag word at +0xc); flags is the 112x156 map flag bytes. */
void w2c_findFlaggedNeighbour(int16_t army, int16_t x, int16_t y, int16_t *state, int16_t *outX, int16_t *outY,
                              const uint8_t *armies, const uint8_t *flags) {
    int16_t tx, ty;
    if (*state != 0 || (wordAt(armies, (uint16_t)(army * 0x16 + 0xc)) & 0x1000) != 0) {
        return;
    }
    for (tx = (int16_t)(x - 1); tx <= (int16_t)(x + 1); tx++) {
        for (ty = (int16_t)(y - 1); ty <= (int16_t)(y + 1); ty++) {
            if (tx >= 0 && ty >= 0 && tx < 0x70 && ty < 0x9c && ((flags[ty * 0x70 + tx] >> 5) & 1) != 0) {
                *state = 2;
                *outX = x;
                *outY = y;
            }
        }
    }
}
