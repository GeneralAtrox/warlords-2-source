#ifndef WARLORDS2_CLASSIC_STRATEGIC_PAINT_H
#define WARLORDS2_CLASSIC_STRATEGIC_PAINT_H

#include <stdint.h>

/* What the strategic map's layers share (834b, WARLORD2.EXE 1.02). */
#define STRATEGIC_WORKSPACE 0x31256795u
enum { STRATEGIC_VECTOR_MARKS = 0x48, STRATEGIC_ARMY_MARKS = 0x90, STRATEGIC_ARMY_SIZE = 0xb8 };
enum { STRATEGIC_MAP_WIDTH = 112, STRATEGIC_FRAME_COLOUR = 15 };

/* The bare map of an area, or of whole without one; clears the unseen part first when the map is hidden. */
void w2c_strategicBackground(const uint8_t *area, const uint8_t *whole, const uint8_t *scenario);

/* A sign of picture 9 at a point: it is stored once for every place in a byte, size words on. */
void w2c_strategicSign(const uint8_t *place, const uint8_t *size, int16_t shift, uint32_t target, int16_t x, int16_t y);

/* A frame: two lines across, low one at bottom, and two down. */
void w2c_strategicFrame(int16_t x, int16_t y, int16_t bottom, int16_t right, int16_t width, int16_t height);

#endif
