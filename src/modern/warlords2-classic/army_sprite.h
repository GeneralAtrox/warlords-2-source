#ifndef WARLORDS2_CLASSIC_ARMY_SPRITE_H
#define WARLORDS2_CLASSIC_ARMY_SPRITE_H

#include <stdint.h>

/* An army's picture with its numbers (8611:08be, WARLORD2.EXE 1.02). */

/* 8611:08be: An army's picture in its side's colours, or in grey, on the picture target; mark is the sign behind it;
 * numbers 1 puts four icons and their numbers round it, 2 only the last number in its corner. No picture
 * for a negative type. */
void w2c_drawArmySprite(int16_t type, int16_t side, int32_t target, int16_t x, int16_t y, int16_t strength,
    int16_t moves, int16_t upkeep, int16_t remaining, int16_t mark, int16_t numbers, int16_t grey,
    const uint8_t *glyphs, uint8_t *work);

#endif
