#include "map_picture.h"
#include <stdlib.h>
#include <string.h>

void w2c_releasePicture(W2cPicture *picture)
{
    for (int i = 0; i < 4; ++i) free(picture->planes[i]);
    memset(picture, 0, sizeof(*picture));
}

int w2c_createPicture(W2cPicture *picture, uint16_t width, uint16_t height)
{
    W2cPicture fresh = {0};
    fresh.width = width;
    fresh.height = height;
    fresh.stride = (uint16_t)(((uint32_t)width + 15) / 16 * 2);
    uint32_t size = (uint32_t)fresh.stride * height;
    if (width < 8 || !size || size > 65535) return 0;
    for (int i = 0; i < 4; ++i) {
        fresh.planes[i] = calloc((size_t)size, 1);
        if (!fresh.planes[i]) {
            w2c_releasePicture(&fresh);
            return 0;
        }
    }
    w2c_releasePicture(picture);
    *picture = fresh;
    return 1;
}

int w2c_decodePicturePlanes(FILE *file, W2cPicture *picture)
{
    size_t length = (size_t)(picture->width / 8) * picture->height;
    for (int i = 0; i < 4; ++i) {
        uint8_t *plane = picture->planes[i];
        size_t used = 0;
        while (used < length) {
            int command = fgetc(file);
            if (command == EOF) return 0;
            if (command < 128) {
                size_t count = (size_t)command + 1;
                if (count > length - used || fread(plane + used, 1, count, file) != count) return 0;
                used += count;
            } else {
                int low = fgetc(file), repeat = fgetc(file);
                if (low == EOF || repeat == EOF) return 0;
                size_t back = (size_t)(65536UL - ((unsigned long)command * 256 + (unsigned)low));
                size_t count = (unsigned)repeat + 1;
                if (back > used || count > length - used) return 0;
                /* DOS MOVSB makes each new byte available to the same reference. */
                for (size_t k = 0; k < count; ++k) plane[used + k] = plane[used + k - back];
                used += count;
            }
        }
    }
    return 1;
}

int w2c_loadPackedPicture(W2cPicture *picture, const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    W2cPicture fresh = {0};
    uint8_t header[6];
    int loaded = fread(header, 1, sizeof(header), file) == sizeof(header) &&
        w2c_createPicture(&fresh, (uint16_t)(header[2] | (unsigned)header[3] << 8),
                          (uint16_t)(header[4] | (unsigned)header[5] << 8)) &&
        w2c_decodePicturePlanes(file, &fresh);
    fclose(file);
    if (loaded) {
        w2c_releasePicture(picture);
        *picture = fresh;
    } else w2c_releasePicture(&fresh);
    return loaded;
}

void w2c_copyMapTile(W2cSearchEdition edition, const W2cPicture *sheet, int sx, int sy,
                     W2cPicture *view, int dx, int dy)
{
    sx = sx < 0 ? -1 : sx / 8 * 8;
    dx = dx < 0 ? -1 : dx / 8 * 8;
    if (sx < 0 || dx < 0 || sy < 0 || dy < 0 || sheet->width < 40 || view->width < 40 ||
        sheet->height < 40 || view->height < 40 || (unsigned)sx > sheet->width - 40u ||
        (unsigned)dx > view->width - 40u || (unsigned)sy > sheet->height - 40u ||
        (unsigned)dy > view->height - 40u) return;
    for (int i = 0; i < 4; ++i) {
        size_t from = (size_t)sy * sheet->stride + sx / 8;
        size_t to = (size_t)dy * view->stride + dx / 8;
        for (int row = 0; row < 40; ++row) {
            const uint8_t *src = sheet->planes[i] + from;
            uint8_t *dst = view->planes[i] + to;
            /* The later releases replaced MOVSD with two MOVSW instructions.
             * Each read can see a preceding store during an in-place blit. */
            if (edition == W2C_CLASSIC_102) {
                uint32_t four;
                memcpy(&four, src, sizeof(four));
                memcpy(dst, &four, sizeof(four));
            } else {
                uint16_t word;
                memcpy(&word, src, sizeof(word));
                memcpy(dst, &word, sizeof(word));
                memcpy(&word, src + 2, sizeof(word));
                memcpy(dst + 2, &word, sizeof(word));
            }
            dst[4] = src[4];
            from += sheet->stride;
            to += view->stride;
        }
    }
}

int w2c_readPaletteFile(FILE *file, int16_t components[3][16])
{
    int16_t fresh[3][16];
    for (int i = 0; i < 16; ++i) {
        char row[11];
        int r, g, b;
        if (fread(row, 1, 10, file) != 10) return 0;
        row[10] = 0;
        if (sscanf(row, "%2d %2d %2d", &r, &g, &b) != 3 ||
            (unsigned)r > 99 || (unsigned)g > 99 || (unsigned)b > 99) return 0;
        fresh[0][i] = (int16_t)r;
        fresh[1][i] = (int16_t)g;
        fresh[2][i] = (int16_t)b;
    }
    memcpy(components, fresh, sizeof(fresh));
    return 1;
}

static uint8_t palette_channel(int16_t percent)
{
    return (uint8_t)(((2 * percent + 1) * 8) / 25);
}

int w2c_setGamePalette(const char *install, int terrain, int mode,
                       void (*set_color)(void *, int, uint8_t, uint8_t, uint8_t), void *context)
{
    const char *file_name;
    char path[512], terrain_file[32];
    if (mode == 0) file_name = "STANDARD.PAL";
    else if (mode == 2) file_name = "BLACK.PAL";
    else if (mode == 1) {
        snprintf(terrain_file, sizeof(terrain_file), "TERRAIN%d/WAR2.PAL", terrain);
        file_name = terrain_file;
    } else return 0;
    int length = snprintf(path, sizeof(path), "%s/%s", install, file_name);
    if (length < 0 || (size_t)length >= sizeof(path)) return 0;
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    int16_t components[3][16];
    int ok = w2c_readPaletteFile(file, components);
    fclose(file);
    if (!ok) return 0;
    for (int i = 15; i >= 0; --i) {
        int index = i == 6 ? 20 : i >= 8 ? i + 48 : i;
        set_color(context, index, palette_channel(components[0][i]),
                  palette_channel(components[1][i]), palette_channel(components[2][i]));
    }
    return 1;
}

static void store_color(void *context, int index, uint8_t r, uint8_t g, uint8_t b)
{
    W2cMapPalette *palette = context;
    int slot = index == 20 ? 6 : index >= 56 ? index - 48 : index;
    palette->colors[slot][0] = r;
    palette->colors[slot][1] = g;
    palette->colors[slot][2] = b;
}

int w2c_loadMapPalette(W2cMapPalette *palette, const char *install, int terrain)
{
    return w2c_setGamePalette(install, terrain, 1, store_color, palette);
}

int w2c_loadPaletteFile(const char *path, uint8_t rgb[16][3])
{
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    int16_t components[3][16];
    int ok = w2c_readPaletteFile(file, components);
    fclose(file);
    if (!ok) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) rgb[i][c] = palette_channel(components[c][i]);
    return 1;
}
