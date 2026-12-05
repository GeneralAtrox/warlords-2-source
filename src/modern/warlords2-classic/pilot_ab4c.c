#include "pilot_ab4.h"

#include "pilot_n.h"

/* The army block's segment as the checker's original sees it (Ghidra segment 2e1d, 0x1e1d once the executable is loaded). */
#define W2C_ARMY_SEGMENT 0x1e1d

static uint16_t w16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void p16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Starts the next event of the record buffer: records its kind, the army's far pointer (offset, segment 0x160),
   type, source city and target in the arrays at +0, +0x190, +0x64, +0xc8 and +0x12c, indexed by the count byte
   at +0x320 (read as a signed byte, as the original does). */
static void recordEvent(uint8_t *rec, uint8_t kind, uint16_t farOffset, uint8_t type, uint8_t source, uint8_t target)
{
    int16_t n = (int8_t)rec[0x320];

    rec[n] = kind;
    p16(rec, (uint16_t)(0x192 + n * 4), W2C_ARMY_SEGMENT);
    p16(rec, (uint16_t)(0x190 + n * 4), farOffset);
    rec[0x64 + n] = type;
    rec[0xc8 + n] = source;
    rec[0x12c + n] = target;
}

/* The army reaches its destination tile: event kind 0 (an arrival), the army moves to (x, y), its vector bit field
   keeps only bit 0, its orders lose the low nibble and its arrival state is cleared to 0xff. */
static void armyArrives(uint8_t *rec, uint8_t *a, int16_t index, int16_t x, int16_t y)
{
    recordEvent(rec, 0, (uint16_t)(index * 0x16 + 0x8880), a[4], a[9], (uint8_t)((a[0xf] >> 1) & 0x7f));
    p16(a, 0, (uint16_t)x);
    p16(a, 2, (uint16_t)y);
    a[0xf] &= 1;
    a[0xe] &= 0xf0;
    a[0x10] = 0xff;
    rec[0x320]++;
}

/* The army waits for a new try: its vector is aimed at its home city (bits 1..7) and its arrival state is 0x65. */
static void armyWaits(uint8_t *a)
{
    a[0xf] = (uint8_t)((a[0xf] & 1) | ((a[9] & 0x7f) << 1));
    a[0x10] = 0x65;
}

/* 6f8c:0000 (FUN_6f8c_0000, the side's production step): opens the record buffer (handle ds:0xe4c, far pointer
   ds:0x4464), stops vectors to a missing standard, clears its event count (+0x320) and then, for each army of the
   current side from the last to the first, advances transfers in flight: an army at (-1,-1) or (-2,-1) with
   arrival state 0x65 moves to 0x66; one at (-1,-1) and 0x66 lands on a free tile of its target city (vector bits
   1..7) when the city has room and the army can arrive (an arrival event), otherwise returns to its home city or,
   when that is the target, is released; one at (-2,-1) and 0x66 does the same on the planted standard's tile. Then
   each city of the side producing (countdown +0x2d above 0 and down to 0 this turn) with gold left makes its army
   (event kind 1 when vectoring, 2 when not) through cityProduceArmy. Returns the event count.
   cities is the block at 3c04:0x157b, sides 3c04:0x185, armies 2e1d:0x8880, terrain 2e1d:0, deltas ds:0xe54. */
