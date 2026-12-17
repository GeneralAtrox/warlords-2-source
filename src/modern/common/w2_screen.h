#ifndef WARLORDS2_COMMON_SCREEN_H
#define WARLORDS2_COMMON_SCREEN_H

/* The platform layer shared by Classic and Deluxe: one 640 by 480 screen of
 * 16 or 256 palette colours, the keyboard and mouse, a millisecond clock and sample
 * playback.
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

/* Keys are DOS BIOS codes: a character (Esc 27, Enter 13, Ctrl+Q 17), or
 * 0x100 | scan code for keys without one (F1 0x13b, Ins 0x152, arrows 0x148,
 * 0x14b, 0x14d, 0x150, Alt+F 0x121 and every other Alt+letter). */
enum {
    W2_KEY_F1 = 0x13b, W2_KEY_INSERT = 0x152, W2_KEY_UP = 0x148, W2_KEY_LEFT = 0x14b,
    W2_KEY_RIGHT = 0x14d, W2_KEY_DOWN = 0x150
};

typedef enum {
    W2_EVENT_NONE = 0,
    W2_EVENT_LEFT_DOWN = 1,     /* the original's event numbers 1 to 4 */
    W2_EVENT_LEFT_UP = 2,
    W2_EVENT_RIGHT_DOWN = 3,
    W2_EVENT_RIGHT_UP = 4,
    W2_EVENT_MOVE = 5,
    W2_EVENT_KEY = 7,
    W2_EVENT_CLOSED = 8
} W2EventType;

typedef struct {
    W2EventType type;
    int key;
    int x, y;                   /* mouse position in the 640 by 480 picture */
} W2Event;

typedef struct W2Screen W2Screen;

W2Screen *w2_screenOpen(const char *title, int headless);
void w2_screenClose(W2Screen *screen);
int w2_screenHeadless(const W2Screen *screen);

/* One byte per pixel, row by row. Classic starts with a 16-entry palette. */
uint8_t *w2_screenPixels(W2Screen *screen);

/* Components are VGA DAC values, 0 to 63. */
void w2_screenSetColor(W2Screen *screen, int index, uint8_t r, uint8_t g, uint8_t b);
void w2_screenSetPalette(W2Screen *screen, const uint8_t rgb[16][3]);
void w2_screenSetPalette256(W2Screen *screen, const uint8_t rgb[256][3]);
void w2_screenPresent(W2Screen *screen);

/* Returns the next typed key, W2_KEY_NONE when none is waiting, or
 * W2_KEY_CLOSED; mouse events on the way are used up. Headless runs read
 * input only from the queue functions. */
int w2_screenNextKey(W2Screen *screen);
void w2_screenQueueKey(W2Screen *screen, int key, double at_ms);

/* The next key or mouse event, or W2_EVENT_NONE. The mouse state below
 * follows the events as they are taken. */
W2EventType w2_screenNextEvent(W2Screen *screen, W2Event *event);
void w2_screenQueueEvent(W2Screen *screen, const W2Event *event, double at_ms);
/* Position in 640 by 480 space; buttons bit 0 left, bit 1 right. */
void w2_screenMouse(const W2Screen *screen, int *x, int *y, int *buttons);

/* Milliseconds since the screen opened. Headless time moves only in waits. */
double w2_screenMillis(W2Screen *screen);
void w2_screenWaitUntil(W2Screen *screen, double ms);

/* Unsigned 8-bit mono samples. The data must stay valid while it plays. */
int w2_screenPlaySample(W2Screen *screen, const uint8_t *samples, size_t count, int rate);
void w2_screenStopSample(W2Screen *screen);

/* Writes an indexed BMP, 4 bits for Classic and 8 for Deluxe. */
int w2_screenSaveBitmap(W2Screen *screen, const char *path);

#endif
