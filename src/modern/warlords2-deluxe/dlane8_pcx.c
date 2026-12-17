#include "dlane8_ui.h"

int16_t w2d_showKeyedPcx(int16_t key, uint8_t *file, int16_t flags, int16_t *origin, uint8_t *mask)
{
    int16_t result;
    int16_t mode = (int16_t)((flags & 3) ^ 2);
    if (flags & 2) W2D_CALL(w2d_l8_move)(origin[0], origin[1]);
    W2D_CALL(w2d_l8_hide)();
    *mask = 1;
    result = W2D_CALL(w2d_l8_showPcxKey)(file, mode, key);
    *mask = 0;
    W2D_CALL(w2d_l8_show)();
    if (result == 1) return 5;
    if (result == 2) return 6;
    return 0;
}

int16_t w2d_showPcx(uint8_t *file, int16_t flags, int16_t *origin)
{
    int16_t result;
    int16_t mode = (int16_t)((flags & 3) ^ 2);
    if (flags & 2) W2D_CALL(w2d_l8_move)(origin[0], origin[1]);
    W2D_CALL(w2d_l8_hide)();
    result = W2D_CALL(w2d_l8_showPcx)(file, mode);
    W2D_CALL(w2d_l8_show)();
    if (result == 1) return 5;
    if (result == 2) return 6;
    return 0;
}

int16_t w2d_showMaskedPcx(uint8_t *file, int16_t flags, int16_t *origin, uint8_t *mask)
{
    int16_t result;
    int16_t mode = (int16_t)((flags & 3) ^ 2);
    if (flags & 2) W2D_CALL(w2d_l8_move)(origin[0], origin[1]);
    W2D_CALL(w2d_l8_hide)();
    *mask = 1;
    result = W2D_CALL(w2d_l8_showPcx)(file, mode);
    *mask = 0;
    W2D_CALL(w2d_l8_show)();
    if (result == 1) return 5;
    if (result == 2) return 6;
    return 0;
}

int16_t w2d_saveScreenPcx(uint8_t *file, int16_t x, int16_t y, int16_t right, int16_t bottom)
{
    int16_t error;
    W2D_CALL(w2d_l8_hide)();
    error = W2D_CALL(w2d_l8_savePcx)(x, right, y, bottom, file);
    W2D_CALL(w2d_l8_show)();
    return error ? 7 : 0;
}

int16_t w2d_saveBitmapPcx(int16_t id, uint8_t *file, int16_t x, int16_t y, int16_t right, int16_t bottom, uint32_t *pixels, int16_t *stride)
{
    int16_t result = W2D_CALL(w2d_l8_load)(id);
    if (result) return result;
    return W2D_CALL(w2d_l8_savePcxBM)(x, right, y, bottom, file, *pixels, *stride) ? 7 : 0;
}

int16_t w2d_readPcxHeader(uint8_t *file, uint8_t *header)
{
    int16_t status = W2D_CALL(w2d_l8_pcxHead)(file, header);
    if (status == -2) return 6;
    if (status == -1) return 5;
    return 0;
}

uint32_t w2d_loadSharedPcx(uint8_t *file, uint8_t *ext, uint8_t *drive, uint8_t *name, uint8_t *suffix, uint8_t *dir, uint8_t *path, int16_t *header, uint32_t *frame, int16_t *size)
{
    int16_t width, height;
    uint32_t pixels;
    W2D_CALL(w2d_l8_split)(file, drive, dir, name, suffix);
    W2D_CALL(w2d_l8_join)(path, drive, dir, name, ext);
    if (!W2D_CALL(w2d_l8_exists)(file) || W2D_CALL(w2d_l8_header)(path, (uint8_t *)header)) return 0;
    width = (int16_t)(header[4] - header[2] + 1);
    height = (int16_t)(header[5] - header[3] + 1);
    if ((int32_t)width * height > 65536) return 0;
    W2D_CALL(w2d_l8_lock)(W2D_CALL(w2d_l8_shared)());
    pixels = *frame;
    size[0] = width;
    size[1] = height;
    if (W2D_CALL(w2d_l8_decode)(path, pixels, width, height)) return 0;
    return pixels;
}
