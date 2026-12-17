#include "dlane21_api.h"
#include "block_hooks.h"
#include "dlane21_calls.h"
#include <string.h>

/* DOS records use little-endian, often unaligned fields. */
#define W(p, off) (*(uint16_t *)(void *)(&(p)[off]))
#define S(p, off) ((int16_t)W(p, off))
#define D(p, off) (*(uint32_t *)(void *)(&(p)[off]))
#define LO(x) ((uint16_t)(x))
#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#include "dlane7_api.h"

/* 7ee9:1044  Probe increasing ordinals starting at zero until the first failed read. */
uint16_t w2d_countSaveNames(uint8_t mode, uint16_t *calls)
{
    uint16_t index = 0;
    while (w2d_l21_probeName(calls, 1, index, 0xfdf2, 0xb200, mode))
        ++index;
    return index;
}

/* 7ee9:1075  Clear requested outputs, read ten 19-byte names and optionally ten 49-byte descriptions. */
void w2d_readTerrainInfo(int16_t index, uint8_t *name, uint8_t *description, int16_t details, uint16_t *calls)
{
    *name = 0;
    if (details)
        *description = 0;
    w2d_l21_formatIndex(calls, 1, 0x1472, 0x4573, 0x22a4, 0x4573);
    uint16_t file = w2d_l21_openResource(calls, 2, 1, 0x999e, 0x4573, 0x8001);
    if ((int16_t)file < 0)
        return;
    for (int pass = 0; pass <= details; ++pass) {
        for (int j = 0; j < 10; ++j) {
            int match = index + 1 == j;
            w2d_l21_readTerrainText(calls, 3, file, match ? 16 : 0x99ee, match ? (pass ? 0xc504 : 0xc500) : 0x4573, pass ? 49 : 19);
        }
    }
    w2d_l21_closeIndex(calls, 4, file);
}

/* 7ee9:1126  Default true when missing. Only an ASCII zero disables the flag. */
int16_t w2d_terrainFlag(uint16_t *calls)
{
    w2d_l21_formatIndex(calls, 1, 0x1482, 0x4573, 0x22a4, 0x4573);
    uint16_t file = w2d_l21_openResource(calls, 2, 1, 0x999e, 0x4573, 0x8001);
    if ((int16_t)file < 0)
        return 1;
    w2d_l21_readFlag(calls, 3, file);
    w2d_l21_closeIndex(calls, 4, file);
    return calls[60] != '0';
}
