#include "map_pictures.h"
#include "picture.h"
#include "scenario.h"
#include <stdlib.h>
#include <string.h>

static unsigned read16(const uint8_t *p)
{
    return p[0] | ((unsigned)p[1] << 8);
}

static uint32_t read32(const uint8_t *p)
{
    return read16(p) | ((uint32_t)read16(p + 2) << 16);
}

/* All offsets in the directory are relative to the beginning of their own
 * group. Check both enclosing sizes before seeking to a child. */
static int read_palette(FILE *file, uint16_t id, W2DDisplayPalette *out)
{
    if (!file || fseek(file, 0, SEEK_END)) return 0;
    long length = ftell(file);
    for (long pos = 0; pos >= 0 && length - pos >= 128;) {
        uint8_t header[128], entry[12];
        if (fseek(file, pos, SEEK_SET) || fread(header, 1, 128, file) != 128) return 0;
        pos += 128;
        uint32_t size = read32(header + 16);
        if (size > (uint32_t)(length - pos)) return 0;
        if (memcmp(header, "PALT.RES", 9) == 0) {
            if (size < 12 || fread(entry, 1, 12, file) != 12 || read16(entry) != 10) return 0;
            uint32_t start = read32(entry + 4), group = read32(entry + 8);
            if (start > size || group > size - start || group < 96) return 0;
            long base = pos + (long)start;
            if (fseek(file, base, SEEK_SET) || fread(header, 1, 96, file) != 96) return 0;
            unsigned count = read16(header + 4);
            if (count > (group - 96) / 12) return 0;
            for (unsigned i = 0; i < count; ++i) {
                if (fread(entry, 1, 12, file) != 12) return 0;
                if (read16(entry) != 10 || read16(entry + 2) != id) continue;
                uint32_t offset = read32(entry + 4);
                uint32_t bytes = read32(entry + 8);
                if (offset < 96u + 12ul * count || offset > group ||
                    bytes != sizeof(*out) + 2 || bytes > group - offset) return 0;
                if (fseek(file, base + (long)offset, SEEK_SET) || fread(entry, 1, 2, file) != 2) return 0;
                return read16(entry) == id && fread(out, 1, sizeof(*out), file) == sizeof(*out);
            }
            return 0;
        }
        pos += (long)size;
    }
    return 0;
}

int16_t w2d_xSetPal(FILE *archive, int16_t id, W2DDisplayPalette *palette)
{
    W2DDisplayPalette next;
    if (!read_palette(archive, (uint16_t)id, &next)) return 25;
    *palette = next;
    return 0;
}

int16_t w2d_loadGamePalette(const char *install, int16_t id, W2DDisplayPalette *palette)
{
    FILE *file = w2d_openGameAsset(install, "DATA", "", "W2", ".FGI");
    if (!file) return 25;
    int16_t result = w2d_xSetPal(file, id, palette);
    fclose(file);
    return result;
}

void w2d_drawMapArmyStack(const W2DMapPainter *p, int16_t dest, int16_t side, int16_t unit,
                          int16_t count, int16_t col, int16_t row)
{
    static const int16_t badge_y[4] = {29, 38, 47, 56};
    if (count < 1) return;
    int16_t x = col * 40, y = row * 40;
    int16_t sheet = 122 + (side == 15 ? 8 : side);
    if (dest == 0) {
        p->fill(p->context, dest, x + 1, y, x + 1, y + 39, 102);
        p->fill(p->context, dest, x, y, x, y + 39, 99);
        p->fill(p->context, dest, x + 2, y, x + 2, y + 39, 99);
    } else {
        for (int16_t i = 0; i < 3; ++i)
            p->fill(p->context, dest, x + i, y, x + i, y + 40, i == 1 ? 102 : 99);
    }
    p->overlay(p->context, sheet, (unit % 16) * 32, (unit / 16) * 30, 32, 29, dest, x + 8, y + 7);
    if (count > 4) {
        p->overlay(p->context, sheet, 464, badge_y[0], 48, 8, dest, x - 2, y + 8);
        count -= 4;
    }
    p->overlay(p->context, sheet, 464, badge_y[count >= 4 ? 3 : count - 1], 48, 8, dest, x - 2, y);
}

