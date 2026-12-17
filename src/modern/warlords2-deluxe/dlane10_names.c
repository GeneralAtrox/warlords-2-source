#include "dlane10_setup.h"

static uint8_t read_code(int16_t group, uint8_t *path, uint8_t *code, uint16_t empty)
{
    if (!W2D_CALL(w2d_l10_resourceExists)(group, path)) return 0;
    int16_t fd = W2D_CALL(w2d_l10_openResource)(group, path, 0x8001);
    if (fd < 0) return 0;
    W2D_CALL(w2d_l10_readFile)(fd, code, 8);
    W2D_CALL(w2d_l10_closeFile)(fd);
    code[8] = 0;
    for (int i = 0; i < 8; ++i)
        if (code[i] == ' ' || code[i] == '\r' || code[i] == '\t') code[i] = 0;
    return W2D_CALL(w2d_l10_equals)(code, L10_DS(empty)) != 0;
}

uint8_t w2d_resolveTerrainCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, const int16_t *type)
{
    W2D_CALL(w2d_l10_formatFolder)(path, L10_DS(0x1a17), descriptor + 60);
    if (!read_code(6, path, code, 0x1a27)) {
        uint16_t fallback = *type == 1 ? 0x1a28 : *type == 2 ? 0x1a31 : 0x1a3a;
        W2D_CALL(w2d_l10_defaultName)(code, L10_DS(fallback));
    }
    return 1;
}

static int16_t code_path(uint8_t *descriptor, uint8_t *path, uint8_t *terrain, uint16_t format)
{
    W2D_CALL(w2d_l10_terrain)(descriptor, terrain);
    W2D_CALL(w2d_l10_formatFolder)(path, L10_DS(format), descriptor + 60);
    if (W2D_CALL(w2d_l10_resourceExists)(6, path)) return 6;
    W2D_CALL(w2d_l10_formatFolder)(path, L10_DS(format + 16), terrain);
    return 1;
}

uint8_t w2d_resolveArmyCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, uint8_t *terrain)
{
    int16_t group = code_path(descriptor, path, terrain, 0x1557);
    for (int i = 0; i < 2; ++i) {
        if (read_code(group, path, code, 0x1577)) return 1;
        W2D_CALL(w2d_l10_formatFolder)(path, L10_DS(0x1578), terrain);
        group = 1;
    }
    return 0;
}

uint8_t w2d_resolveCityCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, uint8_t *terrain)
{
    int16_t group = code_path(descriptor, path, terrain, 0x164d);
    return read_code(group, path, code, 0x166d);
}

uint8_t w2d_resolveShieldCode(uint8_t *descriptor, uint8_t *code, uint8_t *path, uint8_t *terrain)
{
    int16_t group = code_path(descriptor, path, terrain, 0x1949);
    return read_code(group, path, code, 0x1969);
}
