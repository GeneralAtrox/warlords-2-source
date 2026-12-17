/* Native SAGE services. DOS view and list records stay packed. No native
   pointer is passed through a 16:16 slot. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "dlane_fe.h"
#include "dlane2.h"
#include "dlane5_ui.h"
#include "dlane6_ui.h"
#include "dlane8_ui.h"
#include "picture.h"
#include <ctype.h>

W2DFront fe;
static int16_t ink;

void w2d_l6_setPal(int16_t first, int16_t count, uint8_t *palette)
{
    if (!first && count == 256) w2_screenSetPalette256(fe.screen, (const uint8_t (*)[3])palette);
    else for (int i = 0; i < count; ++i)
        w2_screenSetColor(fe.screen, first + i, palette[3*i], palette[3*i+1], palette[3*i+2]);
}
void w2d_l6_invalidate(void) { fe.redraw = 1; }
void w2d_l6_setColor(int16_t color) { ink = color; }
int16_t w2d_l6_getColor(void) { return ink; }
int16_t w2d_l8_ink(void) { return w2d_xGetColor(); }
void w2d_l8_color(int16_t color) { w2d_xSetColor(color); }

/* The system cursor never overlaps the indexed surface. */
int16_t w2d_l8_overlap(int16_t x, int16_t y, int16_t right, int16_t bottom)
{
    (void)x; (void)y; (void)right; (void)bottom;
    return 0;
}
void w2d_l8_hide(void) {}
void w2d_l8_show(void) {}

void w2d_l8_fill(int16_t x, int16_t right, int16_t y, int16_t bottom)
{
    if (x < 0 || y < 0 || right >= 640 || bottom >= 480 || right < x) return;
    for (int row = y; row <= bottom; ++row)
        memset(w2_screenPixels(fe.screen) + 640 * row + x, ink, (size_t)(right - x + 1));
}

void w2d_l8_line(int16_t x, int16_t y, int16_t right, int16_t bottom)
{
    /* Horizontal and vertical bevel edges. */
    w2d_l8_fill(min(x, right), max(x, right), min(y, bottom), max(y, bottom));
}

void fe_rect(int x, int y, int w, int h, int color)
{
    int16_t origin[2] = {0};
    w2d_xSetColor((int16_t)color);
    w2d_xFillRect((int16_t)x, (int16_t)y, (int16_t)(x+w-1), (int16_t)(y+h-1), origin);
}

void fe_blit(const uint8_t *data, int stride, int x, int y, int w, int h)
{
    if (x < 0 || y < 0 || x + w > 640 || y + h > 480 || w > stride) return;
    for (int i = 0; i < h; ++i)
        memcpy(w2_screenPixels(fe.screen) + 640 * (y+i) + x, data + i*stride, (size_t)w);
}

int fe_picture(const char *group, const char *dir, const char *base, int count, int w, int h, uint8_t *out)
{
    int row = 0;
    for (int i = 0; i < count; ++i) {
        char name[32];
        if (count == 1) snprintf(name, sizeof(name), "%s", base);
        else snprintf(name, sizeof(name), "%s%d", base, i);
        FILE *f = w2d_openGameAsset(fe.root, group, dir, name, ".PCX");
        if (!f) return 0;
        uint8_t header[12];
        int rows = 0;
        if (fread(header, 1, 12, f) == 12)
            rows = lane8Word(header+10) - lane8Word(header+6) + 1;
        rewind(f);
        int ok = rows > 0 && row + rows <= h &&
            !w2d_fg_readpcx(f, out + row*w, (size_t)(h-row)*w, (uint16_t)w, (uint16_t)rows);
        fclose(f);
        if (!ok) return 0;
        row += rows;
    }
    return row == h;
}

/* Rasterise native labels to a memory DIB, then apply the text mask in
   palette space. This works unchanged when no HWND exists. */
void fe_text(int x, int y, int width, const char *text, int color)
{
    if (!*text || x < 0 || y < 0 || x + width > 640 || y + 18 > 480) return;
    HDC dc = CreateCompatibleDC(NULL);
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -18;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    DWORD *bits = NULL;
    HBITMAP bm = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    HFONT font = CreateFontA(-14, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                             NONANTIALIASED_QUALITY, 0, "Arial");
    if (dc && bm && font) {
        HGDIOBJ old = SelectObject(dc, bm), previous = SelectObject(dc, font);
        RECT r = {0, 0, width, 18};
        memset(bits, 0, (size_t)width * 18 * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255,255,255));
        DrawTextA(dc, text, -1, &r, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        GdiFlush();
        for (int j = 0; j < 18; ++j)
            for (int i = 0; i < width; ++i)
                if (bits[j*width+i]) w2_screenPixels(fe.screen)[(y+j)*640+x+i] = (uint8_t)color;
        SelectObject(dc, previous);
        SelectObject(dc, old);
    } else fe.failed = 1;
    DeleteObject(font);
    DeleteObject(bm);
    DeleteDC(dc);
}

int16_t w2d_l2_buttonIndex(int16_t id) { return w2d_buttonIndex(id, &fe.table, fe.view); }
void w2d_l10_button(int16_t id, int16_t state)
{
    w2d_xSetButton(id, state, (uint8_t *)&fe.table, fe.view, &fe.changed);
}
void w2d_l10_hideButton(int16_t id) { w2d_l10_button(id, -1); }
void w2d_l10_refresh(void)
{
    w2d_refreshButtons(&fe.table, fe.view, &fe.changed);
    fe.changed = 0;
}

void fe_add(int id, int key, int x, int y, int w, int h, const char *label)
{
    int n = fe.view[2];
    if (n >= FE_BUTTONS) { fe.failed = 1; return; }
    int16_t data[11] = {(int16_t)id, (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h};
    data[10] = (int16_t)key;
    memcpy(fe.view + 22 + n*33, data, sizeof(data));
    snprintf(fe.label[n], sizeof(fe.label[n]), "%s", label);
    ++fe.view[2];
    w2d_l10_button((int16_t)id, fe.pressed == id ? 1 : 0);
}

int fe_input(void)
{
    W2Event e;
    for (;;) {
        W2EventType type = w2_screenNextEvent(fe.screen, &e);
        if (type == W2_EVENT_CLOSED) return -1;
        if (type == W2_EVENT_NONE) {
            if (w2_screenHeadless(fe.screen)) { fe.failed = 1; return -1; }
            w2_screenWaitUntil(fe.screen, w2_screenMillis(fe.screen) + 12);
        } else if (type == W2_EVENT_KEY) {
            int key = e.key;
            if (key == 17) return -1;
            if (key >= 'A' && key <= 'Z') key = tolower(key);
            int id = w2d_buttonForShortcut((int16_t)key, &fe.table, fe.view);
            if (id > 0) return id;
        } else if (type == W2_EVENT_LEFT_DOWN || type == W2_EVENT_LEFT_UP) {
            int id = w2d_getActiveButtonAt((int16_t)e.x, (int16_t)e.y, &fe.table, fe.view);
            int held = fe.pressed;
            fe.pressed = type == W2_EVENT_LEFT_DOWN ? id : 0;
            if (held && held == id && !fe.pressed) return id;
            if (held != fe.pressed) fe_draw();
        }
    }
}
