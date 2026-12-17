#include "dlane10_setup.h"

void w2d_openNewscen(int16_t *index, uint8_t *record, uint8_t *current)
{
    int16_t fd, count = 0;
    W2D_CALL(w2d_l10_dialog)(2, 0x445d0043, 0x445d0048, 0x445d0034, 0x445d0039, 0x445d003e);
    *index = -1;
    W2D_CALL(w2d_l10_resetList)(1);
    fd = W2D_CALL(w2d_l10_openScenario)();
    if (fd >= 0) {
        while (W2D_CALL(w2d_l10_nextScenario)(fd, record)) {
            W2D_CALL(w2d_l10_append)(1, record);
            if (!W2D_CALL(w2d_l10_compareNames)(record + 20, current)) *index = count;
            ++count;
        }
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    W2D_CALL(w2d_l10_finishList)(1, 0);
    W2D_CALL(w2d_l10_selection)(1, *index);
    if (count > 10) {
        int top = *index - 3;
        if (top < 0) top = 0;
        W2D_CALL(w2d_l10_top)(1, (int16_t)(top < count - 10 ? top : count - 10));
    }
    W2D_CALL(w2d_l10_stats)();
    W2D_CALL(w2d_l10_notify)();
}

void w2d_drawScenarioStats(const int16_t *index, uint8_t *record, uint8_t *text)
{
    if (*index == -1) return;
    W2D_CALL(w2d_l10_readScenario)(*index, record);
    W2D_CALL(w2d_l10_setText)(1, record);
    W2D_CALL(w2d_l10_setText)(2, record + 28);
    for (int i = 0; i < 3; ++i) {
        int off = 76 + 2 * i;
        int16_t n = (int16_t)(record[off] | record[off + 1] << 8);
        W2D_CALL(w2d_l10_formatNumber)(text, L10_DS(0x2258 + 3 * i), n);
        W2D_CALL(w2d_l10_setText)((int16_t)(3 + i), text);
    }
}

void w2d_newscenLegal(const int16_t *index)
{
    W2D_CALL(w2d_l10_button)(1, *index == -1 ? 2 : 0);
    W2D_CALL(w2d_l10_button)(2, 0);
    W2D_CALL(w2d_l10_refresh)();
}

void w2d_selectScenarioRow(int16_t row, int16_t *index)
{
    if (*index != row) {
        *index = row;
        W2D_CALL(w2d_l10_stats)();
        W2D_CALL(w2d_l10_notify)();
    }
}

void w2d_acceptScenarioRow(const int16_t *index, const uint8_t *network, uint8_t *record, uint8_t *excluded)
{
    if (*index == -1) return;
    if (*network) {
        W2D_CALL(w2d_l10_readScenario)(*index, record);
        if (!W2D_CALL(w2d_l10_compareNames)(record + 20, excluded)) {
            W2D_CALL(w2d_l10_message)(L10_DS(0x2269), L10_DS(0x2291));
            return;
        }
    }
    W2D_CALL(w2d_l10_close)();
    W2D_CALL(w2d_l10_change)(*index);
}

int16_t w2d_newscenEvent(const int16_t *event)
{
    switch (event[0]) {
    case 5:
        if (event[1] == 0xf1) W2D_CALL(w2d_l10_capture)();
        break;
    case 9:
        if (event[1] == 1) W2D_CALL(w2d_l10_accept)();
        else if (event[1] == 2) W2D_CALL(w2d_l10_close)();
        break;
    case 16:
    case 17:
        W2D_CALL(w2d_l10_select)(event[3]);
        if (event[0] == 17) W2D_CALL(w2d_l10_accept)();
        break;
    }
    return 0;
}
