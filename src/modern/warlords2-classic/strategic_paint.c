#include "strategic_paint.h"
#include "lane7_calls.h"

enum { PICTURE_MAP = 7, HIDDEN_MAP = 0x124 };
#define MAP_PICTURE 0x3125581du
#define MAP_MASK 0x312554e3u
#define SIGN_PICTURE 0x312557a7u
#define SIGN_MASK 0x3125576cu

void w2c_strategicBackground(const uint8_t *area, const uint8_t *whole, const uint8_t *scenario)
{
    int scale = area ? 2 : 1;
    const uint8_t *from = area ? area : whole;
    int16_t x = (int16_t)(scale * l4_word(from, 0)), y = (int16_t)(scale * l4_word(from, 2));
    int16_t width = (int16_t)(scale * l4_word(from, 4)), height = (int16_t)(scale * l4_word(from, 6));
    if (l4_word(scenario, HIDDEN_MAP)) {
        uint64_t points = (uint16_t)x | (uint64_t)(uint16_t)y << 16 | (uint64_t)(uint16_t)width << 32 |
                          (uint64_t)(uint16_t)height << 48;
        W2C_CALL(w2c_l7DitherRect)(STRATEGIC_WORKSPACE, &points, 0);
        W2C_CALL(w2c_l7CopyMasked)(MAP_PICTURE, x, y, width, height, STRATEGIC_WORKSPACE, x, y, MAP_MASK, x, y);
    } else {
        W2C_CALL(w2c_l4CopyRect)(MAP_PICTURE, x, y, width, height, STRATEGIC_WORKSPACE, x, y);
    }
}

void w2c_strategicSign(const uint8_t *place, const uint8_t *size, int16_t shift, uint32_t target, int16_t x, int16_t y)
{
    int16_t width = l4_word(size, 0), height = l4_word(size, 2), from_x = l4_word(place, 0);
    int16_t from_y = (int16_t)(l4_word(place, 2) + shift * height);
    W2C_CALL(w2c_l7CopyMasked)(SIGN_PICTURE, from_x, from_y, width, height, target, x, y, SIGN_MASK, from_x, from_y);
}

void w2c_strategicFrame(int16_t x, int16_t y, int16_t bottom, int16_t right, int16_t width, int16_t height)
{
    W2C_CALL(w2c_l4MenuRule)(STRATEGIC_WORKSPACE, x, y, width, STRATEGIC_FRAME_COLOUR);
    W2C_CALL(w2c_l4MenuRule)(STRATEGIC_WORKSPACE, x, bottom, width, STRATEGIC_FRAME_COLOUR);
    W2C_CALL(w2c_l7MenuPost)(STRATEGIC_WORKSPACE, x, y, height, STRATEGIC_FRAME_COLOUR);
    W2C_CALL(w2c_l7MenuPost)(STRATEGIC_WORKSPACE, right, y, height, STRATEGIC_FRAME_COLOUR);
}
