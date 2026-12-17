#include "dlane10_setup.h"

#include "scenario.h"
#include <string.h>

void w2d_openSetup(uint8_t fresh, uint8_t read, int16_t kind, uint8_t *pending,
                   uint8_t *ready, const int16_t *tutorial, const uint8_t *preset,
                   uint8_t *options, const int16_t *bank, const int16_t *pal)
{
    for (int i = 0; i < 8; ++i) pending[i] = 1;
    *ready = 0;
    W2D_CALL(w2d_l10_initSetup)();
    if (fresh) {
        W2D_CALL(w2d_l10_loadSets)();
        W2D_CALL(w2d_l10_loadArt)();
    }
    if (kind != 1)
        W2D_CALL(w2d_l10_dialog)(37, 0x44c8002f, 0x44c80034, 0x44c80020, 0x44c80025, 0x44c8002a);
    if (read && !W2D_CALL(w2d_l10_loadScenario)(1)) return;
    if (kind != 1) W2D_CALL(w2d_l10_close)();
    *ready = 1;
    if (*tutorial) {
        memcpy(options, preset, 11);
        W2D_CALL(w2d_l10_page)(6, W2D_CALL(w2d_l10_text)(*bank, 25, 8));
        W2D_CALL(w2d_l10_notifyReady)();
        return;
    }
    W2D_CALL(w2d_l10_loadOptions)();
    if (W2D_CALL(w2d_l10_player)() == 0) W2D_CALL(w2d_l10_send)(67, L10_DS(0x288b), 11);
    W2D_CALL(w2d_l10_setupScreen)();
    W2D_CALL(w2d_l10_redraw)();
    W2D_CALL(w2d_l10_notify)();
    W2D_CALL(w2d_l10_palette)(1, *pal, L10_DS(0x8d9e));
}

void w2d_msgSetupBegin(int16_t player, uint8_t *pending, uint8_t *host)
{
    pending[player] = 0;
    int16_t count = W2D_CALL(w2d_l10_peers)();
    for (int i = 0; i < count; ++i) {
        if (!pending[i]) continue;
        if (W2D_CALL(w2d_l10_player)() == player) {
            W2D_CALL(w2d_l10_setLiteral)(11, L10_DS(0x2956));
            W2D_CALL(w2d_l10_notify)();
        }
        return;
    }
    *host = W2D_CALL(w2d_l10_player)() == 0;
    W2D_CALL(w2d_l10_notifyReady)();
}

void w2d_beginScenario(uint8_t *state, const uint8_t *options, uint8_t *saveName, const uint8_t *network)
{
    /* The file writer must see the original choices, including disabled
     * players. Stage the live conversion until the save has completed. */
    uint8_t next[12003];
    W2DScenario scenario = {0};
    memcpy(next, state, sizeof(next));
    scenario.state = next;
    if (!w2d_acceptScenarioSides(&scenario, options)) {
        W2D_CALL(w2d_l10_chord)();
        W2D_CALL(w2d_l10_notify)();
        return;
    }
    if (!next[0x12e] && !next[0x12f]) W2D_CALL(w2d_l10_saveOptions)();
    memcpy(state, next, sizeof(next));
    W2D_CALL(w2d_l10_cue)(1);
    W2D_CALL(w2d_l10_resetPlans)();
    W2D_CALL(w2d_l10_begin)(1);
    if (!state[0x2ee1] && !state[0x2ee2] && !*network) *saveName = 0;
}

static int read_layer(uint8_t *path, uint8_t *message, uint16_t format, uint16_t error,
                      uint16_t title, uint32_t dest, uint16_t length)
{
    W2D_CALL(w2d_l10_formatPair)(path, L10_DS(format), L10_DS(0x9bdf), L10_DS(0x9bdf));
    int16_t fd = W2D_CALL(w2d_l10_openResource)(6, path, 0x8001);
    if (fd < 0) {
        W2D_CALL(w2d_l10_formatError)(message, L10_DS(error), path);
        W2D_CALL(w2d_l10_reportError)(L10_DS(title), message);
        W2D_CALL(w2d_l10_clear)();
        return 0;
    }
    W2D_CALL(w2d_l10_readBank)(fd, dest, length);
    W2D_CALL(w2d_l10_closeFile)(fd);
    return 1;
}

uint8_t w2d_readScenarioLayers(uint8_t *path, uint8_t *message)
{
    if (!read_layer(path, message, 0x28fb, 0x2905, 0x2923, 0x2dc10000, 34944)) return 0;
    return (uint8_t)read_layer(path, message, 0x2929, 0x2932, 0x2950, 0x297d0000, 17472);
}
