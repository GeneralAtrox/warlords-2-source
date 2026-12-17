#include "dlane19_b.h"

/* The decimal number drawer of Deluxe 2.2.4 segment a7c3. Its character drawer a7c3:00b5 is an empty stub in this
   build, so the number never shows. */

enum { DIGITS = 5, FIRST_DIVISOR = 10000, SPACE = 0x20 };

/* 2.2.4 a7c3:000a: value as five decimal digits, the last `width` of them drawn one cell apart from x. A zero
   before the first non-zero digit is drawn as a space, except the last digit. */
void w2d_drawNumberDigits(int16_t x, int16_t y, uint16_t value, int16_t width, int16_t a, int16_t b)
{
    uint8_t digits[DIGITS];
    uint16_t divisor = FIRST_DIVISOR;
    uint16_t rest = value;
    uint16_t at;
    int16_t offset = 0;
    int16_t started = 0;

    for (at = 0; at < DIGITS; at++) {
        uint16_t quotient = (uint16_t)(rest / divisor);
        digits[at] = (uint8_t)(quotient + '0');
        rest = (uint16_t)(rest - quotient * divisor);
        divisor = (uint16_t)(divisor / 10);
    }
    for (at = (uint16_t)(DIGITS - width); at < DIGITS; at++, offset++) {
        if (at != DIGITS - 1 && digits[at] == '0' && !started) {
            W2D_CALL(w2d_l19_b_drawNumberChar)((int16_t)(x + offset), y, SPACE, a, b);
        } else {
            W2D_CALL(w2d_l19_b_drawNumberChar)((int16_t)(x + offset), y, digits[at], a, b);
            started = 1;
        }
    }
}

/* 2.2.4 a7c3:00b5: the character drawer is empty. */
void w2d_drawNumberChar(void)
{
}

/* 2.2.4 a7c3:00ba: empty, no callers. */
void w2d_emptyA7c300ba(void)
{
}

/* 2.2.4 a7c3:00bf: empty, called by the computer hero objective (6c6e:11ce). */
void w2d_emptyA7c300bf(void)
{
}
