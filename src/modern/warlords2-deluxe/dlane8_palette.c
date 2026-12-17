#include "dlane8_ui.h"

void w2d_enablePaletteCycling(uint8_t *active)
{
    *active = 1;
}

void w2d_disablePaletteCycling(uint8_t *active)
{
    *active = 0;
}

void w2d_xFadeToPalette(uint8_t *palette)
{
    W2D_CALL(w2d_l8_fade)(0, 256, palette);
}

void w2d_fadeToPaletteFile(uint8_t *file, uint8_t *rgb, uint8_t *shade)
{
    int16_t handle;
    if (!W2D_CALL(w2d_l8_exists)(file)) return;
    handle = W2D_CALL(w2d_l8_open)(file, 0x8001);
    if (handle < 0) return;
    W2D_CALL(w2d_l8_read)(handle, rgb, 768);
    if (!W2D_CALL(w2d_l8_read)(handle, shade, 256)) W2D_CALL(w2d_l8_resetShade)();
    W2D_CALL(w2d_l8_close)(handle);
    W2D_CALL(w2d_l8_fade)(0, 256, rgb);
}

void w2d_xFadePortionToPaletteFile(int16_t first, int16_t count, uint8_t *file, uint8_t *rgb)
{
    int16_t handle;
    if (!W2D_CALL(w2d_l8_exists)(file)) return;
    handle = W2D_CALL(w2d_l8_open)(file, 0x8001);
    if (handle < 0) return;
    W2D_CALL(w2d_l8_read)(handle, rgb, 768);
    if (!W2D_CALL(w2d_l8_read)(handle, rgb, 256)) W2D_CALL(w2d_l8_resetShade)();
    W2D_CALL(w2d_l8_close)(handle);
    W2D_CALL(w2d_l8_fade)(first, count, rgb);
}

int16_t w2d_setResourcePalettePortion(int16_t id, int16_t first, int16_t count, uint8_t *record, uint8_t *shade)
{
    int i;
    if (!W2D_CALL(w2d_l8_paletteData)(10, id, record)) return 25;
    W2D_CALL(w2d_l8_setPal)(first, count, record + 2 + first);
    for (i = first; i < (int16_t)(first + count); ++i)
        shade[i] = record[770 + i];
    return 0;
}

int16_t w2d_fadeResourcePalette(int16_t id, uint8_t *record, uint8_t *shade)
{
    int i;
    if (!W2D_CALL(w2d_l8_paletteData)(10, id, record)) return 25;
    W2D_CALL(w2d_l8_fadeAll)(record + 2);
    for (i = 0; i < 256; ++i)
        shade[i] = record[770 + i];
    return 0;
}

int16_t w2d_fadeResourcePalettePortion(int16_t id, int16_t first, int16_t count, uint8_t *record, uint8_t *shade)
{
    int i;
    if (!W2D_CALL(w2d_l8_paletteData)(10, id, record)) return 25;
    W2D_CALL(w2d_l8_fade)(first, count, record + 2 + first);
    for (i = first; i < (int16_t)(first + count); ++i)
        shade[i] = record[770 + i];
    return 0;
}

void w2d_xFadePortionToPalette(int16_t first, int16_t count, int8_t *target, int8_t *speed, int8_t *initial, int8_t *frame)
{
    int step, i;
    W2D_CALL(w2d_l8_getPal)(first, count, initial);
    for (step = 0; step < *speed; ++step) {
        for (i = 0; i < count * 3; ++i) {
            int delta = target[i] - initial[i];
            frame[i] = (int8_t)(initial[i] + step * delta / *speed);
        }
        W2D_CALL(w2d_l8_emitPal)(first, count, frame);
        W2D_CALL(w2d_l8_syncPal)();
        W2D_CALL(w2d_l8_music)();
        W2D_CALL(w2d_l8_retrace)(1);
    }
    W2D_CALL(w2d_l8_emitPal)(first, count, target);
}
