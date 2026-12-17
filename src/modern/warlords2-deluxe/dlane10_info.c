#include "dlane10_setup.h"

static void info_dialog(int16_t id)
{
    W2D_CALL(w2d_l10_dialog)(id, 0x42de002f, 0, 0x42de0020, 0x42de0025, 0x42de002a);
}

void w2d_openVersionInfo(int16_t *dialog, const int16_t *build, uint8_t *text)
{
    *dialog = 46;
    info_dialog(*dialog);
    W2D_CALL(w2d_l10_formatVersion)(text, L10_DS(0xa06), L10_DS(0xa1c), *build);
    W2D_CALL(w2d_l10_setText)(13, text);
    W2D_CALL(w2d_l10_notify)();
}

void w2d_openSceninf(int16_t *dialog, uint8_t *text, uint8_t *folder, uint8_t *info, int16_t *loaded)
{
    *dialog = 47;
    W2D_CALL(w2d_l10_formatPath)(text, L10_DS(0xa22), L10_DS(0x9bdf));
    W2D_CALL(w2d_l10_bitmap)(116, text);
    info_dialog(*dialog);
    W2D_CALL(w2d_l10_formatPath)(text, L10_DS(0xa2e), L10_DS(0x9bdf));
    if (W2D_CALL(w2d_l10_resourceExists)(6, text)) {
        int16_t fd = W2D_CALL(w2d_l10_openResource)(6, text, 0x8001);
        /* On an open error DOS retains the incoming stack word. */
        if (fd >= 0) {
            *loaded = 1;
            W2D_CALL(w2d_l10_readFile)(fd, info, 170);
            W2D_CALL(w2d_l10_closeFile)(fd);
        }
    } else {
        *loaded = 0;
        info[0] = 0;
        for (int i = 0; i < 5; ++i) info[20 + 30 * i] = 0;
    }
    W2D_CALL(w2d_l10_copyName)(text, folder);
    text[0] = (uint8_t)W2D_CALL(w2d_l10_upper)((int8_t)text[0]);
    W2D_CALL(w2d_l10_setText)(1, text);
    W2D_CALL(w2d_l10_setText)(8, info);
    W2D_CALL(w2d_l10_setLiteral)(7, L10_DS(*loaded ? 0xa3e : 0xa41));
    for (int i = 0; i < 5; ++i)
        W2D_CALL(w2d_l10_setText)((int16_t)(2 + i), info + 20 + 30 * i);
    W2D_CALL(w2d_l10_infoSets)();
    W2D_CALL(w2d_l10_notify)();
}

void w2d_sceninfLegal(void)
{
    W2D_CALL(w2d_l10_button)(1, 0);
    W2D_CALL(w2d_l10_refresh)();
}

int16_t w2d_sceninfEvent(const int16_t *event)
{
    if (event[0] == 5 && event[1] == 0xf1) W2D_CALL(w2d_l10_capture)();
    if (event[0] == 9 && event[1] == 1 && event[2] == 0) W2D_CALL(w2d_l10_close)();
    return 0;
}

void w2d_drawScenarioSets(uint8_t *rows, uint8_t *codes)
{
    int16_t fd;
    for (int i = 0; i < 4; ++i)
        W2D_CALL(w2d_l10_setLiteral)((int16_t)(9 + i), L10_DS(0xa42 + 8 * i));
    fd = W2D_CALL(w2d_l10_openTerrain)();
    if (fd >= 0) {
        while (W2D_CALL(w2d_l10_nextTerrain)(fd, rows + 0)) {
            if (W2D_CALL(w2d_l10_compareNames)(codes + 0, rows + 0) == 0) {
                W2D_CALL(w2d_l10_setText)(12, rows + 10);
                break;
            }
        }
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    fd = W2D_CALL(w2d_l10_openArmy)();
    {
        while (W2D_CALL(w2d_l10_nextArmy)(fd, rows + 30)) {
            if (W2D_CALL(w2d_l10_compareNames)(codes + 20, rows + 30) == 0) {
                W2D_CALL(w2d_l10_setText)(10, rows + 40);
                break;
            }
        }
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    fd = W2D_CALL(w2d_l10_openCity)();
    {
        while (W2D_CALL(w2d_l10_nextCity)(fd, rows + 60)) {
            if (W2D_CALL(w2d_l10_compareNames)(codes + 40, rows + 60) == 0) {
                W2D_CALL(w2d_l10_setText)(9, rows + 70);
                break;
            }
        }
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    fd = W2D_CALL(w2d_l10_openShield)();
    {
        while (W2D_CALL(w2d_l10_nextShield)(fd, rows + 90)) {
            if (W2D_CALL(w2d_l10_compareNames)(codes + 30, rows + 90) == 0) {
                W2D_CALL(w2d_l10_setText)(11, rows + 100);
                break;
            }
        }
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    W2D_CALL(w2d_l10_refresh)();
}
