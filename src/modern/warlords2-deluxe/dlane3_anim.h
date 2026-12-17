#ifndef W2D_DLANE3_ANIM_H
#define W2D_DLANE3_ANIM_H

#include <stdint.h>

/* The map cursor's animation and the ambient animations (7cd3, W2.EXE 2.2.4), as Classic's 177b.
 * anim is ds:0x1210: kind, frame, x and y, then the tick counter.
 * army is the far pointer at ds:0x804c, the army that is drawn. */

/* 7cd3:000b: The animation tick counter back to 0. */
void w2d_resetMapAnimCounter(uint8_t *ticks);
/* 7cd3:0016: Starts the cursor animation on a square. */
void w2d_startMapCursorAnim(int16_t x, int16_t y, int16_t kind, int16_t frame, uint8_t *anim);
/* 7cd3:0033: Stops the cursor animation and redraws its square. */
void w2d_stopMapCursorAnim(uint8_t *anim);
/* 7cd3:0055: While the cursor animation runs: draws the army on its square four times. */
void w2d_blinkMapCursorArmy(const uint8_t *anim, const uint8_t *army, const uint8_t *state);
/* 7cd3:0076: With any registered, all five tables of 21 words cleared and the count 0. */
void w2d_clearAmbientMapAnims(uint8_t *count, uint8_t *tables);
/* 7cd3:00c0: One more ambient animation, its phase rolled 1d3-1; up to 22, and the 22nd's entries land on the next
 * tables' first words. */
void w2d_registerAmbientMapAnim(int16_t x, int16_t y, int16_t kind, int16_t delay, uint8_t *count, uint8_t *tables);
/* 7cd3:011e: Draws the army on the cursor's square of the map view, when that is on view: a boat when it sails, a
 * hero by its kind. The original does not use its argument. */
void w2d_drawMapCursorArmy(const uint8_t *anim, const uint8_t *army, const uint8_t *state);
/* 7cd3:0200: Draws the army on a 40-pixel square of the view, shaded when shade is not 0. */
void w2d_drawArmyOnPanel(int16_t shade, int16_t x, int16_t y, const uint8_t *army, const uint8_t *state);

#endif
