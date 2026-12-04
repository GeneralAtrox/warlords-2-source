#include "pilot_g.h"
#include "pilot_b.h"
#include <string.h>

static int16_t wordAt(const uint8_t *block, uint16_t byteOffset) {
    return (int16_t)(uint16_t)(block[byteOffset] | (block[byteOffset + 1] << 8));
}

/* 1.02 4bed:04ae (FUN_4bed_04ae): moves a map point at random. Each coordinate gains dice(1,3,-2) *
   dice(1,faces,0) (16-bit product), x first. With snapToEdge set and dice(1,100,0) below 30, the coordinate
   closest to a map edge (x to 0 or 0x6f, y to 0 or 0x9b; every tie is applied, using the values before the
   snaps) is put on that edge. The point is then clamped by w2c_clampMapPoint. */
void w2c_wanderMapPoint(W2cRandom *r, int16_t *x, int16_t *y, int16_t faces, int16_t snapToEdge) {
    int16_t first = w2c_dice(r, 1, 3, -2);
    int16_t second = w2c_dice(r, 1, faces, 0);
    *x = (int16_t)(*x + (int16_t)(first * second));
    first = w2c_dice(r, 1, 3, -2);
    second = w2c_dice(r, 1, faces, 0);
    *y = (int16_t)(*y + (int16_t)(first * second));
    if (w2c_dice(r, 1, 100, 0) < 30 && snapToEdge != 0) {
        int16_t left = *x, top = *y;
        int16_t right = (int16_t)(0x6f - *x), bottom = (int16_t)(0x9b - *y);
        if (left <= top && left <= right && left <= bottom) {
            *x = 0;
        }
        if (top <= left && top <= right && top <= bottom) {
            *y = 0;
        }
        if (right <= top && right <= left && right <= bottom) {
            *x = 0x6f;
        }
        if (bottom <= top && bottom <= left && bottom <= right) {
            *y = 0x9b;
        }
    }
    w2c_clampMapPoint(x, y);
}

/* 1.02 4bed:036b (FUN_4bed_036b): for every cell of the 0x70 by 0x9c map, sets the workspace tile byte at
   +0x6120 + y*0x70 + x to 2 and keeps only the top three bits of the flag byte at y*0x70 + x (flag &= 0xe0) in
   the array at segment 0x158 in the code. */
void w2c_resetMapWorkspaceTiles(uint8_t *workspace, uint8_t *flags) {
    int16_t x, y;
    for (x = 0; x < 0x70; x++) {
        for (y = 0; y < 0x9c; y++) {
            workspace[(uint16_t)(y * 0x70 + x + 0x6120)] = 2;
            flags[(uint16_t)(y * 0x70 + x)] &= 0xe0;
        }
    }
}

static uint8_t workspaceTile(const uint8_t *workspace, uint16_t rowStart, int16_t x, int16_t delta) {
    return workspace[(uint16_t)(rowStart + x + delta)];
}

/* 1.02 4c49:10bd (FUN_4c49_10bd): 1 when (x,y) is a shore cell of the random-map workspace tiles (+0x6120 +
   y*0x70 + x): never for tiles 1 and 3; an edge cell (x 0 or 0x6f, y 0 or 0x9b) holding 0 always; otherwise when
   a tile left, right, above or below holds 2. Offsets are 16-bit as in the original. */
int16_t w2c_mapWorkspaceShoreTile(int16_t x, int16_t y, const uint8_t *workspace) {
    uint16_t row = (uint16_t)(y * 0x70);
    uint8_t tile = workspaceTile(workspace, row, x, 0x6120);
    if (tile == 3 || tile == 1) {
        return 0;
    }
    if ((x == 0 || y == 0 || x == 0x6f || y == 0x9b) && tile == 0) {
        return 1;
    }
    if (workspaceTile(workspace, row, x, 0x6121) == 2 || workspaceTile(workspace, row, x, 0x611f) == 2 ||
        workspaceTile(workspace, (uint16_t)((y + 1) * 0x70), x, 0x6120) == 2 ||
        workspaceTile(workspace, (uint16_t)((y - 1) * 0x70), x, 0x6120) == 2) {
        return 1;
    }
    return 0;
}

static void appendWorkspaceName(W2cRandom *r, const uint8_t *workspace, uint16_t table, int16_t faces,
                                int16_t adjustment, char *name, int append) {
    int16_t pick = w2c_dice(r, 1, faces, adjustment);
    const char *src = (const char *)workspace + (uint16_t)(table + pick * 10);
    if (append) {
        strcat(name, src);
    } else {
        strcpy(name, src);
    }
}

/* 1.02 513d:1468 (FUN_513d_1468): builds a random name for a city from 10-byte strings in the random-map
   workspace and stores it at record byte +4 of the city (65-byte records; cities is 3c04:0x157d). The
   original also copies the string at ds:0x381 first, but it is overwritten before use. The name is
   table 0xa86 (dice 1..20), then table 0xb4e when the first roll dice(1,10,0) is below 7, then one more table:
   when dice(1,10,0) is below 7 and a nonzero option word picks it (options 0x2de: 0xda6, 0x2d8: 0xcde, 0x2d6:
   0xd42, 0x2dc: 0xe0a, each dice 1..10), or else dice(1,10,0) below 5 picks 0xe6e (dice 1..10); otherwise 0xc16
   (dice 1..20). options is the 5 words at ds:0x2d6. */
void w2c_nameWorkspaceCity(W2cRandom *r, const uint8_t *workspace, const uint8_t *options, uint8_t *cities,
                           int16_t city) {
    char name[0x16];
    int twoParts = w2c_dice(r, 1, 10, 0) < 7;
    uint16_t table = 0xc16;
    int16_t faces = 20;
    appendWorkspaceName(r, workspace, 0xa86, 20, -1, name, 0);
    if (twoParts) {
        appendWorkspaceName(r, workspace, 0xb4e, 20, -1, name, 1);
    }
    if (w2c_dice(r, 1, 10, 0) < 7) {
        if (wordAt(options, 8) != 0) {
            table = 0xda6, faces = 10;
        } else if (wordAt(options, 2) != 0) {
            table = 0xcde, faces = 10;
        } else if (wordAt(options, 0) != 0) {
            table = 0xd42, faces = 10;
        } else if (wordAt(options, 6) != 0) {
            table = 0xe0a, faces = 10;
        } else if (w2c_dice(r, 1, 10, 0) < 5) {
            table = 0xe6e, faces = 10;
        }
    }
    appendWorkspaceName(r, workspace, table, faces, -1, name, 1);
    strcpy((char *)cities + 4 + (uint16_t)(city * 0x41), name);
}
