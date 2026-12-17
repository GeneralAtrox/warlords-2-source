#include "dlane10_setup.h"
#include <string.h>

static void configure_bar(uint8_t network, int16_t setup, int16_t canLoad)
{
    W2D_CALL(w2d_l10_menuItem)(2, 0);
    W2D_CALL(w2d_l10_menuItem)(6, network != 0);
    W2D_CALL(w2d_l10_menuItem)(4, 0);
    W2D_CALL(w2d_l10_menuItem)(5, 0);
    W2D_CALL(w2d_l10_menuItem)(7, setup);
    W2D_CALL(w2d_l10_menuItem)(8, 0);
    W2D_CALL(w2d_l10_menuItem)(9, 0);
    if (network && W2D_CALL(w2d_l10_player)() > 0) canLoad = 0;
    W2D_CALL(w2d_l10_menuItem)(10, W2D_CALL(w2d_l10_saveCount)(0) > 0 ? canLoad : 0);
    W2D_CALL(w2d_l10_menuItem)(11, !network && W2D_CALL(w2d_l10_saveCount)(1) > 0);
    W2D_CALL(w2d_l10_menuItem)(12, 1);
    for (int16_t id = 3; id <= 8; ++id) W2D_CALL(w2d_l10_menu)(id, 0);
    W2D_CALL(w2d_l10_bar)(1);
}

void w2d_openSetupScreen(uint8_t *dirty, int16_t *lastMode, int16_t *lastControl,
                         uint8_t *lastEnhance, uint8_t *busy, const uint8_t *network)
{
    for (int i = 0; i < 8; ++i) {
        dirty[i] = 1;
        lastMode[i] = -1;
        lastControl[i] = -1;
        lastEnhance[i] = 0;
    }
    W2D_CALL(w2d_l10_prepare)(1);
    W2D_CALL(w2d_l10_screen)(3, 0x44e3006b, 0x44e30070, 0x44e3005c, 0x44e30061, 0x44e30066);
    configure_bar(*network, 1, 1);
    W2D_CALL(w2d_l10_panels)();
    *busy = 0;
    W2D_CALL(w2d_l10_flush)();
}

static void refresh_indexes(uint32_t *cd, uint32_t *local)
{
    W2D_CALL(w2d_l10_prepareFiles)();
    W2D_CALL(w2d_l10_initSetup)();
    for (int i = 0; i < 5; ++i) local[i] = cd[i] = 0;
    int16_t fd = W2D_CALL(w2d_l10_openNamed)(L10_DS(0x2bc8), 0x8001);
    if (fd >= 0) {
        W2D_CALL(w2d_l10_readFile)(fd, (uint8_t *)cd, 20);
        W2D_CALL(w2d_l10_readFile)(fd, (uint8_t *)local, 20);
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    W2D_CALL(w2d_l10_mergeScenario)(cd, local);
    W2D_CALL(w2d_l10_mergeOther)();
    W2D_CALL(w2d_l10_mergeArmy)(cd + 1, local + 1);
    W2D_CALL(w2d_l10_mergeCity)(cd + 2, local + 2);
    W2D_CALL(w2d_l10_mergeShield)(cd + 3, local + 3);
    W2D_CALL(w2d_l10_mergeTerrain)(cd + 4, local + 4);
    fd = W2D_CALL(w2d_l10_openNamed)(L10_DS(0x2bd7), 0x8302);
    if (fd >= 0) {
        W2D_CALL(w2d_l10_writeFile)(fd, (uint8_t *)cd, 20);
        W2D_CALL(w2d_l10_writeFile)(fd, (uint8_t *)local, 20);
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
}

void w2d_openStartup(uint8_t fresh, uint8_t *active, uint8_t *chosen, uint8_t *first,
                     uint8_t *owners, uint8_t *record, uint8_t *current, uint8_t *preferred,
                     const uint8_t *network, uint8_t *busy, uint32_t *cd, uint32_t *local)
{
    *active = 1;
    for (uint8_t i = 0; i < 8; ++i) owners[i * 20] = i;
    if (fresh && !*chosen) {
        *chosen = 1;
        int16_t index = 0;
        for (;;) {
            if (!W2D_CALL(w2d_l10_readDefault)(index, record)) {
                if (W2D_CALL(w2d_l10_readDefault)(0, record)) memcpy(current, record, 84);
                else current[20] = 0;
                break;
            }
            if (!W2D_CALL(w2d_l10_compareNames)(record + 20, preferred)) {
                memcpy(current, record, 84);
                break;
            }
            ++index;
        }
    }
    W2D_CALL(w2d_l10_preview)();
    if (fresh) {
        int16_t host = !*network || W2D_CALL(w2d_l10_player)() == 0;
        W2D_CALL(w2d_l10_screen)(2, 0x450c0052, 0, 0x450c0043, 0x450c0048, 0x450c004d);
        if (*first) refresh_indexes(cd, local);
        configure_bar(*network, 0, host);
    }
    W2D_CALL(w2d_l10_title)();
    W2D_CALL(w2d_l10_update)();
    W2D_CALL(w2d_l10_notify)();
    if (fresh) {
        *busy = 0;
        W2D_CALL(w2d_l10_show)(1);
        W2D_CALL(w2d_l10_music)(12);
        if (*first) {
            *first = 0;
            if (!*network) W2D_CALL(w2d_l10_cue)(2);
            else if (!W2D_CALL(w2d_l10_connect)()) W2D_CALL(w2d_l10_clear)();
        }
    }
}