static void blit(W2DMapPictures *bank, int source, int sx, int sy, int w, int h,
                 int destination, int dx, int dy, int transparent)
{
    if ((unsigned)source >= 167 || (unsigned)destination >= 167 || w <= 0 || h <= 0) return;
    const W2DIndexedPicture *from = &bank->pictures[source];
    W2DIndexedPicture *to = &bank->pictures[destination];
    if (!from->pixels || !to->pixels || sx < 0 || sy < 0 ||
        sx > from->width - w || sy > from->height - h) return;
    long length = (long)to->width * to->height;
    for (int row = 0; row < h; ++row) {
        const uint8_t *src = from->pixels + (size_t)(sy + row) * from->width + sx;
        long at = (long)(dy + row) * to->width + dx;
        int begin = at < 0 ? (int)(-at < w ? -at : w) : 0;
        int end = at >= length ? 0 : length - at < w ? (int)(length - at) : w;
        if (begin >= end) continue;
        /* SAGE's offscreen masked blit walks a linear picture bank. A badge
         * two pixels left of its tile can touch the end of the previous row. */
        uint8_t *dst = to->pixels + (size_t)(at + begin);
        if (transparent) {
            for (int i = begin; i < end; ++i, ++dst)
                if (src[i]) *dst = src[i];
        } else {
            memcpy(dst, src + begin, (size_t)(end - begin));
        }
    }
}

static void copy_picture(void *ctx, int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h,
                         int16_t dest, int16_t x, int16_t y)
{
    blit(ctx, src, sx, sy, w, h, dest, x, y, 0);
}

static void overlay_picture(void *ctx, int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h,
                            int16_t dest, int16_t x, int16_t y)
{
    blit(ctx, src, sx, sy, w, h, dest, x, y, 1);
}

static void fill_picture(void *ctx, int16_t id, int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t color)
{
    W2DMapPictures *bank = ctx;
    if ((unsigned)id >= 167) return;
    W2DIndexedPicture *p = &bank->pictures[id];
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= p->width) x2 = p->width - 1;
    if (y2 >= p->height) y2 = p->height - 1;
    if (!p->pixels || x1 > x2) return;
    for (int y = y1; y <= y2; ++y)
        memset(p->pixels + (size_t)y * p->width + x1, color, x2 - x1 + 1);
}

static void paint_army(void *ctx, int16_t dest, int16_t side, int16_t unit, int16_t count, int16_t col, int16_t row)
{
    W2DMapPainter painter = w2d_mapPicturePainter(ctx);
    w2d_drawMapArmyStack(&painter, dest, side, unit, count, col, row);
}

W2DMapPainter w2d_mapPicturePainter(W2DMapPictures *pictures)
{
    W2DMapPainter p = {NULL, copy_picture, overlay_picture, fill_picture, paint_army};
    p.context = pictures;
    return p;
}

static void composite_cities(W2DMapPictures *pictures)
{
    static const int cells[] = {14, 14, 4, 4, 16, 16};
    for (int16_t strip = 0; strip < 6; ++strip)
        for (int16_t x = 0; x < cells[strip]; ++x)
            copy_picture(pictures, 133, 600, 0, 40, 40, 138 + strip, 40*x, 0);
    for (int16_t row = 0; row < 2; ++row)
        overlay_picture(pictures, 166, 0, 40*row, 80, 40, 138 + row, 0, 0);
    for (int16_t part = 0; part < 4; ++part)
        for (int16_t row = 0; row < 2; ++row)
            overlay_picture(pictures, 164, 160*part, 40*row, 160, 40,
                            (part == 3 ? 140 : 138) + row, part == 3 ? 0 : 80 + 160*part, 0);
    for (int16_t part = 0; part < 4; ++part)
        for (int16_t row = 0; row < 2; ++row)
            overlay_picture(pictures, 165, 160*part, 40*row, 160, 40, 142 + row, 160*part, 0);
    for (int16_t side = 0; side < 8; ++side)
        copy_picture(pictures, 166, 80 + 40*(side % 4), 40*(side / 4), 40, 40, 145, 192 + 48*side, 0);
}

