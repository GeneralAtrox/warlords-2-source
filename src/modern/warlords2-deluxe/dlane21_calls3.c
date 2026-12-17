#include "dlane21_calls.h"

static void append(uint16_t *calls, uint16_t value)
{
    if (calls[0] < 20224) {
        calls[calls[0] / 2] = value;
        calls[0] += 2;
    }
}

uint16_t w2d_l21_fadeOut(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_pauseMusic(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_announceExit(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_announceAction(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_closeBoard(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_releaseMap(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_resetArmy(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_freeWorld(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_invalidateMap(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_resetDisplay(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_closeView(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_clearOverlay(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_freeScenario(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_startup(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_resetSound(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_clearTurn(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_reindex(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_saveIndex(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_pickSave(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5)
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

uint16_t w2d_l21_readChoice(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_fetchName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_networkLoad(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_loadByName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_saveAs(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_saveByName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_editName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6)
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

uint16_t w2d_l21_nameChanged(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_savePath(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_fileExists(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_probeName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    --calls[2 * service];
    return calls[2 * service];
}

uint16_t w2d_l21_formatIndex(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_openResource(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_readTerrainText(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_readFlag(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_setString(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_setImage(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_prefFormat(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_disable(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_panelHelp(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_finishOptions(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_drawLabel(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_restoreCell(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_paintImage(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_paintField(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_stopMusic(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_startMusic(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint32_t w2d_l21_prefPathLong(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_writePrefs(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_restoreBoard(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}
