#ifndef WARLORDS2_COMMON_SCREEN_H
#define WARLORDS2_COMMON_SCREEN_H

/* The platform layer shared by Classic and Deluxe: one 640 by 480 screen of
 * 16 palette colours, the keyboard, a millisecond clock and sample playback.
 * The window keeps the 4:3 picture whole at any window shape. Headless mode
 * draws nothing on the desktop and runs on a virtual clock, so a run with the
 * same input always gives the same frames. */

#include <stddef.h>
#include <stdint.h>

enum { W2_SCREEN_WIDTH = 640, W2_SCREEN_HEIGHT = 480 };

enum {
    W2_KEY_NONE = 0,
    W2_KEY_CLOSED = -1 /* The window was closed. */
};

typedef struct W2Screen W2Screen;

W2Screen *w2_screenOpen(const char *title, int headless);
void w2_screenClose(W2Screen *screen);
int w2_screenHeadless(const W2Screen *screen);

/* One byte per pixel, values 0 to 15, row by row. */
uint8_t *w2_screenPixels(W2Screen *screen);

/* Components are VGA DAC values, 0 to 63. */
void w2_screenSetColor(W2Screen *screen, int index, uint8_t r, uint8_t g, uint8_t b);
void w2_screenSetPalette(W2Screen *screen, const uint8_t rgb[16][3]);
void w2_screenPresent(W2Screen *screen);

/* Returns the next typed character (Space 32, Enter 13, Esc 27 and so on),
 * W2_KEY_NONE when none is waiting, or W2_KEY_CLOSED. Headless runs read
 * keys only from w2_screenQueueKey. */
int w2_screenNextKey(W2Screen *screen);
void w2_screenQueueKey(W2Screen *screen, int key, double at_ms);

/* Milliseconds since the screen opened. Headless time moves only in waits. */
double w2_screenMillis(W2Screen *screen);
void w2_screenWaitUntil(W2Screen *screen, double ms);

/* Unsigned 8-bit mono samples. The data must stay valid while it plays. */
int w2_screenPlaySample(W2Screen *screen, const uint8_t *samples, size_t count, int rate);
void w2_screenStopSample(W2Screen *screen);

/* Writes the current frame as a 4-bit BMP (for checks against the original). */
int w2_screenSaveBitmap(W2Screen *screen, const char *path);

#endif
