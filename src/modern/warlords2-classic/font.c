#include "font.h"
#include "map_picture.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void w2c_freeFont(W2cFont *font)
{
    free(font->pixels);
    memset(font, 0, sizeof(*font));
}

static int read_info(W2cFont *font, const char *path, int *rows)
{
    uint8_t d[512];
    int variants;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(d, 1, sizeof(d), f);
    fclose(f);
    if (n < 11) return 0;
    font->count = d[0];
    font->first = d[1];
    font->sheet_width = d[2] << 8 | d[3];
    font->height = d[4];
    *rows = d[7] << 8 | d[8];
    if (!font->count || font->count > W2C_FONT_GLYPHS || n < 11 + 2 * (size_t)font->count) return 0;
    memcpy(font->width, d + 11, (size_t)font->count);
    memcpy(font->advance, d + 11 + font->count, (size_t)font->count);
    variants = d[9] << 8 | d[10];
    if (variants > W2C_FONT_VARIANTS) variants = W2C_FONT_VARIANTS;
    for (int v = 0; v < variants && n >= 11 + 2 * (size_t)font->count + 6 * (size_t)(v + 1); ++v) {
        const uint8_t *p = d + 11 + 2 * font->count + 6 * v;
        for (int k = 0; k < 3; ++k) font->colors[v][k] = (uint16_t)(p[2 * k] << 8 | p[2 * k + 1]);
        font->variants = v + 1;
    }
    return font->variants > 0;
}

int w2c_loadFont(W2cFont *font, const char *install, const char *name)
{
    char path[600];
    int rows = 0;
    memset(font, 0, sizeof(*font));
    snprintf(path, sizeof(path), "%s/%s.FIN", install, name);
    if (!read_info(font, path, &rows)) return 0;
    W2cPicture sheet = {0};
    snprintf(path, sizeof(path), "%s/%s.FNT", install, name);
    if (!w2c_loadPackedPicture(&sheet, path) || sheet.width != font->sheet_width ||
        sheet.height < font->height * rows) {
        w2c_releasePicture(&sheet);
        return 0;
    }
    /* Keep every variant the sheet stores (CHANCE36 stores one of two). */
    font->variant_height = font->height * rows;
    if (font->variants > sheet.height / font->variant_height)
        font->variants = sheet.height / font->variant_height;
    int all = font->variant_height * font->variants, h = font->variant_height;
    font->pixels = malloc((size_t)sheet.width * all);
    if (!font->pixels) {
        w2c_freeFont(font);
        w2c_releasePicture(&sheet);
        return 0;
    }
    for (int y = 0; y < all; ++y)
        for (int x = 0; x < sheet.width; ++x) {
            size_t at = (size_t)y * sheet.stride + (size_t)x / 8;
            int v = 0;
            for (int p = 0; p < 4; ++p) v |= ((sheet.planes[p][at] >> (7 - x % 8)) & 1) << p;
            font->pixels[(size_t)y * sheet.width + x] = (uint8_t)v;
        }
    w2c_releasePicture(&sheet);
    /* 0x9bc3: cells rounded up to 8 pixels, a new row when the sheet is full. */
    int x = 0, y = 0;
    for (int i = 0; i < font->count; ++i) {
        int cell = (font->width[i] + 7) / 8 * 8;
        if (x + cell > font->sheet_width) {
            x = 0;
            y += font->height;
        }
        font->x[i] = (int16_t)x;
        font->y[i] = (int16_t)y;
        x += cell;
    }
    if (y + font->height > h) {
        w2c_freeFont(font);
        return 0;
    }
    return 1;
}

static void recolor(W2cFont *font, int from, int to)
{
    size_t n = (size_t)font->variant_height * font->sheet_width;
    uint8_t *last = font->pixels + (size_t)(font->variants - 1) * n;
    for (size_t i = 0; i < n; ++i)
        if (font->pixels[i] == from) last[i] = (uint8_t)to;
}

void w2c_fontColors(W2cFont *font, int body, int edge, int key)
{
    int want[3] = {body, edge, key};
    for (int v = 0; v < font->variants; ++v)
        if (font->colors[v][0] == body && font->colors[v][1] == edge && font->colors[v][2] == key) {
            font->current = v;
            return;
        }
    int last = font->variants - 1;
    for (int k = 0; k < 3; ++k)
        if (font->colors[last][k] != want[k]) {
            font->colors[last][k] = (uint16_t)want[k];
            recolor(font, font->colors[0][k], want[k]);
        }
    font->current = last;
}

/* 0xa4e2: characters outside the font draw as its first glyph (space). */
static int glyph(const W2cFont *font, char c)
{
    int i = (signed char)c - font->first;
    return i < 0 || i >= font->count ? 0 : i;
}

int w2c_textWidth(const W2cFont *font, const char *text, int length)
{
    int w = 0;
    for (int i = 0; i < length; ++i) w += font->advance[glyph(font, text[i])];
    return w;
}

int w2c_drawText(const W2cFont *font, uint8_t *pixels, int width, int height, int x, int y,
                 const char *text, int length)
{
    for (int n = 0; n < length; ++n) {
        int i = glyph(font, text[n]);
        for (int r = 0; r < font->height; ++r) {
            int yy = y + r;
            if (yy < 0 || yy >= height) continue;
            size_t at = (size_t)(font->current * font->variant_height + font->y[i] + r) * font->sheet_width +
                        (size_t)font->x[i];
            /* The key is tested on the variant as it is now: a recoloured
             * variant takes its pixels from the first, fringe included. */
            const uint8_t *src = font->pixels + at;
            int key = font->colors[font->current][2];
            for (int k = 0; k < font->width[i]; ++k) {
                int xx = x + k;
                if (src[k] != key && xx >= 0 && xx < width) pixels[(size_t)yy * width + xx] = src[k];
            }
        }
        x += font->advance[i];
    }
    return x;
}

static int three_digits(const char *p)
{
    for (int i = 0; i < 3; ++i)
        if (p[i] < '0' || p[i] > '9') return -1;
    return (p[0] - '0') * 100 + (p[1] - '0') * 10 + (p[2] - '0');
}

int w2c_drawTextPage(const char *path, const W2cFont *heading, const W2cFont *text,
                     uint8_t *pixels, int width, int height, int ox, int oy)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char page[8192];
    size_t n = fread(page, 1, sizeof(page) - 1, f);
    fclose(f);
    page[n] = 0;
    const W2cFont *font = text;
    for (const char *p = page; (p = strchr(p, '#')) != NULL;) {
        char command = p[1];
        p += 2;
        if (command == 'E') break;
        if (command == 'H') font = heading;
        else if (command == 'T') font = text;
        else if (command == 'C' || command == 'L' || command == 'R') {
            /* (xxx,yyy)|text| with exactly three digits each. */
            if (p[0] != '(' || p[4] != ',' || p[8] != ')' || p[9] != '|') continue;
            int x = three_digits(p + 1), y = three_digits(p + 5);
            const char *start = p + 10, *end = strchr(start, '|');
            if (x < 0 || y < 0 || !end) continue;
            int length = (int)(end - start), w = w2c_textWidth(font, start, length);
            x += ox;
            if (command == 'C') x -= w >> 1;
            else if (command == 'R') x -= w;
            w2c_drawText(font, pixels, width, height, x, y + oy, start, length);
            p = end + 1;
        }
    }
    return 1;
}
