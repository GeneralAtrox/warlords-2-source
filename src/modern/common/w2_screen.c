#include "w2_screen_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The window, clock and picture of w2_screen.h; input queue, samples and
 * bitmaps are in w2_screen_media.c. */

#ifdef _WIN32
/* Where the 4:3 picture sits in the client area: scaled to the limiting
 * side, with black bars on the rest. */
static void picture_rect(W2Screen *s, int *x, int *y, int *w, int *h)
{
    RECT client;
    GetClientRect(s->window, &client);
    int cw = client.right, ch = client.bottom;
    *w = cw;
    *h = cw * 3 / 4;
    if (*h > ch) {
        *h = ch;
        *w = ch * 4 / 3;
    }
    *x = (cw - *w) / 2;
    *y = (ch - *h) / 2;
}

static void paint(W2Screen *s, HDC dc)
{
    RECT client;
    GetClientRect(s->window, &client);
    int cw = client.right, ch = client.bottom, x, y, w, h;
    picture_rect(s, &x, &y, &w, &h);
    HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RECT bars[4] = {{0, 0, cw, y}, {0, y + h, cw, ch}, {0, y, x, y + h}, {x + w, y, cw, y + h}};
    for (int i = 0; i < 4; ++i) FillRect(dc, &bars[i], black);
    s->bitmap.header.biClrUsed = (DWORD)s->colors;
    for (int i = 0; i < s->colors; ++i) {
        s->bitmap.colors[i].rgbRed = (BYTE)(s->palette[i][0] * 255 / 63);
        s->bitmap.colors[i].rgbGreen = (BYTE)(s->palette[i][1] * 255 / 63);
        s->bitmap.colors[i].rgbBlue = (BYTE)(s->palette[i][2] * 255 / 63);
    }
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, x, y, w, h, 0, 0, W2_SCREEN_WIDTH, W2_SCREEN_HEIGHT, s->pixels,
                  (BITMAPINFO *)&s->bitmap, DIB_RGB_COLORS, SRCCOPY);
}

/* Client coordinates to the 640 by 480 picture, clamped to its edges. */
static void to_picture(W2Screen *s, LPARAM lparam, int *px, int *py)
{
    int x, y, w, h, cx = (short)LOWORD(lparam), cy = (short)HIWORD(lparam);
    picture_rect(s, &x, &y, &w, &h);
    *px = w > 0 ? (cx - x) * W2_SCREEN_WIDTH / w : 0;
    *py = h > 0 ? (cy - y) * W2_SCREEN_HEIGHT / h : 0;
    if (*px < 0) *px = 0;
    if (*px >= W2_SCREEN_WIDTH) *px = W2_SCREEN_WIDTH - 1;
    if (*py < 0) *py = 0;
    if (*py >= W2_SCREEN_HEIGHT) *py = W2_SCREEN_HEIGHT - 1;
}

static void push_input(W2Screen *s, W2EventType type, int key)
{
    W2Event e = {type, key, s->mouse_x, s->mouse_y};
    w2_screenPush(s, &e, 0);
}

/* Keys with no character get the BIOS code 0x100 | scan code. */
static int is_extended(WPARAM vk)
{
    return (vk >= VK_F1 && vk <= VK_F12) || (vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT ||
           vk == VK_DELETE;
}

static LRESULT mouse_message(W2Screen *s, HWND window, UINT message, LPARAM lparam)
{
    to_picture(s, lparam, &s->mouse_x, &s->mouse_y);
    switch (message) {
    case WM_LBUTTONDOWN: SetCapture(window); push_input(s, W2_EVENT_LEFT_DOWN, 0); break;
    case WM_LBUTTONUP: ReleaseCapture(); push_input(s, W2_EVENT_LEFT_UP, 0); break;
    case WM_RBUTTONDOWN: SetCapture(window); push_input(s, W2_EVENT_RIGHT_DOWN, 0); break;
    case WM_RBUTTONUP: ReleaseCapture(); push_input(s, W2_EVENT_RIGHT_UP, 0); break;
    default: break;
    }
    return 0;
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    W2Screen *s = (W2Screen *)GetWindowLongPtrA(window, GWLP_USERDATA);
    int scan = (int)(lparam >> 16) & 0xff;
    switch (message) {
    case WM_CHAR:
        if (s) push_input(s, W2_EVENT_KEY, (int)wparam);
        return 0;
    case WM_KEYDOWN:
        if (s && is_extended(wparam)) push_input(s, W2_EVENT_KEY, 0x100 | scan);
        return 0;
    case WM_SYSKEYDOWN:
        if (wparam == VK_F4) break;
        if (s && wparam != VK_MENU) push_input(s, W2_EVENT_KEY, 0x100 | scan);
        return 0;
    case WM_SYSCHAR:
    case WM_SYSKEYUP:
        if (wparam == VK_F4) break;
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        return s ? mouse_message(s, window, message, lparam) : 0;
    case WM_SETCURSOR:
        /* Classic draws its own cursor. Deluxe uses the system pointer. */
        if (s && s->colors == 16 && LOWORD(lparam) == HTCLIENT) {
            SetCursor(NULL);
            return TRUE;
        }
        break;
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
        break;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

void w2_screenPump(W2Screen *s)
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
#else
void w2_screenPump(W2Screen *s) { (void)s; }
#endif

W2Screen *w2_screenOpen(const char *title, int headless)
{
    W2Screen *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->headless = headless;
    s->colors = 16;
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
    if (index < 0 || index >= s->colors) return;
    s->palette[index][0] = r > 63 ? 63 : r;
    s->palette[index][1] = g > 63 ? 63 : g;
    s->palette[index][2] = b > 63 ? 63 : b;
}

void w2_screenSetPalette(W2Screen *s, const uint8_t rgb[16][3])
{
    s->colors = 16;
    for (int i = 0; i < 16; ++i) w2_screenSetColor(s, i, rgb[i][0], rgb[i][1], rgb[i][2]);
}

void w2_screenSetPalette256(W2Screen *s, const uint8_t rgb[256][3])
{
    s->colors = 256;
    for (int i = 0; i < 256; ++i) w2_screenSetColor(s, i, rgb[i][0], rgb[i][1], rgb[i][2]);
}

void w2_screenPresent(W2Screen *s)
{
#ifdef _WIN32
    if (s->window) {
        HDC dc = GetDC(s->window);
        paint(s, dc);
        ReleaseDC(s->window, dc);
        w2_screenPump(s);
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
        w2_screenPump(s);
        double left = ms - w2_screenMillis(s);
        if (left <= 0 || s->closed) return;
        if (left > 2) Sleep((DWORD)(left - 1));
        else Sleep(0);
    }
#endif
}
