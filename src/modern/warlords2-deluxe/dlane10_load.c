#include "dlane10_setup.h"

#include "scenario.h"
#include <string.h>

static void begin_progress(int16_t bank)
{
    uint32_t lines[4];
    for (int16_t i = 4; i > 0; --i)
        lines[i - 1] = W2D_CALL(w2d_l10_text)(bank, 136, i);
    W2D_CALL(w2d_l10_progressText)(L10_DS(0x28c1), lines[0], lines[1], lines[2], lines[3],
                         L10_DS(0x28c2), L10_DS(0x28c3));
    W2D_CALL(w2d_l10_progressStart)();
    W2D_CALL(w2d_l10_progressValue)(0);
}

/* The live loader prepares the whole scenario at once. Publish those
   fields at the DOS boundaries so a failed layer read leaves the army
   priorities installed but the cities and side labels untouched. */
uint8_t w2d_loadScenario(uint8_t progress, const uint8_t *install, const uint8_t *folder,
                         uint8_t *state, const int16_t *bank, int16_t *loaded,
                         uint8_t *path, uint8_t *message)
{
    W2DScenario prepared;
    if (progress) begin_progress(*bank);
    W2D_CALL(w2d_l10_formatPair)(path, L10_DS(0x28c4), L10_DS(0x9bdf), L10_DS(0x9bdf));
    int16_t fd = W2D_CALL(w2d_l10_openResource)(6, path, 0x8001);
    if (fd < 0) {
        W2D_CALL(w2d_l10_formatError)(message, L10_DS(0x28ce), path);
        W2D_CALL(w2d_l10_reportError)(L10_DS(0x28ec), message);
        W2D_CALL(w2d_l10_clear)();
        return 0;
    }
    W2D_CALL(w2d_l10_readFile)(fd, state, 12003);
    state[12001] = state[12002] = 0;
    W2D_CALL(w2d_l10_closeFile)(fd);
    state[12001] = state[12002] = 0;
    *loaded = 1;
    if (progress) W2D_CALL(w2d_l10_progressValue)(20);
    W2D_CALL(w2d_l10_loadSets)();
    W2D_CALL(w2d_l10_loadArt)();
    W2D_CALL(w2d_l10_prepareUnits)();
    if (!w2d_openScenario((const char *)install, (const char *)folder, &prepared))
        return 0;
    memcpy(&state[0x60b], &prepared.state[0x60b], 9 * 29);
    W2D_CALL(w2d_l10_finishUnits)();
    if (!W2D_CALL(w2d_l10_layers)()) {
        w2d_freeScenario(&prepared);
        return 0;
    }
    if (progress) W2D_CALL(w2d_l10_progressValue)(60);
    memcpy(&state[0x157d], &prepared.state[0x157d], 100 * 65);
    if (progress) W2D_CALL(w2d_l10_progressValue)(90);
    W2D_CALL(w2d_l10_strategyArt)();
    if (progress) W2D_CALL(w2d_l10_progressValue)(100);
    memcpy(state, prepared.state, 8 * 20);
    memcpy(&state[0xc0], &prepared.state[0xc0], 8 * 2);
    w2d_freeScenario(&prepared);
    return 1;
}
