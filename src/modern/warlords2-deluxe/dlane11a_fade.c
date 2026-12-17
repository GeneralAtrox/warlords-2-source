#include "dlane11a.h"
#include <string.h>

/* The live fades take a palette driver. The adapter's driver reaches the original
 * _xGetPalettePortion and _xFadePortionToPalette through one staging block, which stands for
 * the 768-byte DOS stack buffer that _xFadePortionToColor passes to both. */
static void read_colors(void *context, uint16_t first, uint16_t count, uint8_t *rgb)
{
    uint8_t *stage = context;
    W2D_CALL(w2d_l11_aGetPal)((int16_t)first, (int16_t)count, stage);
    memcpy(rgb, stage, 3u * count);
}

static void fade_to(void *context, uint16_t first, uint16_t count, const uint8_t *rgb)
{
    uint8_t *stage = context;
    memcpy(stage, rgb, 3u * count);
    W2D_CALL(w2d_l11_aFadePal)((int16_t)first, (int16_t)count, stage);
}

static W2DPaletteDriver driver(uint8_t *stage)
{
    W2DPaletteDriver palette = { stage, read_colors, fade_to };
    return palette;
}

void w2d_xFadeToBlackBlocks(uint8_t *attributes, uint8_t *rgb)
{
    W2DPaletteDriver palette = driver(rgb);
    w2d_xFadeToBlack(&palette, attributes);
}

void w2d_xFadeToColorBlocks(int16_t red, int16_t green, int16_t blue, uint8_t *attributes, uint8_t *rgb)
{
    W2DPaletteDriver palette = driver(rgb);
    w2d_xFadeToColor(&palette, attributes, red, green, blue);
}

void w2d_xFadePortionToBlackBlocks(int16_t first, int16_t count, uint8_t *attributes, uint8_t *rgb)
{
    W2DPaletteDriver palette = driver(rgb);
    w2d_xFadePortionToBlack(&palette, attributes, (uint16_t)first, (uint16_t)count);
}

void w2d_xFadePortionToColorBlocks(int16_t first, int16_t count, int16_t red, int16_t green,
                                   int16_t blue, uint8_t *rgb)
{
    W2DPaletteDriver palette = driver(rgb);
    w2d_xFadePortionToColor(&palette, (uint16_t)first, (uint16_t)count, red, green, blue);
}
