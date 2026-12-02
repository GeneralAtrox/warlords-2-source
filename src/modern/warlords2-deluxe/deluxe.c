#include "deluxe.h"
#include <math.h>
#include <string.h>

/* Convert a 16-bit DOS register to its signed value on any C99 implementation. */
static int16_t signed_word(uint16_t bits)
{
    return (int16_t)(bits <= INT16_MAX ? (int32_t)bits : (int32_t)bits - 65536);
}

int16_t w2d_lordsDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    double dx = signed_word((uint16_t)((int32_t)x1 - x2));
    double dy = signed_word((uint16_t)((int32_t)y1 - y2));
    /* The Borland conversion truncates into a wide integer and returns AX. */
    uint32_t distance = (uint32_t)sqrt(dx * dx + dy * dy);
    return signed_word((uint16_t)distance);
}

int16_t w2d_lordsDirection(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    if (x1 == x2) {
        if (y1 == y2) return 255;
        return y2 < y1 ? 0 : 4;
    }
    if (y1 == y2) return x2 < x1 ? 6 : 2;
    if (x2 < x1) return y2 < y1 ? 7 : 5;
    return y2 < y1 ? 1 : 3;
}

uint8_t w2d_lordsCurmv0(int16_t *x, int16_t *y, uint16_t key)
{
    static const int8_t dx[9] = {0, 1, 1, 1, 0, -1, -1, -1, 0};
    static const int8_t dy[9] = {-1, -1, 0, 1, 1, 1, 0, -1, 0};
    if (key >= 9) return 0;
    int16_t next_x = signed_word((uint16_t)((int32_t)*x + dx[key]));
    int16_t next_y = signed_word((uint16_t)((int32_t)*y + dy[key]));
    /* The original tests equality at the upper edge. */
    if (next_x < 0 || next_y < 0 || next_x == 112 || next_y == 156) return 0;
    *x = next_x;
    *y = next_y;
    return 1;
}

uint32_t w2d_xorChecksumWords(const uint8_t *segment, uint16_t offset,
                              uint16_t count, uint32_t accumulator)
{
    while (count >= 4) {
        const uint8_t *word = segment + offset;
        accumulator ^= (uint32_t)word[0] | ((uint32_t)word[1] << 8) |
                       ((uint32_t)word[2] << 16) | ((uint32_t)word[3] << 24);
        offset = (uint16_t)(offset + 4u);
        count -= 4;
    }
    return accumulator;
}

uint32_t w2d_xDataCRC32(const uint8_t *segment, uint16_t offset, int32_t length)
{
    uint32_t accumulator = UINT32_MAX;
    while (length > 0) {
        uint16_t count = (uint16_t)(length < 512 ? length : 512);
        accumulator = w2d_xorChecksumWords(segment, offset, count, accumulator);
        offset = (uint16_t)(offset + 512u);
        length -= 512;
    }
    return ~accumulator;
}

uint32_t w2d_xHandleCRC32(void *stream, W2DRead read)
{
    uint8_t buffer[256];
    uint32_t accumulator = UINT32_MAX;
    uint16_t count;
    while ((count = read(stream, buffer, sizeof(buffer))) != 0) {
        accumulator = w2d_xorChecksumWords(buffer, 0, count, accumulator);
    }
    return ~accumulator;
}

typedef struct { const W2DFileDriver *driver; int16_t handle; } W2DOpenFile;

static uint16_t read_open_file(void *context, uint8_t *bytes, uint16_t capacity)
{
    W2DOpenFile *file = context;
    return file->driver->read(file->driver->context, file->handle, bytes, capacity);
}

uint32_t w2d_xFileCRC32(const W2DFileDriver *driver, const char *filename)
{
    W2DOpenFile file;
    file.driver = driver;
    file.handle = driver->open(driver->context, filename, 0x8001);
    if (file.handle < 0) return 0;
    uint32_t checksum = w2d_xHandleCRC32(&file, read_open_file);
    driver->close(driver->context, file.handle);
    return checksum;
}

static int signed_byte(uint8_t bits)
{
    return bits <= INT8_MAX ? (int)bits : (int)bits - 256;
}

void w2d_xFadePortionToColor(const W2DPaletteDriver *palette, uint16_t first,
                             uint16_t count, int16_t red, int16_t green, int16_t blue)
{
    uint8_t colors[3 * 256];
    int16_t tint[3];
    tint[0] = red;
    tint[1] = green;
    tint[2] = blue;
    palette->read_colors(palette->context, first, count, colors);
    /* A black tint makes every channel zero for every signed DOS intensity.
     * Keep both driver calls, including empty spans. */
    if (red == 0 && green == 0 && blue == 0) {
        memset(colors, 0, 3u * count);
        palette->fade_to(palette->context, first, count, colors);
        return;
    }
    for (uint16_t i = 0; i < count; ++i) {
        uint8_t *rgb = colors + 3u * i;
        int intensity = (signed_byte(rgb[0]) + signed_byte(rgb[1]) + signed_byte(rgb[2])) / 3;
        for (unsigned int channel = 0; channel < 3; ++channel) {
            int16_t product = signed_word((uint16_t)((int32_t)intensity * tint[channel]));
            rgb[channel] = (uint8_t)(product / 63);
        }
    }
    palette->fade_to(palette->context, first, count, colors);
}

void w2d_clearPaletteAttributes(uint8_t attributes[256])
{
    memset(attributes, 0, 256);
}

void w2d_xFadePortionToBlack(const W2DPaletteDriver *palette, uint8_t attributes[256],
                             uint16_t first, uint16_t count)
{
    w2d_xFadePortionToColor(palette, first, count, 0, 0, 0);
    w2d_clearPaletteAttributes(attributes);
}

void w2d_xFadeToColor(const W2DPaletteDriver *palette, uint8_t attributes[256],
                      int16_t red, int16_t green, int16_t blue)
{
    w2d_xFadePortionToColor(palette, 0, 256, red, green, blue);
    w2d_clearPaletteAttributes(attributes);
}

void w2d_xFadeToBlack(const W2DPaletteDriver *palette, uint8_t attributes[256])
{
    w2d_xFadePortionToColor(palette, 0, 256, 0, 0, 0);
    w2d_clearPaletteAttributes(attributes);
}
