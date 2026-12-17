#include "dlane10_setup.h"

void w2d_chooseArmySet(uint32_t target, uint32_t *selection, int16_t *fd)
{
    *selection = target;
    *fd = W2D_CALL(w2d_l10_openArmy)();
    if (*fd >= 0) {
        W2D_CALL(w2d_l10_choose)(0x448e0020, 0x448e0025, L10_DS(0x24b6));
        W2D_CALL(w2d_l10_closeFile)(*fd);
    }
}

uint8_t w2d_listArmySet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection)
{
    uint8_t found = W2D_CALL(w2d_l10_nextArmy)(*fd, record);
    if (found) {
        W2D_CALL(w2d_l10_copyName)(label, record + 10);
        *selected = W2D_CALL(w2d_l10_compareNames)(record, selection) == 0;
    }
    return found;
}

void w2d_selectArmySet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection)
{
    if (row >= 0) {
        W2D_CALL(w2d_l10_readArmy)((int16_t)(row + 1), record);
        W2D_CALL(w2d_l10_copyName)(name, record);
        W2D_CALL(w2d_l10_copyName)(selection, name);
        W2D_CALL(w2d_l10_notify)();
    }
}

void w2d_chooseCitySet(uint32_t target, uint32_t *selection, int16_t *fd)
{
    *selection = target;
    *fd = W2D_CALL(w2d_l10_openCity)();
    if (*fd >= 0) {
        W2D_CALL(w2d_l10_choose)(0x448e002a, 0x448e002f, L10_DS(0x24c3));
        W2D_CALL(w2d_l10_closeFile)(*fd);
    }
}

uint8_t w2d_listCitySet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection)
{
    uint8_t found = W2D_CALL(w2d_l10_nextCity)(*fd, record);
    if (found) {
        W2D_CALL(w2d_l10_copyName)(label, record + 10);
        *selected = W2D_CALL(w2d_l10_compareNames)(record, selection) == 0;
    }
    return found;
}

void w2d_selectCitySet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection)
{
    if (row >= 0) {
        W2D_CALL(w2d_l10_readCity)((int16_t)(row + 1), record);
        W2D_CALL(w2d_l10_copyName)(name, record);
        W2D_CALL(w2d_l10_copyName)(selection, name);
        W2D_CALL(w2d_l10_notify)();
    }
}

void w2d_chooseShieldSet(uint32_t target, uint32_t *selection, int16_t *fd)
{
    *selection = target;
    *fd = W2D_CALL(w2d_l10_openShield)();
    if (*fd >= 0) {
        W2D_CALL(w2d_l10_choose)(0x448e0034, 0x448e0039, L10_DS(0x24d0));
        W2D_CALL(w2d_l10_closeFile)(*fd);
    }
}

uint8_t w2d_listShieldSet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection)
{
    uint8_t found = W2D_CALL(w2d_l10_nextShield)(*fd, record);
    if (found) {
        W2D_CALL(w2d_l10_copyName)(label, record + 10);
        *selected = W2D_CALL(w2d_l10_compareNames)(record, selection) == 0;
    }
    return found;
}

void w2d_selectShieldSet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection)
{
    if (row >= 0) {
        W2D_CALL(w2d_l10_readShield)((int16_t)(row + 1), record);
        W2D_CALL(w2d_l10_copyName)(name, record);
        W2D_CALL(w2d_l10_copyName)(selection, name);
        W2D_CALL(w2d_l10_notify)();
    }
}

void w2d_chooseTerrainSet(uint32_t target, uint32_t *selection, int16_t *fd)
{
    *selection = target;
    *fd = W2D_CALL(w2d_l10_openTerrain)();
    if (*fd >= 0) {
        W2D_CALL(w2d_l10_choose)(0x448e0043, 0x448e003e, L10_DS(0x24df));
        W2D_CALL(w2d_l10_closeFile)(*fd);
    }
}

uint8_t w2d_listTerrainSet(uint8_t *label, uint8_t *selected, uint8_t *record,
                       int16_t *fd, uint8_t *selection)
{
    uint8_t found = W2D_CALL(w2d_l10_nextTerrain)(*fd, record);
    if (found) {
        W2D_CALL(w2d_l10_copyName)(label, record + 10);
        *selected = W2D_CALL(w2d_l10_compareNames)(record, selection) == 0;
    }
    return found;
}

void w2d_selectTerrainSet(int16_t row, uint8_t *record, uint8_t *name, uint8_t *selection)
{
    if (row >= 0) {
        W2D_CALL(w2d_l10_readTerrain)((int16_t)(row + 1), record);
        W2D_CALL(w2d_l10_copyName)(name, record);
        W2D_CALL(w2d_l10_copyName)(selection, name);
        W2D_CALL(w2d_l10_notify)();
    }
}
