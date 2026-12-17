#include "dlane10_setup.h"

void w2d_msgSetupEnhance(int16_t side, int16_t value, int16_t *enhance)
{
    enhance[side] = value;
}

void w2d_msgSetupSideName(int16_t side, uint8_t *name, uint8_t *names, uint8_t *dirty)
{
    W2D_CALL(w2d_l10_copyName)(names + side * 20, name);
    dirty[side] = 1;
}

void w2d_msgSetupGreatest(int16_t on, int16_t *greatest, int16_t *mode, int16_t *control,
                          const uint8_t *network, const int16_t *depth)
{
    *greatest = on != 0;
    if (on) {
        for (int i = 0; i < 8; ++i) {
            if (!*network || control[i] == 1) {
                control[i] = 1;
                mode[i] = 2;
            }
        }
    }
    if (!*depth) W2D_CALL(w2d_l10_notify)();
}

void w2d_msgSetupLevel(int16_t player, int16_t side, int16_t level, int16_t *mode,
                       int16_t *control, uint8_t *owners, const int16_t *depth)
{
    int16_t old = control[side] ? (int16_t)(mode[side] + 1) : 0;
    if (level == 0) {
        control[side] = 0;
        mode[side] = 2;
        owners[side * 20] = (uint8_t)player;
    } else if (level >= 1 && level <= 4) {
        control[side] = 1;
        mode[side] = (int16_t)(level - 1);
    }
    if (!*depth) {
        int16_t x = side < 4 ? 34 : 221;
        int16_t y = (int16_t)(71 + side % 4 * 92);
        W2D_CALL(w2d_l10_levelAnim)(side, old, level);
        W2D_CALL(w2d_l10_restore)(x, y, (int16_t)(x + 40), (int16_t)(y + 40));
        W2D_CALL(w2d_l10_redraw)();
    }
}

void w2d_animateSetupLevel(int16_t side, int16_t startLevel, int16_t to, int16_t *x, int16_t *y)
{
    if (startLevel > 4) startLevel = 4;
    if (startLevel < 0) startLevel = 0;
    if (to < 0) to = 0;
    if (to > 4) to = 4;
    if (startLevel == to) return;
    W2D_CALL(w2d_l10_position)((int16_t)(side + 9), x, y);
    while (startLevel != to) {
        for (int16_t sy = 25; sy <= 75; sy += 25) {
            W2D_CALL(w2d_l10_blit)(197, (int16_t)(startLevel * 80), sy, 80, 25, *x, *y);
            W2D_CALL(w2d_l10_wait)(1);
        }
        if (++startLevel > 4) startLevel = 0;
    }
}

void w2d_initSetupPanels(const int16_t *present)
{
    for (int16_t i = 0; i < 8; ++i) {
        if (!present[i]) {
            W2D_CALL(w2d_l10_setLiteral)((int16_t)(1 + i), L10_DS(0x296c));
            W2D_CALL(w2d_l10_image)((int16_t)(1 + i), 0);
            W2D_CALL(w2d_l10_image)((int16_t)(9 + i), 54);
        }
    }
    int16_t count = W2D_CALL(w2d_l10_peers)();
    int16_t player = W2D_CALL(w2d_l10_player)();
    W2D_CALL(w2d_l10_playerLabel)(9, L10_DS(0x2975), (int16_t)(player + 1), count);
}

void w2d_drawSetup(const int16_t *depth, const int16_t *present, const int16_t *mode,
                   const int16_t *control, const int16_t *enhance, const uint8_t *owners,
                   uint8_t *dirty, int16_t *lastMode, int16_t *lastControl, uint8_t *lastEnhance)
{
    if (*depth > 0) return;
    for (int i = 0; i < 8; ++i) {
        if (!present[i]) continue;
        W2D_CALL(w2d_l10_setLiteral)((int16_t)(i + 1), L10_GAME(20 * i));
        int icon, level;
        if (!control[i]) {
            icon = (owners[20 * i] == W2D_CALL(w2d_l10_player)() ? 28 : 34) + i % 2;
            level = 53;
        } else {
            icon = mode[i] == 3 ? 30 : mode[i] + (enhance[i] ? 31 : 25);
            level = mode[i] == 3 ? 54 : mode[i] + 50;
        }
        W2D_CALL(w2d_l10_image)((int16_t)(i + 1), (int16_t)icon);
        W2D_CALL(w2d_l10_image)((int16_t)(i + 9), (int16_t)level);
    }
    W2D_CALL(w2d_l10_ratingLabel)(10, L10_DS(0x2985), W2D_CALL(w2d_l10_rating)());
    for (int i = 0; i < 8; ++i) {
        dirty[i] = 0;
        lastControl[i] = control[i];
        lastMode[i] = mode[i];
        lastEnhance[i] = (uint8_t)enhance[i];
    }
    W2D_CALL(w2d_l10_notify)();
}
