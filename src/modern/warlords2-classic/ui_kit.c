#include "ui_kit.h"
#include "map_picture.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CURSOR_KEY = 10, CURSOR_SIZE = 16 };

int w2c_loadImage(W2cImage *image, const char *install, const char *relative)
{
    char path[600];
    w2c_installPath(path, sizeof(path), install, relative);
    W2cPicture p = {0};
    memset(image, 0, sizeof(*image));
    if (!w2c_loadPackedPicture(&p, path)) return 0;
    image->pixels = malloc((size_t)p.width * p.height);
    if (image->pixels) {
        image->width = p.width;
        image->height = p.height;
        for (int y = 0; y < p.height; ++y)
            for (int x = 0; x < p.width; ++x) {
                size_t at = (size_t)y * p.stride + (size_t)x / 8;
                int v = 0;
                for (int k = 0; k < 4; ++k) v |= ((p.planes[k][at] >> (7 - x % 8)) & 1) << k;
                image->pixels[(size_t)y * p.width + x] = (uint8_t)v;
            }
    }
    w2c_releasePicture(&p);
    return image->pixels != NULL;
}

void w2c_freeImage(W2cImage *image)
{
    free(image->pixels);
    memset(image, 0, sizeof(*image));
}

/* Picture table flags (DS 0x1f6a, 12-byte entries, low two bits):
 * 1 = <scenario>\PICS\, 2 = TERRAINn\, otherwise PICS\. */
static int picture_place(int id)
{
    static const uint8_t terrain[] = {5, 9, 16, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27, 37,
                                      38, 41, 42, 55, 71, 72, 73, 74, 75, 76, 77, 78};
    if (id == 2) return 1;
    for (size_t i = 0; i < sizeof(terrain); ++i)
        if (terrain[i] == id) return 2;
    return 0;
}

const W2cImage *w2c_uiPicture(W2cUi *ui, int id)
{
    if (id < 0 || id >= W2C_PICTURES) return NULL;
    W2cImage *image = &ui->pictures[id];
    if (image->pixels) return image;
    const char *name = w2c_string(&ui->files, 3, id);
    if (!name) return NULL;
    char relative[64];
    int place = picture_place(id);
    if (place == 1) snprintf(relative, sizeof(relative), "%s/PICS/%s", ui->scenario_folder, name);
    else if (place == 2) snprintf(relative, sizeof(relative), "TERRAIN0/%s", name);
    else snprintf(relative, sizeof(relative), "PICS/%s", name);
    return w2c_loadImage(image, ui->install, relative) ? image : NULL;
}

void w2c_uiBlit(W2cUi *ui, const W2cImage *image, int sx, int sy, int w, int h, int dx, int dy)
{
    if (!image) return;
    for (int y = 0; y < h; ++y) {
        int yy = dy + y, ys = sy + y;
        if (yy < 0 || yy >= W2_SCREEN_HEIGHT || ys < 0 || ys >= image->height) continue;
        for (int x = 0; x < w; ++x) {
            int xx = dx + x, xs = sx + x;
            if (xx >= 0 && xx < W2_SCREEN_WIDTH && xs >= 0 && xs < image->width)
                ui->scene[yy * W2_SCREEN_WIDTH + xx] = image->pixels[(size_t)ys * image->width + xs];
        }
    }
    ui->dirty = 1;
}

int w2c_uiDrawQuarters(W2cUi *ui, int file_group, int first_row)
{
    for (int k = 0; k < 4; ++k) {
        const char *name = w2c_string(&ui->files, file_group, k);
        W2cImage quarter;
        if (!name || !w2c_loadImage(&quarter, ui->install, name)) return 0;
        int top = k < 2 ? first_row : 0;
        w2c_uiBlit(ui, &quarter, 0, top, 320, 240 - top, (k % 2) * 320, (k / 2) * 240 + top);
        w2c_freeImage(&quarter);
    }
    return 1;
}