int16_t w2c_doSideProductionBlock(W2cRandom *r, uint8_t **recHandle, uint8_t **recPointer, const uint8_t *side,
                                  const uint8_t *armyCount, uint8_t *armies, uint8_t *cities, const uint8_t *sides,
                                  const uint8_t *deltas, const uint8_t *terrain)
{
    int16_t di, x = 0, y = 0, i, n;
    uint8_t *rec;

    w2c_openRecordBuffer(recHandle, recPointer);
    W2C_CALL(w2c_stopMissingStandardVectorsBlocksab4)();
    rec = *recPointer;
    rec[0x320] = 0;
    for (di = (int16_t)w16(armyCount, 0); di != 0;) {
        uint8_t *a;
        int16_t ax, ay;
        di--;
        a = armies + (uint16_t)(di * 0x16);
        if ((int8_t)a[5] != (int16_t)w16(side, 0))
            continue;
        ax = (int16_t)w16(a, 0);
        ay = (int16_t)w16(a, 2);
        if (ay == -1 && (ax == -1 || ax == -2) && a[0x10] == 0x65) {
            a[0x10] = 0x66;
        } else if (ax == -1 && ay == -1 && a[0x10] == 0x66) {
            int16_t target = (a[0xf] >> 1) & 0x7f;
            if (w2c_cityFreeTileBlock(r, target, 0, &x, &y, cities + 2, deltas, terrain) != 0 &&
                W2C_CALL(w2c_armyCanArriveBlocksab4)((int8_t)a[4], x, y) != 0) {
                armyArrives(*recPointer, a, di, x, y);
            } else if ((int8_t)a[9] == target) {
                W2C_CALL(w2c_releaseArmyBlocksab4)(a);
            } else {
                armyWaits(a);
            }
        } else if (ax == -2 && ay == -1 && a[0x10] == 0x66) {
            int16_t planted, count = 0, ex = 0, ey = 0;
            planted = W2C_CALL(w2c_standardPlantedAtBlocksab4)((int16_t)w16(side, 0), &ex, &ey);
            W2C_CALL(w2c_armiesAtTileBlocksab4)(ex, ey, &count);
            if (planted != 0 && count < 8 && W2C_CALL(w2c_armyCanArriveBlocksab4)((int8_t)a[4], ex, ey) != 0) {
                armyArrives(*recPointer, a, di, ex, ey);
            } else {
                p16(a, 0, 0xffff);
                armyWaits(a);
            }
        }
    }
    for (i = 0; i < (int16_t)w16(cities, 0); i++) {
        uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        int16_t found, target;
        uint32_t far;
        if ((int8_t)c[0x15] != (int16_t)w16(side, 0) || (int8_t)c[0x2d] <= 0)
            continue;
        c[0x2d]--;
        if ((int8_t)c[0x2d] > 0)
            continue;
        c[0x2d] = 0;
        if ((int16_t)w16(sides, (uint16_t)((int16_t)w16(side, 0) * 0x14)) <= 0)
            continue;
        found = w2c_cityFreeTileBlock(r, i, 0, &x, &y, cities + 2, deltas, terrain);
        if (found == 0 && w16(c, 0x31) == 0)
            continue;
        rec = *recPointer;
        n = (int8_t)rec[0x320];
        if (w16(c, 0x31) != 0) {
            target = W2C_CALL(w2c_cityAtBlocksab4)((int16_t)w16(c, 0x33), (int16_t)w16(c, 0x35));
            rec = *recPointer;
            rec[(int8_t)rec[0x320]] = 1;
            if (target < 0)
                target = (int16_t)(w16(side, 0) + 0x64);
        } else {
            target = -1;
            rec[n] = 2;
        }
        far = W2C_CALL(w2c_cityProduceArmyBlocksab4)(i, x, y, target);
        rec = *recPointer;
        n = (int8_t)rec[0x320];
        p16(rec, (uint16_t)(0x192 + n * 4), (uint16_t)(far >> 16));
        p16(rec, (uint16_t)(0x190 + n * 4), (uint16_t)far);
        rec[0x64 + n] = far != 0 ? armies[(uint16_t)((uint16_t)far - 0x8880) + 4] : 0;
        rec[0xc8 + n] = (uint8_t)i;
        rec[0x12c + n] = (uint8_t)target;
        rec[0x320]++;
    }
    n = (int8_t)(*recPointer)[0x320];
    w2c_releaseRecordBuffer();
    return n;
}
