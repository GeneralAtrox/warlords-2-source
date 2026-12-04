#include "w2_screen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

enum { KEY_QUEUE = 64 };

typedef struct {
    int key;
    double at;
} QueuedKey;

struct W2Screen {
    uint8_t pixels[W2_SCREEN_WIDTH * W2_SCREEN_HEIGHT];
    uint8_t palette[16][3];
    int headless;
    double virtual_ms;
    QueuedKey keys[KEY_QUEUE];
    int key_count;
    int closed;
    uint8_t *wave;
#ifdef _WIN32
    HWND window;
    LARGE_INTEGER start, frequency;
    struct {
        BITMAPINFOHEADER header;
        RGBQUAD colors[16];
    } bitmap;
#endif
};

static void push_key(W2Screen *s, int key, double at)
{
    if (s->key_count < KEY_QUEUE) {
        s->keys[s->key_count].key = key;
        s->keys[s->key_count].at = at;
        ++s->key_count;
    }
}

#ifdef _WIN32
static void paint(W2Screen *s, HDC dc)
{
    RECT client;
    GetClientRect(s->window, &client);
    int cw = client.right, ch = client.bottom;
    /* Keep the whole 4:3 picture: scale to the limiting side, bar the rest. */
    int w = cw, h = cw * 3 / 4;
    if (h > ch) {
        h = ch;
        w = ch * 4 / 3;
    }
    int x = (cw - w) / 2, y = (ch - h) / 2;
    HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RECT bars[4] = {{0, 0, cw, y}, {0, y + h, cw, ch}, {0, y, x, y + h}, {x + w, y, cw, y + h}};
    for (int i = 0; i < 4; ++i) FillRect(dc, &bars[i], black);
    for (int i = 0; i < 16; ++i) {
        s->bitmap.colors[i].rgbRed = (BYTE)(s->palette[i][0] * 255 / 63);
        s->bitmap.colors[i].rgbGreen = (BYTE)(s->palette[i][1] * 255 / 63);
        s->bitmap.colors[i].rgbBlue = (BYTE)(s->palette[i][2] * 255 / 63);
    }
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, x, y, w, h, 0, 0, W2_SCREEN_WIDTH, W2_SCREEN_HEIGHT, s->pixels,
                  (BITMAPINFO *)&s->bitmap, DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    W2Screen *s = (W2Screen *)GetWindowLongPtrA(window, GWLP_USERDATA);
    switch (message) {
    case WM_CHAR:
        if (s) push_key(s, (int)wparam, 0);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(window, &ps);
        if (s) paint(s, dc);
        EndPaint(window, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
        if (s) s->closed = 1;
        return 0;
    default:
        return DefWindowProcA(window, message, wparam, lparam);
    }
}

static void pump(W2Screen *s)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    (void)s;
}

static int open_window(W2Screen *s, const char *title)
{
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "Warlords2Screen";
    RegisterClassA(&wc);
    RECT work;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
    int scale = 1;
    while ((scale + 1) * W2_SCREEN_WIDTH <= work.right - work.left - 40 &&
           (scale + 1) * W2_SCREEN_HEIGHT <= work.bottom - work.top - 80) ++scale;
    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT r = {0, 0, W2_SCREEN_WIDTH * scale, W2_SCREEN_HEIGHT * scale};
    AdjustWindowRect(&r, style, FALSE);
    s->window = CreateWindowA(wc.lpszClassName, title, style, CW_USEDEFAULT, CW_USEDEFAULT,
                              r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    if (!s->window) return 0;
    SetWindowLongPtrA(s->window, GWLP_USERDATA, (LONG_PTR)s);
    ShowWindow(s->window, SW_SHOW);
    return 1;
}
#endif

W2Screen *w2_screenOpen(const char *title, int headless)
{
    W2Screen *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->headless = headless;
#ifdef _WIN32
    QueryPerformanceFrequency(&s->frequency);
    QueryPerformanceCounter(&s->start);
    BITMAPINFOHEADER *h = &s->bitmap.header;
    h->biSize = sizeof(*h);
    h->biWidth = W2_SCREEN_WIDTH;
    h->biHeight = -W2_SCREEN_HEIGHT;
    h->biPlanes = 1;
    h->biBitCount = 8;
    h->biClrUsed = 16;
    if (!headless && !open_window(s, title)) {
        free(s);
        return NULL;
    }
#else
    (void)title;
    s->headless = 1;
#endif
    return s;
}

void w2_screenClose(W2Screen *s)
{
    if (!s) return;
    w2_screenStopSample(s);
#ifdef _WIN32
    if (s->window) DestroyWindow(s->window);
#endif
    free(s);
}

int w2_screenHeadless(const W2Screen *s) { return s->headless; }

uint8_t *w2_screenPixels(W2Screen *s) { return s->pixels; }

void w2_screenSetColor(W2Screen *s, int index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index < 0 || index > 15) return;
    s->palette[index][0] = r > 63 ? 63 : r;
    s->palette[index][1] = g > 63 ? 63 : g;
    s->palette[index][2] = b > 63 ? 63 : b;
}

