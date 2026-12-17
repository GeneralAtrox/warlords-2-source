#include "dlane10_setup.h"

#include <string.h>

void w2d_setOptions(int16_t preset, uint8_t *options, const uint8_t *table)
{
    for (int i = 0; i < 7; ++i) options[i] = table[11 * preset + i];
}

uint8_t w2d_matchOptions(int16_t preset, const uint8_t *options, const uint8_t *table)
{
    for (int i = 0; i < 7; ++i)
        if (options[i] != table[11 * preset + i]) return 0;
    return 1;
}

static void install_levels(const int16_t *data, const int16_t *present, int16_t *mode, int16_t *control)
{
    for (int i = 0; i < 8; ++i) {
        if (present[i]) {
            control[i] = data ? data[i] : 1;
            mode[i] = data ? data[8 + i] : 2;
        }
    }
}

void w2d_loadOptions(uint8_t *options, const int16_t *bank, const uint8_t *network,
                     const int16_t *present, int16_t *mode, int16_t *control, int16_t *enhance,
                     int16_t *greatest, int16_t *data, int16_t *flag)
{
    uint32_t path = W2D_CALL(w2d_l10_text)(*bank, 67, *network);
    int16_t fd = W2D_CALL(w2d_l10_openNamed)(path, 0x8001);
    if (fd >= 0) {
        for (int i = 0; i < 11; ++i) W2D_CALL(w2d_l10_readFile)(fd, options + i, 1);
        if (!*network) {
            int full = W2D_CALL(w2d_l10_readFile)(fd, (uint8_t *)data, 32) == 32;
            install_levels(full ? data : NULL, present, mode, control);
            *greatest = W2D_CALL(w2d_l10_readFile)(fd, (uint8_t *)flag, 2) == 2 ? *flag : 0;
            if (W2D_CALL(w2d_l10_readFile)(fd, (uint8_t *)data, 16) == 16)
                for (int i = 0; i < 8; ++i)
                    if (present[i]) enhance[i] = data[i];
        }
        W2D_CALL(w2d_l10_closeFile)(fd);
    }
    if (*network) install_levels(NULL, present, mode, control);
}

void w2d_saveOptions(uint8_t *options, const int16_t *bank, const uint8_t *network,
                     const int16_t *present, const int16_t *mode, const int16_t *control,
                     const int16_t *enhance, uint8_t *greatest, int16_t *data)
{
    uint32_t path = W2D_CALL(w2d_l10_text)(*bank, 67, *network);
    int16_t fd = W2D_CALL(w2d_l10_openNamed)(path, 0x8302);
    if (fd < 0) return;
    for (int i = 0; i < 11; ++i) W2D_CALL(w2d_l10_writeFile)(fd, options + i, 1);
    if (!*network) {
        for (int i = 0; i < 8; ++i) {
            data[i] = present[i] ? control[i] : 1;
            data[8 + i] = present[i] ? mode[i] : 2;
        }
        W2D_CALL(w2d_l10_writeFile)(fd, (uint8_t *)data, 32);
        W2D_CALL(w2d_l10_writeFile)(fd, greatest, 2);
        for (int i = 0; i < 8; ++i) data[i] = present[i] ? enhance[i] : 0;
        W2D_CALL(w2d_l10_writeFile)(fd, (uint8_t *)data, 16);
    }
    W2D_CALL(w2d_l10_closeFile)(fd);
}

int16_t w2d_setupDifficulty(const uint8_t *options, const int16_t *present,
                            const int16_t *mode, const int16_t *control)
{
    int score = 3 * (options[0] + options[1] + options[2] + options[3]) - options[4] + options[5];
    int total = 0, count = 0;
    if (options[6] == 1) score += 3;
    if (options[6] == 0) score += 6;
    if (score >= 20) score = 20;
    for (int i = 0; i < 8; ++i) {
        if (present[i] && control[i] == 1 && mode[i] != 3) {
            total += mode[i] + 1;
            ++count;
        }
    }
    int rating = count ? (int16_t)(total * 80) / (count * 3) : 80;
    if (rating >= 78) rating = 80;
    return (int16_t)(score + rating);
}

void w2d_msgSetupOptions(const uint8_t *input, uint8_t *options, const int16_t *depth)
{
    for (int i = 0; i < 11; ++i) options[i] = input[i];
    if (*depth == 0) W2D_CALL(w2d_l10_notify)();
}
