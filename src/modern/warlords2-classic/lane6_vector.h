#ifndef WARLORDS2_CLASSIC_LANE6_VECTOR_H
#define WARLORDS2_CLASSIC_LANE6_VECTOR_H

#include <stdint.h>

/* The city dialog's vectoring buttons, map click and prompt (7087, WARLORD2.EXE 1.02) in block form; state and cities as in lane6_city.h.
 * state+0xe is the vectoring step: 0 none, 1 choosing the target, 2 choosing the cities that go there. */

/* 7087:0638: Draws the vectoring prompt: the first or the second line, for the step it is in. */
void w2c_drawVectoringPromptText(int16_t second, const uint8_t *state);
/* 7087:050e: The vectoring buttons: step on, go back to choosing, or switch between the city's own and all vectors. */
void w2c_handleVectorModeButton(int16_t button, uint8_t *state);
/* 7087:072e: A click on the vectoring map: sets the destination, or points the chosen cities at the nearest city, and
 * shows the dialog again. */
void w2c_handleVectorMapClick(int16_t x, int16_t y, int16_t button, uint8_t *state, uint8_t *cities,
    const uint8_t *keyboard);

#endif
