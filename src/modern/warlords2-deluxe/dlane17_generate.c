#include "dlane17.h"
#include "dlane16_terrain.h"

uint8_t w2d_rmGenerateMap(int16_t water, int16_t hills, int16_t cities,
    int16_t forest, int16_t method, int16_t option, uint8_t *active,
    uint8_t **handle, int16_t *setting, const uint8_t *frame)
{
    uint32_t address;
    uint8_t *ws;
    int16_t file;
    *setting = option;
    W2D_CALL(w2d_l17_prepare)();
    *handle = ws = w2c_blockAlloc(0xc000);
    memcpy(&address, frame, sizeof address);
    memcpy(active, frame, sizeof address);
    if (!address) {
        W2D_CALL(w2d_l17_mapMessage)(0x45732790, 0x457327ab);
        return 0;
    }
    file = W2D_CALL(w2d_l17_openData)(8, 0x457327c5, -32767);
    if (file < 0) {
        W2D_CALL(w2d_l17_mapMessage)(0x457327d0, 0x457327ea);
        return 0;
    }
    W2D_CALL(w2d_l17_readData)(file, address, 0xa560);
    W2D_CALL(w2d_l17_closeData)(file);
    rmPutWord(ws + 0x2a, cities);
    rmPutWord(ws + RM_FOREST_SHARE, method ? forest : forest / 2);
    rmPutWord(ws + RM_HILLS, method ? hills : hills / 4);
    rmPutWord(ws + RM_MOUNTAINS, method ? hills : hills / 4);
    rmPutWord(ws + 0x38, method ? water : water / 2);
    rmPutWord(ws + 0x3a, method ? water : water / 2);
    W2D_CALL(w2d_l17_buildMap)(method);
    w2c_blockFree(*handle);
    memset(active, 0, sizeof address);
    return 1;
}

void w2d_rmCreateRandomMap(int16_t method)
{
    W2D_CALL(w2d_l17_progress)(0);
    W2D_CALL(w2d_l17_initMap)();
    W2D_CALL(w2d_l17_clearTerrain)();
    if (W2D_CALL(w2d_l17_useGeomorphs)()) {
        W2D_CALL(w2d_l17_geomorphs)(method);
    } else {
        W2D_CALL(w2d_l17_coasts)(method);
        W2D_CALL(w2d_l17_progress)(10);
        W2D_CALL(w2d_l17_mountains)();
        W2D_CALL(w2d_l17_progress)(20);
        W2D_CALL(w2d_l17_valleys)();
        W2D_CALL(w2d_l17_progress)(30);
        W2D_CALL(w2d_l17_rivers)();
        W2D_CALL(w2d_l17_progress)(40);
        W2D_CALL(w2d_l17_forests)();
        W2D_CALL(w2d_l17_progress)(50);
        W2D_CALL(w2d_l17_marshes)();
    }
    W2D_CALL(w2d_l17_progress)(60);
    W2D_CALL(w2d_l17_cities)();
    W2D_CALL(w2d_l17_progress)(70);
    W2D_CALL(w2d_l17_structures)();
    W2D_CALL(w2d_l17_progress)(80);
    W2D_CALL(w2d_l17_moveCost)();
    W2D_CALL(w2d_l17_roads)();
    W2D_CALL(w2d_l17_progress)(90);
    W2D_CALL(w2d_l17_finishMap)();
    W2D_CALL(w2d_l17_progress)(100);
}

void w2d_rmDrawProgress(int16_t percent)
{
    uint8_t label[10];
    int16_t width = (int16_t)(((percent + 9) / 10) * 19 + 2);
    W2D_CALL(w2d_l17_blit)(189, 0, 0, width, 21, 60, 203);
    W2D_CALL(w2d_l17_formatPercent)(label, 0x45732808, percent);
    W2D_CALL(w2d_l17_progressText)(5, label);
    W2D_CALL(w2d_l17_refresh)();
}

void w2d_rmProgress(int16_t percent, const int16_t *handle)
{
    W2D_CALL(w2d_l17_drawProgress)(percent);
    W2D_CALL(w2d_l17_lockFrame)(*handle);
}

void w2d_rmLockFrame(const int16_t *handle)
{
    W2D_CALL(w2d_l17_lockFrame)(*handle);
}

void w2d_rmSetupRandomSides(void)
{
    W2D_CALL(w2d_l17_capitals)();
    W2D_CALL(w2d_l17_sideNames)();
    W2D_CALL(w2d_l17_gold)();
}

void w2d_rmSetupRandomCities(int16_t *count, const uint8_t *ws)
{
    int16_t i;
    *count = 0;
    W2D_CALL(w2d_l17_collectCities)();
    W2D_CALL(w2d_l17_initUnits)();
    W2D_CALL(w2d_l17_attributes)();
    for (i = rmWord(ws + 0xa84); i < rmWord(ws + 0x2a); ++i)
        W2D_CALL(w2d_l17_placeCity)(i);
}

void w2d_showDiplomacyReport(const int16_t *enabled, uint8_t *mode)
{
    if (*enabled) {
        *mode = 1;
        W2D_CALL(w2d_l17_dipGrid)();
        W2D_CALL(w2d_l17_notify)();
    }
}

void w2d_clearDiplomacyReport(void)
{
    W2D_CALL(w2d_l17_clearBox)(0, 43, 520, 313);
    W2D_CALL(w2d_l17_eraseButton)(3);
    W2D_CALL(w2d_l17_dipPanel)();
}
