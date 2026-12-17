#ifndef WARLORDS2_COMMON_SCREEN_INTERNAL_H
#define WARLORDS2_COMMON_SCREEN_INTERNAL_H

/* Shared by w2_screen.c (window, clock, picture) and w2_screen_media.c
 * (input queue, samples, bitmaps). Not part of the public interface. */

#include "w2_screen.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

enum { W2_EVENT_QUEUE = 256 };

typedef struct {
    W2Event event;
    double at;
} W2QueuedEvent;

struct W2Screen {
    uint8_t pixels[W2_SCREEN_WIDTH * W2_SCREEN_HEIGHT];
    uint8_t palette[256][3];
    int colors;
    int headless;
    double virtual_ms;
    W2QueuedEvent events[W2_EVENT_QUEUE];
    int event_count;
    int mouse_x, mouse_y, buttons;
    int closed;
    uint8_t *wave;
#ifdef _WIN32
    HWND window;
    LARGE_INTEGER start, frequency;
    struct {
        BITMAPINFOHEADER header;
        RGBQUAD colors[256];
    } bitmap;
#endif
};

void w2_screenPush(W2Screen *screen, const W2Event *event, double at);
void w2_screenPump(W2Screen *screen);

#endif
