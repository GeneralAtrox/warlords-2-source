#include "dlane21_calls.h"

static void append(uint16_t *calls, uint16_t value)
{
    if (calls[0] < 20224) {
        calls[calls[0] / 2] = value;
        calls[0] += 2;
    }
}

uint16_t w2d_l21_getPage(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_scanNames(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_sortNames(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6, uint16_t a7)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    append(calls, a7);
    return calls[2 * service];
}

uint16_t w2d_l21_createIndex(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_writeData(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_deleteIndex(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_releasePage(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_findFirst(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_lowerName(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_splitPath(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_compareExt(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_joinPath(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_addName(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_findNext(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_fileSize(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_readData(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_drawHelp(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    return calls[2 * service];
}

uint16_t w2d_l21_helpText(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6, uint16_t a7, uint16_t a8, uint16_t a9)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    append(calls, a7);
    append(calls, a8);
    append(calls, a9);
    return calls[2 * service];
}

uint16_t w2d_l21_loadBody(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_initPanel(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_initBoard(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_prepareUnits(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_prepareSites(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_prepareCities(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_selectSide(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_readSide(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_announceSide(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_setView(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_initMap(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_updateTurn(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_refreshView(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_refreshMenus(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_refreshBoard(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_message(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_resetMap(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_openMap(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_showView(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_initOrders(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_startTurn(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_rememberName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_loadingText(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_progressOpen(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_progress(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_formatLoad(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    return calls[2 * service];
}

uint16_t w2d_l21_readBlock(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_allocate(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_readOrders(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint32_t w2d_l21_auxLong(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_loadPictures(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}