static int clip(int *x, int *y, int *w, int *h)
{
    if (*x < 0) { *w += *x; *x = 0; }
    if (*y < 0) { *h += *y; *y = 0; }
    if (*x + *w > W2_SCREEN_WIDTH) *w = W2_SCREEN_WIDTH - *x;
    if (*y + *h > W2_SCREEN_HEIGHT) *h = W2_SCREEN_HEIGHT - *y;
    return *w > 0 && *h > 0;
}

void w2c_uiFill(W2cUi *ui, int x, int y, int w, int h, int color)
{
    if (!clip(&x, &y, &w, &h)) return;
    for (int r = 0; r < h; ++r) memset(ui->scene + (y + r) * W2_SCREEN_WIDTH + x, color, (size_t)w);
    ui->dirty = 1;
}

void w2c_uiXor(W2cUi *ui, int x, int y, int w, int h, int color)
{
    if (!clip(&x, &y, &w, &h)) return;
    for (int r = 0; r < h; ++r)
        for (int c = 0; c < w; ++c) ui->scene[(y + r) * W2_SCREEN_WIDTH + x + c] ^= (uint8_t)color;
    ui->dirty = 1;
}

W2cFont *w2c_uiFont(W2cUi *ui, int font, int body, int edge, int key)
{
    W2cFont *f = &ui->fonts[font];
    w2c_fontColors(f, body, edge, key);
    return f;
}

int w2c_uiText(W2cUi *ui, W2cFont *font, int x, int y, const char *text)
{
    ui->dirty = 1;
    return w2c_drawText(font, ui->scene, W2_SCREEN_WIDTH, W2_SCREEN_HEIGHT, x, y, text, (int)strlen(text));
}

int w2c_uiTextCentred(W2cUi *ui, W2cFont *font, int x, int y, const char *text)
{
    int w = w2c_textWidth(font, text, (int)strlen(text));
    return w2c_uiText(ui, font, x - w / 2, y, text);
}

int w2c_uiUseScreen(W2cUi *ui, int screen)
{
    const W2cButtonSet *set = w2c_screenButtons(&ui->data, screen);
    const W2cAreaSet *areas = w2c_screenAreas(&ui->data, screen);
    free(ui->buttons);
    free(ui->areas);
    ui->buttons = NULL;
    ui->areas = NULL;
    ui->button_count = ui->area_count = 0;
    ui->held = -1;
    if (!set) return 0;
    ui->buttons = malloc(sizeof(W2cButton) * (size_t)(set->count + 1));
    if (!ui->buttons) return 0;
    memcpy(ui->buttons, set->buttons, sizeof(W2cButton) * (size_t)set->count);
    ui->button_count = set->count;
    if (areas && areas->count > 0 && (ui->areas = malloc(sizeof(W2cArea) * (size_t)areas->count)) != NULL) {
        memcpy(ui->areas, areas->areas, sizeof(W2cArea) * (size_t)areas->count);
        ui->area_count = areas->count;
    }
    for (int i = 0; i < ui->button_count; ++i) ui->buttons[i].look = ui->buttons[i].active = 0; /* 18a9:0345 */
    for (int i = 0; i < ui->area_count; ++i) ui->areas[i].enabled = 0;
    for (int i = 0; i < 8 && i < ui->area_count; ++i)
        if (areas->mask & (1 << i)) w2c_uiEnableArea(ui, ui->areas[i].id);
    return 1;
}

static W2cArea *last_area(W2cUi *ui, int id)
{
    for (int i = ui->area_count - 1; i >= 0; --i)
        if (ui->areas[i].id == id) return &ui->areas[i];
    return NULL;
}

void w2c_uiAreaRect(W2cUi *ui, int id, const int16_t rect[4])
{
    W2cArea *a = last_area(ui, id);
    if (!a) return;
    a->x = rect[0];
    a->y = rect[1];
    a->w = rect[2];
    a->h = rect[3];
}

void w2c_uiEnableArea(W2cUi *ui, int id)
{
    W2cArea *a = last_area(ui, id);
    if (a) a->enabled = 1;
}

