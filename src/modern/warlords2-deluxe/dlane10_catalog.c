#include "dlane10_setup.h"

/* DOS chooses the combined index only while the CD is mounted. */
static int16_t open_catalog(uint8_t *path, uint8_t mounted, uint16_t format, uint16_t suffix)
{
    W2D_CALL(w2d_l10_formatPath)(path, L10_DS(format), L10_DS(mounted ? suffix : suffix + 4));
    return W2D_CALL(w2d_l10_openFile)(path, 0x8001);
}

/* Set selection passes a count. Scenario selection passes a zero-based index. */
static uint8_t read_catalog(int16_t fd, int32_t count, uint8_t *record, int16_t size)
{
    uint8_t ok = 1;
    for (int i = 0; i < count; ++i) {
        if (!W2D_CALL(w2d_l10_readFile)(fd, record, size)) {
            ok = 0;
            break;
        }
    }
    W2D_CALL(w2d_l10_closeFile)(fd);
    return ok;
}

int16_t w2d_openArmyIndex(const uint8_t *mounted, uint8_t *path)
{
    return open_catalog(path, *mounted, 0x153f, 0x154f);
}

uint8_t w2d_readArmyIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path)
{
    int16_t fd = open_catalog(path, *mounted, 0x1527, 0x1537);
    if (fd == -1) return 0;
    return read_catalog(fd, index, record, 30);
}

int16_t w2d_nextArmyIndex(int16_t fd, uint8_t *record)
{
    return W2D_CALL(w2d_l10_readFile)(fd, record, 30) != 0;
}

int16_t w2d_openCityIndex(const uint8_t *mounted, uint8_t *path)
{
    return open_catalog(path, *mounted, 0x1635, 0x1645);
}

uint8_t w2d_readCityIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path)
{
    int16_t fd = open_catalog(path, *mounted, 0x161d, 0x162d);
    if (fd == -1) return 0;
    return read_catalog(fd, index, record, 30);
}

int16_t w2d_nextCityIndex(int16_t fd, uint8_t *record)
{
    return W2D_CALL(w2d_l10_readFile)(fd, record, 30) != 0;
}

int16_t w2d_openShieldIndex(const uint8_t *mounted, uint8_t *path)
{
    return open_catalog(path, *mounted, 0x1931, 0x1941);
}

uint8_t w2d_readShieldIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path)
{
    int16_t fd = open_catalog(path, *mounted, 0x1919, 0x1929);
    if (fd == -1) return 0;
    return read_catalog(fd, index, record, 30);
}

int16_t w2d_nextShieldIndex(int16_t fd, uint8_t *record)
{
    return W2D_CALL(w2d_l10_readFile)(fd, record, 30) != 0;
}

int16_t w2d_openTerrainIndex(const uint8_t *mounted, uint8_t *path)
{
    return open_catalog(path, *mounted, 0x1a40, 0x1a50);
}

uint8_t w2d_readTerrainIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path)
{
    int16_t fd = open_catalog(path, *mounted, 0x19ff, 0x1a0f);
    if (fd == -1) return 0;
    return read_catalog(fd, index, record, 30);
}

int16_t w2d_nextTerrainIndex(int16_t fd, uint8_t *record)
{
    return W2D_CALL(w2d_l10_readFile)(fd, record, 30) != 0;
}

int16_t w2d_openScenarioIndex(const uint8_t *mounted, uint8_t *path)
{
    return open_catalog(path, *mounted, 0x186a, 0x187b);
}

uint8_t w2d_readScenarioIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path)
{
    int16_t fd = open_catalog(path, *mounted, 0x1851, 0x1862);
    if (fd < 0) return 0;
    return read_catalog(fd, index + 1, record, 84);
}

int16_t w2d_nextScenarioIndex(int16_t fd, uint8_t *record)
{
    return W2D_CALL(w2d_l10_readFile)(fd, record, 84) != 0;
}

uint8_t w2d_readStartupIndex(int16_t index, uint8_t *record, const uint8_t *mounted, uint8_t *path)
{
    int16_t fd = open_catalog(path, *mounted, 0x2c56, 0x2c67);
    if (fd < 0) return 0;
    return read_catalog(fd, index + 1, record, 84);
}
