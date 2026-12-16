#include "army_sprite.h"
#include "lane7_calls.h"
#include <string.h>

enum { PICTURE_NUMBERS = 8, NEUTRAL = 15, NEUTRAL_SET = 8, SIDE_SETS = 0x10, GREY_SET = 0x2a, WORK = 0x42 };
enum { LINES = 4, LINE_STEP = 10, LOWER_HALF = 36, GLYPH = 8, WIDTH = 32, STEP_Y = 30, HEIGHT = 29, PER_ROW = 16 };
enum { WITH_ICONS = 1, LAST_ONLY = 2, ICON_DOWN = 20 };
/* glyphs, from ds:0x2e56: the digits' places in picture 8, then at 0x2eb2 the four icons' and the colon's. */
enum { ICONS = 0x5c, COLON = 0x7c };
#define SIGNS 0x312557e2u
#define SIDE_PICTURE 0x31254f20u
#define SIDE_MASK 0x31254ee5u
#define GREY_PICTURE 0x3125525au
#define GREY_MASK 0x3125521fu
enum { PICTURE_BYTES = 59 };

static void draw_glyph(const uint8_t *glyph, int16_t *x, int16_t y)
{
    W2C_CALL(w2c_l4Part)(PICTURE_NUMBERS, l4_word(glyph, 0), l4_word(glyph, 2), l4_word(glyph, 4), l4_word(glyph, 6), *x, y);
    *x = (int16_t)(*x + GLYPH);
}

static void draw_number(const uint8_t *glyphs, const uint8_t *text, int16_t x, int16_t y)
{
    for (; *text; ++text) draw_glyph(glyphs + 8 * (*text - '0'), &x, y);
}

static void draw_numbers(int16_t x, int16_t y, const int16_t *values, int16_t numbers, const uint8_t *glyphs, uint8_t *work)
{
    for (int i = 0; i < LINES; ++i)
        W2C_CALL(w2c_l4FormatCount)(work + 10 * i, 0x31252f35u + 5 * (uint32_t)i, values[i]);
    if (numbers == LAST_ONLY) {
        draw_number(glyphs, work + 10 * (LINES - 1), x + GLYPH, y + LINE_STEP * (LINES - 1) + LOWER_HALF - 20 - 15);
        return;
    }
    for (int i = 0; i < LINES; ++i) {
        int16_t at = x, down = (int16_t)(y + LINE_STEP * i + (i < LINES / 2 ? 0 : LOWER_HALF));
        draw_glyph(glyphs + ICONS + 8 * i, &at, down);
        draw_glyph(glyphs + COLON, &at, down);
        draw_number(glyphs, work + 10 * i, at, down);
    }
}

static void draw_army(int16_t type, int16_t side, uint32_t target, int16_t x, int16_t y, int16_t grey)
{
    int16_t set = (int16_t)(grey ? GREY_SET : side + SIDE_SETS);
    int16_t from_x = (int16_t)(type % PER_ROW * WIDTH), from_y = (int16_t)(type / PER_ROW * STEP_Y);
    W2C_CALL(w2c_l4LoadPicture)(set);
    W2C_CALL(w2c_l7LockSet)(set);
    W2C_CALL(w2c_l7CopyMasked)(grey ? GREY_PICTURE : SIDE_PICTURE + (uint32_t)(PICTURE_BYTES * side), from_x, from_y, WIDTH,
        HEIGHT, target, x, y, grey ? GREY_MASK : SIDE_MASK, from_x, from_y);
    W2C_CALL(w2c_l7UnlockSet)(set);
}

void w2c_drawArmySprite(int16_t type, int16_t side, int32_t target, int16_t x, int16_t y, int16_t strength, int16_t moves,
    int16_t upkeep, int16_t remaining, int16_t mark, int16_t numbers, int16_t grey, const uint8_t *glyphs, uint8_t *work)
{
    const int16_t values[LINES] = {strength, moves, remaining, upkeep};
    if (side == NEUTRAL) side = NEUTRAL_SET;
    W2C_CALL(w2c_l4LoadPicture)(PICTURE_NUMBERS);
    if (numbers) draw_numbers(x, y, values, numbers, glyphs, work);
    if (numbers == WITH_ICONS) y = (int16_t)(y + ICON_DOWN);
    if (mark) {
        W2C_CALL(w2c_l4LoadPicture)(PICTURE_NUMBERS);
        W2C_CALL(w2c_l4CopyRect)(SIGNS, (mark - 1) * WIDTH, 0, WIDTH, STEP_Y, (uint32_t)target, x, y);
    }
    if (type >= 0) draw_army(type, side, (uint32_t)target, x, y, grey);
    memset(work, 0, WORK);
}