W2cButton *w2c_uiButton(W2cUi *ui, int id)
{
    for (int i = 0; i < ui->button_count; ++i)
        if (ui->buttons[i].id == id) return &ui->buttons[i];
    return NULL;
}

/* 1771:0001: picture buttons copy their look from the source picture. */
static void w2c_drawPictureButton(W2cUi *ui, const W2cButton *b)
{
    if (b->picture <= 0 || b->look < 0 || b->look > 2) return;
    w2c_uiBlit(ui, w2c_uiPicture(ui, b->picture), b->src[b->look][0], b->src[b->look][1], b->w, b->h,
               b->x, b->y);
}

void w2c_uiSetLook(W2cUi *ui, int id, int look)
{
    W2cButton *b = w2c_uiButton(ui, id);
    if (!b || (b->look == look && b->active == 1)) return;
    b->look = look;
    b->active = 1;
    w2c_drawPictureButton(ui, b);
}

void w2c_uiHide(W2cUi *ui, int id)
{
    W2cButton *b = w2c_uiButton(ui, id);
    if (b) b->active = 0;
}

int w2c_uiButtonAt(const W2cUi *ui, int x, int y)
{
    for (int i = ui->button_count - 1; i >= 0; --i) {
        const W2cButton *b = &ui->buttons[i];
        if (b->active && x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h) return i;
    }
    return -1;
}

const W2cArea *w2c_uiAreaAt(const W2cUi *ui, int x, int y)
{
    for (int i = ui->area_count - 1; i >= 0; --i) {
        const W2cArea *a = &ui->areas[i];
        if (a->enabled == 1 && x >= a->x && x < a->x + a->w && y >= a->y && y < a->y + a->h) return a;
    }
    return NULL;
}

void w2c_uiPress(W2cUi *ui, int index)
{
    if (index < 0 || index >= ui->button_count) return;
    W2cButton *b = &ui->buttons[index];
    if (b->look != 1) {
        w2c_uiDing(ui);
        return;
    }
    w2c_uiSetLook(ui, b->id, 0);
    ui->held = index;
}

void w2c_uiTrackHeld(W2cUi *ui)
{
    if (ui->held < 0) return;
    int x, y;
    w2_screenMouse(ui->screen, &x, &y, NULL);
    w2c_uiSetLook(ui, ui->buttons[ui->held].id, w2c_uiButtonAt(ui, x, y) == ui->held ? 0 : 1);
}

int w2c_uiRelease(W2cUi *ui)
{
    if (ui->held < 0) return -1;
    int x, y, index = ui->held;
    w2_screenMouse(ui->screen, &x, &y, NULL);
    ui->held = -1;
    int over = w2c_uiButtonAt(ui, x, y) == index;
    w2c_uiSetLook(ui, ui->buttons[index].id, over ? 0 : 1);
    return over ? ui->buttons[index].id : -1;
}

void w2c_uiPresent(W2cUi *ui)
{
    int mx, my;
    w2_screenMouse(ui->screen, &mx, &my, NULL);
    if (!ui->dirty && mx == ui->shown_x && my == ui->shown_y) return;
    uint8_t *out = w2_screenPixels(ui->screen);
    memcpy(out, ui->scene, sizeof(ui->scene));
    for (int y = 0; ui->cursors.pixels && y < CURSOR_SIZE && my + y < W2_SCREEN_HEIGHT; ++y)
        for (int x = 0; x < CURSOR_SIZE && mx + x < W2_SCREEN_WIDTH; ++x) {
            uint8_t v = ui->cursors.pixels[(size_t)y * ui->cursors.width + x];
            if (v != CURSOR_KEY) out[(my + y) * W2_SCREEN_WIDTH + mx + x] = v;
        }
    w2_screenPresent(ui->screen);
    ui->dirty = 0;
    ui->shown_x = mx;
    ui->shown_y = my;
}