void w2_screenSetPalette(W2Screen *s, const uint8_t rgb[16][3])
{
    for (int i = 0; i < 16; ++i) w2_screenSetColor(s, i, rgb[i][0], rgb[i][1], rgb[i][2]);
}

void w2_screenPresent(W2Screen *s)
{
#ifdef _WIN32
    if (s->window) {
        HDC dc = GetDC(s->window);
        paint(s, dc);
        ReleaseDC(s->window, dc);
        pump(s);
    }
#else
    (void)s;
#endif
}

double w2_screenMillis(W2Screen *s)
{
    if (s->headless) return s->virtual_ms;
#ifdef _WIN32
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)(now.QuadPart - s->start.QuadPart) * 1000.0 / (double)s->frequency.QuadPart;
#else
    return s->virtual_ms;
#endif
}

void w2_screenWaitUntil(W2Screen *s, double ms)
{
    if (s->headless) {
        if (ms > s->virtual_ms) s->virtual_ms = ms;
        return;
    }
#ifdef _WIN32
    for (;;) {
        pump(s);
        double left = ms - w2_screenMillis(s);
        if (left <= 0 || s->closed) return;
        if (left > 2) Sleep((DWORD)(left - 1));
        else Sleep(0);
    }
#endif
}

int w2_screenNextKey(W2Screen *s)
{
    if (s->closed) return W2_KEY_CLOSED;
#ifdef _WIN32
    if (!s->headless) pump(s);
    if (s->closed) return W2_KEY_CLOSED;
#endif
    double now = w2_screenMillis(s);
    if (!s->key_count || s->keys[0].at > now) return W2_KEY_NONE;
    int key = s->keys[0].key;
    memmove(s->keys, s->keys + 1, (size_t)--s->key_count * sizeof(s->keys[0]));
    return key;
}

void w2_screenQueueKey(W2Screen *s, int key, double at_ms)
{
    if (s->headless) push_key(s, key, at_ms);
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
    const uint32_t row = W2_SCREEN_WIDTH / 2, data = row * W2_SCREEN_HEIGHT, offset = 14 + 40 + 64;
    uint8_t head[14 + 40] = {'B', 'M'};
    put32(head + 2, offset + data);
    put32(head + 10, offset);
    put32(head + 14, 40);
    put32(head + 18, W2_SCREEN_WIDTH);
    put32(head + 22, W2_SCREEN_HEIGHT);
    head[26] = 1;
    head[28] = 4;
    put32(head + 46, 16);
    fwrite(head, 1, sizeof(head), f);
    for (int i = 0; i < 16; ++i) {
        uint8_t c[4] = {(uint8_t)(s->palette[i][2] * 255 / 63), (uint8_t)(s->palette[i][1] * 255 / 63),
                        (uint8_t)(s->palette[i][0] * 255 / 63), 0};
        fwrite(c, 1, 4, f);
    }
    uint8_t line[W2_SCREEN_WIDTH / 2];
    for (int y = W2_SCREEN_HEIGHT - 1; y >= 0; --y) {
        const uint8_t *p = s->pixels + (size_t)y * W2_SCREEN_WIDTH;
        for (int x = 0; x < W2_SCREEN_WIDTH; x += 2) line[x / 2] = (uint8_t)(p[x] << 4 | (p[x + 1] & 15));
        fwrite(line, 1, sizeof(line), f);
    }
    return fclose(f) == 0;
}
