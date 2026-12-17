#include "dlane2.h"
#include <string.h>

#include <stdio.h>

static int probeNames(uint8_t *path, const uint8_t *dir, const uint8_t *name,
                      int start, int end)
{
    static const char *const suffix[] = {"", ".pcx", ".8sn", ".voc", ".wav"};
    uint8_t saved[80];
    int i, found = 0;
    /* Preserve the caller's scratch buffer across nested directory lookups. */
    memcpy(saved, path, sizeof saved);
    for (i = start; i < end; ++i) {
        sprintf((char *)path, "%s%s%s", (const char *)dir, (const char *)name, suffix[i]);
        if (W2D_CALL(w2d_l2_probePath)(path)) {
            found = 1;
            break;
        }
    }
    memcpy(path, saved, sizeof saved);
    return found;
}

uint32_t w2d_resourceDirectory(int16_t group, const uint8_t *name, uint8_t *local, uint8_t *cd, const uint8_t *disc, const uint8_t *scn, const uint8_t *terrain, uint8_t *work)
{
    const uint32_t localAddress = 0x457377eaUL, cdAddress = 0x4573779aUL;
    static const int16_t fallback[] = {1, 15, 16, 17, 7, 18, 19};
    for (;;) {
        uint8_t *path = work;
        int sound = group == 14 || group == 17 || group == 19;
        int hasFallback = group >= 11 && group <= 17;
        strcpy((char *)local, "terrain\\");
        switch (group) {
        case 2: strcpy((char *)local, "army\\"); break;
        case 3: strcpy((char *)local, "city\\"); break;
        case 4: strcpy((char *)local, "shield\\"); break;
        case 6: case 11: strcpy((char *)local, "scenario\\"); break;
        case 7: strcpy((char *)local, "picts\\"); break;
        case 8: strcpy((char *)local, "data\\"); break;
        case 10: strcpy((char *)local, "udb\\"); break;
        case 12: case 13: case 14:
        case 15: case 16: case 17:
            if (!*scn) {
                group = fallback[group - 11];
                continue;
            }
            if (group < 15)
                sprintf((char *)local, "scenario\\%s\\", (const char *)scn);
            else
                sprintf((char *)local, "terrain\\%s\\", (const char *)terrain);
            break;
        case 18: strcpy((char *)local, "music\\"); break;
        case 19: strcpy((char *)local, "fx\\"); break;
        default: break;
        }
        if (disc[1]) {
            int count = sound ? 5 : 2;
            if (probeNames(path, local, name, 0, count))
                return localAddress;
            sprintf((char *)cd, "%c:\\w2deluxe\\%s", disc[0], (const char *)local);
            if (probeNames(path, cd, name, 0, count))
                return cdAddress;
        } else if (hasFallback) {
            int firstSuffix = sound ? 2 : (group == 13 || group == 16 ? 0 : 1);
            if (probeNames(path, local, name, firstSuffix, sound ? 5 : firstSuffix + 1))
                return localAddress;
        }
        if (!hasFallback)
            return localAddress;
        group = fallback[group - 11];
    }
}