void w2d_freeMapPictures(W2DMapPictures *bank)
{
    for (unsigned i = 0; i < 167; ++i) free(bank->pictures[i].pixels);
    memset(bank, 0, sizeof(*bank));
}

static int open_picture(W2DMapPictures *bank, int id, int width, int height, FILE *file)
{
    W2DIndexedPicture *picture = &bank->pictures[id];
    size_t size = (size_t)width * height;
    uint8_t *pixels = (uint8_t *)calloc(size, 1);
    int ok = pixels != NULL;
    if (file) {
        ok = ok && w2d_fg_readpcx(file, pixels, size, (uint16_t)width, (uint16_t)height) == 0;
        fclose(file);
    }
    if (ok) {
        free(picture->pixels);
        picture->pixels = pixels;
        picture->width = (int16_t)width;
        picture->height = (int16_t)height;
    } else free(pixels);
    return ok;
}

static int load_sheet(W2DMapPictures *bank, const char *install, int id, int width, int height,
                      const char *group, const char *dir, const char *name)
{
    FILE *file = w2d_openGameAsset(install, group, dir, name, ".PCX");
    return file && open_picture(bank, id, width, height, file);
}

int w2d_rebuildCityPictures(W2DMapPictures *bank, const char *install,
                            const char *terrain, const char *city)
{
    char default_city[9] = "", normalized[9], name[12];
    if (!w2d_assetDirectoryName(normalized, city, strlen(city))) return 0;
    if (w2d_readAssetSetName(w2d_openGameAsset(install, "TERRAIN", terrain, "CITYNAME", ".DAT"), default_city, 8) &&
        strcmp(default_city, normalized) == 0) return 1;
    for (int i = 0; i < 3; ++i) {
        sprintf(name, "%s%d", normalized, i);
        if (!load_sheet(bank, install, 164 + i, 640, 80, "CITY", normalized, name)) return 0;
    }
    composite_cities(bank);
    return 1;
}

int w2d_loadMapPictures(W2DMapPictures *bank, const char *install, const char *scenario,
                        const char *terrain, const char *army)
{
    char name[12], city[9];
    if (strlen(army) > 8 || strlen(terrain) > 8 || strlen(scenario) > 8) return 0;
    if (w2d_loadGamePalette(install, 1, &bank->palette) ||
        !load_sheet(bank, install, 112, 336, 82, "PICTS", "", "HIDDEN")) goto failed;
    for (int i = 0; i < 10; ++i) {
        sprintf(name, "%s%c", army, i == 9 ? 'S' : '0' + i);
        if (!load_sheet(bank, install, 122 + i, 512, 64, "ARMY", army, name)) goto failed;
    }
    for (int i = 0; i < 14; ++i) {
        if (i < 12) sprintf(name, "SCEN%02d", i);
        else sprintf(name, "ROAD%d", i - 12);
        if (!load_sheet(bank, install, 132 + i, 640, 40, "TERRAIN", terrain, name)) goto failed;
    }
    for (int i = 146; i <= 154; ++i)
        if (!open_picture(bank, i, 360, 40, NULL)) goto failed;

    FILE *file = w2d_openGameAsset(install, "SCENARIO", scenario, "CITYNAME", ".DAT");
    if (!file) file = w2d_openGameAsset(install, "TERRAIN", terrain, "CITYNAME", ".DAT");
    if (!w2d_readAssetSetName(file, city, 8)) city[0] = 0;
    file = city[0] ? w2d_openGameAsset(install, "CITY", city, city, ".CIT") : NULL;
    if (file) fclose(file);
    else strcpy(city, "ERYTHEA");
    if (!w2d_rebuildCityPictures(bank, install, terrain, city)) goto failed;
    return 1;
failed:
    w2d_freeMapPictures(bank);
    return 0;
}
