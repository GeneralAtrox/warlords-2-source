#include "w2_screen_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The input queue, sample playback and bitmap writing of w2_screen.h. */

void w2_screenPush(W2Screen *s, const W2Event *event, double at)
{
    if (s->event_count >= W2_EVENT_QUEUE) return;
    /* Keep the queue in time order (scripted input may come unsorted). */
    int i = s->event_count++;
    while (i > 0 && s->events[i - 1].at > at) {
        s->events[i] = s->events[i - 1];
        --i;
    }
    s->events[i].event = *event;
    s->events[i].at = at;
}

static void follow_mouse(W2Screen *s, const W2Event *e)
{
    if (e->type == W2_EVENT_KEY) return;
    if (s->headless) {
        s->mouse_x = e->x;
        s->mouse_y = e->y;
    }
    if (e->type == W2_EVENT_LEFT_DOWN) s->buttons |= 1;
    else if (e->type == W2_EVENT_LEFT_UP) s->buttons &= ~1;
    else if (e->type == W2_EVENT_RIGHT_DOWN) s->buttons |= 2;
    else if (e->type == W2_EVENT_RIGHT_UP) s->buttons &= ~2;
}

W2EventType w2_screenNextEvent(W2Screen *s, W2Event *event)
{
    memset(event, 0, sizeof(*event));
    if (!s->closed && !s->headless) w2_screenPump(s);
    if (s->closed) return event->type = W2_EVENT_CLOSED;
    double now = w2_screenMillis(s);
    if (!s->event_count || s->events[0].at > now) return W2_EVENT_NONE;
    *event = s->events[0].event;
    memmove(s->events, s->events + 1, (size_t)--s->event_count * sizeof(s->events[0]));
    follow_mouse(s, event);
    return event->type;
}

int w2_screenNextKey(W2Screen *s)
{
    W2Event e;
    for (;;) {
        W2EventType type = w2_screenNextEvent(s, &e);
        if (type == W2_EVENT_CLOSED) return W2_KEY_CLOSED;
        if (type == W2_EVENT_NONE) return W2_KEY_NONE;
        if (type == W2_EVENT_KEY) return e.key;
    }
}

void w2_screenQueueEvent(W2Screen *s, const W2Event *event, double at_ms)
{
    if (s->headless) w2_screenPush(s, event, at_ms);
}

void w2_screenQueueKey(W2Screen *s, int key, double at_ms)
{
    W2Event e = {W2_EVENT_KEY, key, s->mouse_x, s->mouse_y};
    w2_screenQueueEvent(s, &e, at_ms);
}

void w2_screenMouse(const W2Screen *s, int *x, int *y, int *buttons)
{
    if (x) *x = s->mouse_x;
    if (y) *y = s->mouse_y;
    if (buttons) *buttons = s->buttons;
}

void w2_screenStopSample(W2Screen *s)
{
#ifdef _WIN32
    if (s->wave) PlaySoundA(NULL, NULL, 0);
#endif
    free(s->wave);
    s->wave = NULL;
}

static void put32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> (8 * i));
}

int w2_screenPlaySample(W2Screen *s, const uint8_t *samples, size_t count, int rate)
{
    if (s->headless || !count || rate <= 0) return 0;
    w2_screenStopSample(s);
    s->wave = malloc(44 + count);
    if (!s->wave) return 0;
    uint8_t *w = s->wave;
    memcpy(w, "RIFF", 4);
    put32(w + 4, (uint32_t)(36 + count));
    memcpy(w + 8, "WAVEfmt ", 8);
    put32(w + 16, 16);
    put32(w + 20, 1 | 1u << 16);           /* PCM, mono */
    put32(w + 24, (uint32_t)rate);
    put32(w + 28, (uint32_t)rate);          /* bytes per second */
    put32(w + 32, 1 | 8u << 16);           /* block align 1, 8 bits */
    memcpy(w + 36, "data", 4);
    put32(w + 40, (uint32_t)count);
    memcpy(w + 44, samples, count);
#ifdef _WIN32
    return PlaySoundA((LPCSTR)s->wave, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT) != 0;
#else
    return 0;
#endif
}

int w2_screenSaveBitmap(W2Screen *s, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    const uint32_t row = s->colors == 256 ? W2_SCREEN_WIDTH : W2_SCREEN_WIDTH / 2;
    const uint32_t data = row * W2_SCREEN_HEIGHT, offset = 14 + 40 + 4u * (unsigned)s->colors;
    uint8_t head[14 + 40] = {'B', 'M'};
    put32(head + 2, offset + data);
    put32(head + 10, offset);
    put32(head + 14, 40);
    put32(head + 18, W2_SCREEN_WIDTH);
    put32(head + 22, W2_SCREEN_HEIGHT);
    head[26] = 1;
    head[28] = s->colors == 256 ? 8 : 4;
    put32(head + 46, (uint32_t)s->colors);
    fwrite(head, 1, sizeof(head), f);
    for (int i = 0; i < s->colors; ++i) {
        uint8_t c[4] = {(uint8_t)(s->palette[i][2] * 255 / 63), (uint8_t)(s->palette[i][1] * 255 / 63),
                        (uint8_t)(s->palette[i][0] * 255 / 63), 0};
        fwrite(c, 1, 4, f);
    }
    uint8_t line[W2_SCREEN_WIDTH / 2];
    for (int y = W2_SCREEN_HEIGHT - 1; y >= 0; --y) {
        const uint8_t *p = s->pixels + (size_t)y * W2_SCREEN_WIDTH;
        if (s->colors == 256) {
            fwrite(p, 1, row, f);
            continue;
        }
        for (int x = 0; x < W2_SCREEN_WIDTH; x += 2) line[x / 2] = (uint8_t)(p[x] << 4 | (p[x + 1] & 15));
        fwrite(line, 1, sizeof(line), f);
    }
    int ok = !ferror(f);
    return fclose(f) == 0 && ok;
}