W2EventType w2c_uiNextEvent(W2cUi *ui, W2Event *event)
{
    w2c_uiPresent(ui);
    if (ui->tick) ui->tick(ui->tick_context, ui);
    W2EventType type = w2_screenNextEvent(ui->screen, event);
    if (type != W2_EVENT_NONE) return type;
    double now = w2_screenMillis(ui->screen);
    if (w2_screenHeadless(ui->screen) && now >= ui->stop_ms) return event->type = W2_EVENT_CLOSED;
    w2_screenWaitUntil(ui->screen, now + 5);
    return W2_EVENT_NONE;
}

void w2c_uiDing(W2cUi *ui)
{
    if (ui->ding) w2_screenPlaySample(ui->screen, ui->ding, ui->ding_size, 11000);
}

static void load_ding(W2cUi *ui)
{
    char path[600];
    w2c_installPath(path, sizeof(path), ui->install, "SOUND/DING.8SN");
    FILE *f = fopen(path, "rb");
    long n = 0;
    if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
        (ui->ding = malloc((size_t)n)) != NULL && fread(ui->ding, 1, (size_t)n, f) == (size_t)n)
        ui->ding_size = (size_t)n;
    if (f) fclose(f);
}

/* The 1.11 update changes the MZ load size, relocation count and initial SS.
 * A data-only installation keeps the default Classic 1.02a layout. */
static W2cSearchEdition install_edition(const char *install)
{
    static const uint8_t update[] = {0x4d,0x5a,0x90,0,0xde,1,0xc5,6,0,2,0,0,0xff,0xff,0x98,0x39};
    char path[600];
    uint8_t header[sizeof(update)];
    w2c_installPath(path, sizeof(path), install, "WARLORD2.EXE");
    FILE *file = fopen(path, "rb");
    if (!file) return W2C_CLASSIC_102A;
    size_t n = fread(header, 1, sizeof(header), file);
    fclose(file);
    return n == sizeof(header) && !memcmp(header, update, n) ? W2C_CLASSIC_111 : W2C_CLASSIC_102A;
}

int w2c_uiOpen(W2cUi *ui, W2Screen *screen, const char *install)
{
    static const char *const fonts[3] = {"TEXT", "CHANCE36", "CHANCE17"};
    memset(ui, 0, sizeof(*ui));
    ui->screen = screen;
    ui->install = install;
    ui->edition = install_edition(install);
    ui->saves = install;
    ui->held = -1;
    int ok = w2c_loadStrings(&ui->strings, install, "STRING.DAT") &&
             w2c_loadStrings(&ui->files, install, "FILE.DAT") &&
             w2c_loadStrings(&ui->errors, install, "ERROR.DAT") && w2c_loadUiData(&ui->data, install);
    ui->text.tables[W2C_TEXT_STRING] = &ui->strings;
    ui->text.tables[W2C_TEXT_FILE] = &ui->files;
    ui->text.tables[W2C_TEXT_ERROR] = &ui->errors;
    for (int i = 0; ok && i < 3; ++i) ok = w2c_loadFont(&ui->fonts[i], install, fonts[i]);
    const char *stand = ok ? w2c_getFileString(&ui->text, 24, 0) : NULL;
    ok = ok && stand && w2c_loadImage(&ui->cursors, install, stand);
    if (ok) load_ding(ui);
    else w2c_uiClose(ui);
    return ok;
}

void w2c_uiClose(W2cUi *ui)
{
    w2_screenStopSample(ui->screen);
    w2c_freeStrings(&ui->strings);
    w2c_freeStrings(&ui->files);
    w2c_freeStrings(&ui->errors);
    w2c_freeUiData(&ui->data);
    for (int i = 0; i < 3; ++i) w2c_freeFont(&ui->fonts[i]);
    for (int i = 0; i < W2C_PICTURES; ++i) w2c_freeImage(&ui->pictures[i]);
    w2c_freeImage(&ui->cursors);
    free(ui->buttons);
    free(ui->areas);
    free(ui->ding);
    W2Screen *screen = ui->screen;
    memset(ui, 0, sizeof(*ui));
    ui->screen = screen;
    ui->held = -1;
}
