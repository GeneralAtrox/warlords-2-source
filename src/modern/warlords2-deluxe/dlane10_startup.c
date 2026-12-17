#include "dlane10_setup.h"

int16_t w2d_startupCommand(int16_t item)
{
    switch (item) {
    case 1: W2D_CALL(w2d_l10_about)(); break;
    case 3: W2D_CALL(w2d_l10_settings)(); break;
    case 6: W2D_CALL(w2d_l10_shortcuts)(0); break;
    case 10: W2D_CALL(w2d_l10_load)(0); break;
    case 11: W2D_CALL(w2d_l10_load)(1); break;
    case 12: W2D_CALL(w2d_l10_quit)(); break;
    }
    return 0;
}

static void request_begin(uint8_t *busy, const uint8_t *network, uint8_t *saveName, uint8_t *name)
{
    if (*network && !*saveName) {
        *name = 0;
        W2D_CALL(w2d_l10_copyName)(name, saveName);
        if (!W2D_CALL(w2d_l10_edit)(L10_DS(0x2c00), L10_DS(0x2c0f), L10_DS(0x2c2f), name, 1, 8, 128) || !*name) return;
        W2D_CALL(w2d_l10_lower)(name);
        W2D_CALL(w2d_l10_sendName)(62, name, (int16_t)(W2D_CALL(w2d_l10_length)(name) + 1));
    }
    W2D_CALL(w2d_l10_cursor)(14);
    *busy = 1;
    W2D_CALL(w2d_l10_send)(53, 0, 0);
}

int16_t w2d_startupEvent(int16_t *event, uint8_t *busy, const uint8_t *network,
                         uint8_t *saveName, uint8_t *name)
{
    if (*busy) return 0;
    switch (event[0]) {
    case 5:
        if (event[1] == 0xf1) W2D_CALL(w2d_l10_capture)();
        break;
    case 9:
        if (event[1] == 1) W2D_CALL(w2d_l10_newscen)();
        else if (event[1] == 2) W2D_CALL(w2d_l10_random)();
        else if (event[1] == 3) request_begin(busy, network, saveName, name);
        break;
    case 10:
        return W2D_CALL(w2d_l10_command)(event[1]);
    case 18:
        W2D_CALL(w2d_l10_help)(-2, event);
        break;
    }
    if (!W2D_CALL(w2d_l10_playing)()) W2D_CALL(w2d_l10_music)(0);
    return 0;
}

void w2d_startupLegal(const uint8_t *network, uint8_t *folder)
{
    int16_t state = !*network || W2D_CALL(w2d_l10_player)() == 0 ? 0 : 2;
    W2D_CALL(w2d_l10_button)(1, state);
    W2D_CALL(w2d_l10_button)(3, W2D_CALL(w2d_l10_equals)(folder, L10_DS(0x2bff)) ? state : 2);
    W2D_CALL(w2d_l10_button)(2, state);
    W2D_CALL(w2d_l10_refresh)();
}

void w2d_drawStartupTitle(uint8_t *title, uint8_t *text)
{
    W2D_CALL(w2d_l10_transparent)(199, 0, 0, 229, 35, 355, 122);
    W2D_CALL(w2d_l10_copyName)(text, title);
    W2D_CALL(w2d_l10_drawText)(5, 470, 131, text, 95, 50, 54, 32, 1);
}

void w2d_loadStartupPreview(uint8_t *path)
{
    W2D_CALL(w2d_l10_formatPath)(path, L10_DS(0x2c4a), L10_DS(0x9bdf));
    W2D_CALL(w2d_l10_bitmap)(116, path);
    W2D_CALL(w2d_l10_mark)(1);
    W2D_CALL(w2d_l10_icons)();
}

void w2d_drawStartupQuote(const uint8_t *network, uint8_t *file)
{
    int16_t n = 0;
    if (!*network || W2D_CALL(w2d_l10_player)() == 0) n = W2D_CALL(w2d_l10_dice)(1, 211, 0);
    W2D_CALL(w2d_l10_formatNumber)(file, L10_DS(0x2be6), n);
    W2D_CALL(w2d_l10_resource)(8, L10_DS(0x2bf4), L10_DS(0x999e));
    uint32_t box = L10_DS(0x9a3e);
    if (W2D_CALL(w2d_l10_openQuote)(box, 3, L10_DS(0x999e), L10_DS(0x99ee), 0, 0, 0, 5, 95, 50, 54, 32, 0)) {
        W2D_CALL(w2d_l10_placeQuote)(box, 41, 410, 558, 52);
        W2D_CALL(w2d_l10_layoutQuote)(box);
        W2D_CALL(w2d_l10_drawQuote)(box);
        W2D_CALL(w2d_l10_closeQuote)(box);
    }
}

void w2d_startScenario(const int16_t *depth, uint8_t *startup)
{
    while (*depth > 0) W2D_CALL(w2d_l10_close)();
    *startup = 0;
    W2D_CALL(w2d_l10_newGame)(1, 1, 0);
}

void w2d_changeScenario(int16_t index, uint8_t *record, uint8_t *current, const uint8_t *network)
{
    W2D_CALL(w2d_l10_readScenario)(index, record);
    if (*network) {
        W2D_CALL(w2d_l10_announce)(record, 0, 0);
    } else {
        W2D_CALL(w2d_l10_readScenario)(index, current);
        W2D_CALL(w2d_l10_startup)(0);
    }
}

void w2d_findScenario(uint8_t *name, uint8_t *current, uint8_t *record)
{
    if (!W2D_CALL(w2d_l10_compareNames)(name, current + 20)) return;
    int16_t fd = W2D_CALL(w2d_l10_openScenario)();
    if (fd < 0) return;
    int16_t index = 0;
    while (W2D_CALL(w2d_l10_nextScenario)(fd, record)) {
        if (!W2D_CALL(w2d_l10_compareNames)(name, record + 20)) {
            W2D_CALL(w2d_l10_closeFile)(fd);
            W2D_CALL(w2d_l10_readScenario)(index, current);
            W2D_CALL(w2d_l10_startup)(0);
            return;
        }
        ++index;
    }
    W2D_CALL(w2d_l10_closeFile)(fd);
}
