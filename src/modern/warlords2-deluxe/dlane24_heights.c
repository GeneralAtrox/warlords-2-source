#include "dlane24_remap.h"

/* The heights behind the shaded terrain of the strategic map (Deluxe 2.2.4, segment b538). */

enum { AROUND = 4, RANDOMS = 255, DEFAULT_HEIGHT = 9 };

static void smooth(uint8_t *colors, int16_t x, int16_t y)
{
    const int16_t around = W2D_CALL(w2d_l24_averageHeight)(x, y, AROUND);
    uint8_t *const height = colors + l24_heightAt(x, y);
    *height = (uint8_t)((int16_t)((int8_t)*height + around) / 2);
}

static int is_sloped(const uint8_t *ink)
{
    return ink[L24_INK_KIND] == L24_INK_SLOPES;
}

/* 2.2.4 b538:1a4e: gives every square a height by its terrain and chance, roads lower; then smooths it, adds peaks and
   smooths the terrains with peaks twice more. */
void w2d_setupStrategicHeights(uint8_t *colors, const uint8_t *map, const uint8_t *seen)
{
    int8_t random[RANDOMS];
    int16_t next = 0;
    for (int16_t i = 0; i < RANDOMS; ++i)
        random[i] = (int8_t)W2D_CALL(w2d_l24_dice)(1, 5, -1);
    for (int16_t y = 0; y < L24_MAP_H; ++y) {
        for (int16_t x = 0; x < L24_MAP_W; ++x)
            colors[l24_heightAt(x, y)] = DEFAULT_HEIGHT;
    }
    for (int16_t y = 0; y < L24_MAP_H; ++y) {
        for (int16_t x = 0; x < L24_MAP_W; ++x) {
            const uint8_t *const ink = l24_ink(colors, l24_rd16(colors, 2 * map[l24_square(x, y)]));
            uint8_t *const height = colors + l24_heightAt(x, y);
            if (is_sloped(ink)) {
                const int16_t more = (int16_t)(l24_rd16(ink, L24_INK_PEAKS) ? 4 * random[next] : random[next]);
                *height = (uint8_t)(ink[L24_INK_HEIGHT] + more);
                next = (int16_t)((next + 1) % RANDOMS);
            }
            if (seen[y * L24_MAP_W + x] & L24_ROAD)
                *height = (uint8_t)((int8_t)*height * 2 / 3);
        }
    }
    for (int16_t y = 0; y < L24_MAP_H; y += 2) {
        for (int16_t x = 0; x < L24_MAP_W; x += 2) {
            if (is_sloped(l24_ink(colors, l24_rd16(colors, 2 * map[l24_square(x, y)]))))
                smooth(colors, x, y);
        }
    }
    for (int16_t y = 0; y < L24_MAP_H; ++y) {
        for (int16_t x = 0; x < L24_MAP_W; ++x) {
            const uint8_t *const ink = l24_ink(colors, l24_rd16(colors, 2 * map[l24_square(x, y)]));
            uint8_t *const height = colors + l24_heightAt(x, y);
            if (!is_sloped(ink) || l24_rd16(ink, L24_INK_PEAKS) == 0 || (int8_t)*height < l24_rd16(ink, L24_INK_HEIGHT))
                continue;
            const int16_t chance = random[next];
            next = (int16_t)((next + 1) % RANDOMS);
            if (l24_rd16(ink, L24_INK_PEAKS) > chance)
                *height = (uint8_t)((int8_t)*height * 3 / 2);
            if (seen[y * L24_MAP_W + x] & L24_ROAD)
                *height = (uint8_t)((int8_t)*height / 2);
        }
    }
    for (int16_t turn = 0; turn < 2; ++turn) {
        for (int16_t y = 0; y < L24_MAP_H; ++y) {
            for (int16_t x = 0; x < L24_MAP_W; ++x) {
                const uint8_t *const ink = l24_ink(colors, l24_rd16(colors, 2 * map[l24_square(x, y)]));
                if (is_sloped(ink) && l24_rd16(ink, L24_INK_PEAKS))
                    smooth(colors, x, y);
            }
        }
    }
}

/* 2.2.4 b538:1e9d: the average height of a square's neighbours: of its upper left (0), upper right (1), lower left (2)
   or lower right (3) corner, or all eight (4). A square with none on the map has its own height. dx and dy are
   ds:0x2e86 and 0x2e96. */
int16_t w2d_averageStrategicHeight(int16_t x, int16_t y, int16_t part, const uint8_t *colors, const uint8_t *dx,
    const uint8_t *dy)
{
    static const uint8_t corners[AROUND][3] = { { 6, 7, 0 }, { 2, 0, 1 }, { 4, 5, 6 }, { 2, 3, 4 } };
    int16_t sum = 0, count = 0;
    for (int16_t i = 0; i < (part == AROUND ? 8 : 3); ++i) {
        const int16_t k = (int16_t)(part == AROUND ? i : corners[part][i]);
        const int16_t nx = (int16_t)(x + l24_rd16(dx, 2 * k)), ny = (int16_t)(y + l24_rd16(dy, 2 * k));
        if (nx < 0 || ny < 0 || nx >= L24_MAP_W || ny >= L24_MAP_H)
            continue;
        sum = (int16_t)(sum + (int8_t)colors[l24_heightAt(nx, ny)]);
        ++count;
    }
    return count ? (int16_t)(sum / count) : (int8_t)colors[l24_heightAt(x, y)];
}

/* 2.2.4 b538:1fc4: the colour (0 to 6) of one of a square's four pixels by the slope there: from the corner to the
   square for the upper two, from the square to the corner for the lower two. */
int16_t w2d_strategicSlopeColor(int16_t x, int16_t y, int16_t pixel, const uint8_t *colors)
{
    static const int8_t limits[] = { -6, -3, -1, 0, 2, 5 };
    const int16_t corner = W2D_CALL(w2d_l24_averageHeight)(x, y, pixel), here = (int8_t)colors[l24_heightAt(x, y)];
    const int16_t slope = (int16_t)(pixel < 2 ? here - corner : corner - here);
    int16_t color = 0;
    while (color < 6 && slope > limits[color])
        ++color;
    return color;
}
