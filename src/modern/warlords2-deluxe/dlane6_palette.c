#include "dlane6_ui.h"

void w2d_xSetFadeSpeed(int16_t speed, int8_t *delay)
{
    int8_t value = (int8_t)speed;
    *delay = value > 0 ? value : 1;
}

void w2d_xSetColor(int16_t color)
{
    W2D_CALL(w2d_l6_setColor)(color);
}

int16_t w2d_xGetColor(void)
{
    return W2D_CALL(w2d_l6_getColor)();
}

void w2d_xSetRGB(int16_t index, int16_t red, int16_t green, int16_t blue)
{
    W2D_CALL(w2d_l6_setRGB)(index, red, green, blue);
    W2D_CALL(w2d_l6_invalidate)();
}

void w2d_xGetRGB(int16_t index, int16_t *red, int16_t *green, int16_t *blue)
{
    W2D_CALL(w2d_l6_getRGB)(index, red, green, blue);
}

void w2d_xSetPalettePortion(int16_t first, int16_t count, uint8_t *palette)
{
    W2D_CALL(w2d_l6_setPal)(first, count, palette);
    W2D_CALL(w2d_l6_invalidate)();
}

void w2d_xGetPalettePortion(int16_t first, int16_t count, uint8_t *palette)
{
    W2D_CALL(w2d_l6_getPal)(first, count, palette);
}

void w2d_xSetPalette(uint8_t *palette)
{
    W2D_CALL(w2d_l6_setPal)(0, 256, palette);
    W2D_CALL(w2d_l6_invalidate)();
}

void w2d_xGetPalette(uint8_t *palette)
{
    W2D_CALL(w2d_l6_getPal)(0, 256, palette);
}

void w2d_loadPaletteFile(uint8_t *name, uint8_t *rgb, uint8_t *shade)
{
    int16_t file;
    if (!W2D_CALL(w2d_l6_exists)(name)) return;
    file = W2D_CALL(w2d_l6_open)(name, 0x8001);
    if (file < 0) return;
    W2D_CALL(w2d_l6_read)(file, rgb, 768);
    if (!W2D_CALL(w2d_l6_read)(file, shade, 256)) W2D_CALL(w2d_l6_resetShade)();
    W2D_CALL(w2d_l6_close)(file);
    W2D_CALL(w2d_l6_apply)(rgb);
}

