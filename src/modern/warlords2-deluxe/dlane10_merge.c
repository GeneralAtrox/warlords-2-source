#include "dlane10_setup.h"

/* The records from the installed catalog win ties. Both streams advance
 * on an equal key. Set keys skip the ten-byte directory field. */
static void merge_rows(int16_t cd, int16_t local, int16_t out,
                       uint8_t *left, uint8_t *right, int16_t stride)
{
    int key = stride == 84 ? 0 : 10;
    int a = W2D_CALL(w2d_l10_readFile)(cd, left, stride);
    int b = W2D_CALL(w2d_l10_readFile)(local, right, stride);
    while (a || b) {
        int order = !a ? 1 : !b ? -1 : W2D_CALL(w2d_l10_compareNames)(left + key, right + key);
        W2D_CALL(w2d_l10_writeFile)(out, order < 0 ? left : right, stride);
        if (order <= 0 && a) a = W2D_CALL(w2d_l10_readFile)(cd, left, stride);
        if (order >= 0 && b) b = W2D_CALL(w2d_l10_readFile)(local, right, stride);
    }
}

static void merge_catalog(uint32_t *cdTime, uint32_t *localTime, int8_t drive, uint8_t mounted,
                          uint8_t *path, uint32_t *stamps, uint8_t *rows,
                          uint16_t format, uint16_t stride, uint16_t pathSize)
{
    int16_t cd, local, out;
    int current = 0;
    if (!mounted) goto fallback;
    W2D_CALL(w2d_l10_formatDrive)(path, L10_DS(format), drive);
    if (W2D_CALL(w2d_l10_exists)(path)) {
        cd = W2D_CALL(w2d_l10_openFile)(path, 0x8001);
        if (cd >= 0) {
            local = W2D_CALL(w2d_l10_openNamed)(L10_DS(format + pathSize + 13), 0x8001);
            if (local >= 0) {
                if (!W2D_CALL(w2d_l10_fileTime)(cd, stamps + 1) && !W2D_CALL(w2d_l10_fileTime)(local, stamps)) {
                    current = *cdTime == stamps[1] && *localTime == stamps[0];
                    *cdTime = stamps[1];
                    *localTime = stamps[0];
                }
                if (!W2D_CALL(w2d_l10_namedExists)(L10_DS(format + pathSize * 2 + 13))) current = 0;
                if (current) {
                    W2D_CALL(w2d_l10_closeFile)(cd);
                    W2D_CALL(w2d_l10_closeFile)(local);
                    return;
                }
                W2D_CALL(w2d_l10_deleteFile)(L10_DS(format + pathSize * 3 + 13));
                out = W2D_CALL(w2d_l10_openNamed)(L10_DS(format + pathSize * 4 + 13), 0x8302);
                if (out >= 0) {
                    merge_rows(cd, local, out, rows + stride, rows, stride);
                    W2D_CALL(w2d_l10_closeFile)(cd);
                    W2D_CALL(w2d_l10_closeFile)(local);
                    W2D_CALL(w2d_l10_closeFile)(out);
                    return;
                }
                W2D_CALL(w2d_l10_closeFile)(cd);
                cd = local;
            }
            W2D_CALL(w2d_l10_closeFile)(cd);
        }
    }
fallback:
    W2D_CALL(w2d_l10_deleteFile)(L10_DS(format + pathSize * 5 + 13));
    W2D_CALL(w2d_l10_copyFile)(L10_DS(format + pathSize * 6 + 13), L10_DS(format + pathSize * 7 + 13));
}

void w2d_mergeArmyIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows)
{
    if (media[1])
        merge_catalog(cdTime, localTime, media[0], media[1], path, stamps, rows, 0x1492, 30, 17);
}

void w2d_mergeCityIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows)
{
    if (media[1])
        merge_catalog(cdTime, localTime, media[0], media[1], path, stamps, rows, 0x1588, 30, 17);
}

void w2d_mergeShieldIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows)
{
    if (media[1])
        merge_catalog(cdTime, localTime, media[0], media[1], path, stamps, rows, 0x1884, 30, 17);
}

void w2d_mergeTerrainIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows)
{
    if (media[1])
        merge_catalog(cdTime, localTime, media[0], media[1], path, stamps, rows, 0x196a, 30, 17);
}

void w2d_mergeScenarioIndex(uint32_t *cdTime, uint32_t *localTime, const int8_t *media,
                         uint8_t *path, uint32_t *stamps, uint8_t *rows)
{
    merge_catalog(cdTime, localTime, media[0], media[1], path, stamps, rows, 0x1760, 84, 18);
}
