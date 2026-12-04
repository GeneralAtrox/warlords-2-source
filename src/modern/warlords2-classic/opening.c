#include "opening.h"
#include "font.h"
#include "map_picture.h"
#include "w2_music.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* START.EXE 0x5751 and its helpers. Image offsets refer to docs/OPENING.md. */

#define TICK_MS (1000.0 / 18.2065)
enum { KEY_COLOR = 13, TITLE_X = 80, TITLE_W = 480, TITLE_H = 210, SPARKLE_W = 32, SPARKLE_H = 41 };

typedef struct {
    W2Screen *screen;
    const char *install;
    const W2cOpeningHooks *hooks;
    W2cOpeningResult result;
    uint8_t black[16][3];
} Opening;

static const int16_t sparkle_at[24][2] = {
    {88, 59}, {104, 105}, {136, 58}, {144, 106}, {168, 151}, {192, 81}, {224, 93}, {232, 132},
    {256, 143}, {256, 108}, {288, 98}, {312, 60}, {328, 139}, {336, 109}, {368, 142}, {352, 93},
    {384, 112}, {392, 99}, {424, 112}, {448, 96}, {464, 130}, {472, 56}, {496, 100}, {512, 149}};
static const int16_t sparkle_frame[7] = {96, 64, 32, 0, 32, 64, 96};

static int pixel(const W2cPicture *p, int x, int y)
{
    size_t at = (size_t)y * p->stride + (size_t)x / 8;
    int bit = 7 - x % 8, value = 0;
    for (int i = 0; i < 4; ++i) value |= ((p->planes[i][at] >> bit) & 1) << i;
    return value;
}

/* A whole picture as one byte per pixel. */
static uint8_t *unpack(const W2cPicture *p)
{
    uint8_t *out = malloc((size_t)p->width * p->height);
    if (!out) return NULL;
    for (int y = 0; y < p->height; ++y)
        for (int x = 0; x < p->width; ++x) out[(size_t)y * p->width + x] = (uint8_t)pixel(p, x, y);
    return out;
}

static uint8_t *load(Opening *o, const char *name, int width, int height)
{
    char path[600];
    snprintf(path, sizeof(path), "%s/START/%s", o->install, name);
    W2cPicture picture = {0};
    uint8_t *out = NULL;
    if (w2c_loadPackedPicture(&picture, path) && picture.width == width && picture.height == height)
        out = unpack(&picture);
    w2c_releasePicture(&picture);
    if (!out) o->result = W2C_OPENING_MISSING;
    return out;
}

static int set_palette(Opening *o, const char *relative)
{
    char path[600];
    uint8_t rgb[16][3];
    snprintf(path, sizeof(path), "%s/%s", o->install, relative);
    if (!w2c_loadPaletteFile(path, rgb)) {
        o->result = W2C_OPENING_MISSING;
        return 0;
    }
    w2_screenSetPalette(o->screen, rgb);
    return 1;
}

/* 0x5b89: Space, Esc or Enter ends the opening; other keys are ignored. */
static int stopped(Opening *o)
{
    if (o->result != W2C_OPENING_FINISHED) return 1;
    for (;;) {
        int key = w2_screenNextKey(o->screen);
        if (key == W2_KEY_NONE) return 0;
        if (key == W2_KEY_CLOSED) o->result = W2C_OPENING_CLOSED;
        else if (key == ' ' || key == 27 || key == 13) o->result = W2C_OPENING_SKIPPED;
        else continue;
        return 1;
    }
}

/* 0x5be5: spin until the BIOS tick count has advanced by n. */
static int delay_ticks(Opening *o, int n)
{
    /* A clock reading on a tick edge belongs to that tick, not the one before. */
    long tick = (long)floor(w2_screenMillis(o->screen) / TICK_MS + 1e-6);
    double until = (tick + n) * TICK_MS;
    while (w2_screenMillis(o->screen) < until) {
        if (stopped(o)) return 0;
        double step = w2_screenMillis(o->screen) + 5;
        w2_screenWaitUntil(o->screen, step < until ? step : until);
    }
    return !stopped(o);
}

/* The title steps wait for vertical retrace (60 Hz) and then 20 ms. */
static int retrace_and_20ms(Opening *o)
{
    double now = w2_screenMillis(o->screen), frame = 1000.0 / 60;
    double until = ((long)(now / frame) + 1) * frame + 20;
    w2_screenWaitUntil(o->screen, until);
    return !stopped(o);
}

static void stage(Opening *o, int number)
{
    if (o->hooks && o->hooks->stage) o->hooks->stage(o->hooks->context, number, w2_screenMillis(o->screen));
}

/* 0x5c3d: reveal even rows from the top and odd rows from the bottom,
 * 240 pairs, one tick after every fourth pair: 60 ticks. */
static int wipe(Opening *o, const uint8_t *picture)
{
    uint8_t *screen = w2_screenPixels(o->screen);
    for (int k = 0; k < 240; ++k) {
        if (stopped(o)) return 0;
        memcpy(screen + 2 * k * W2_SCREEN_WIDTH, picture + 2 * k * W2_SCREEN_WIDTH, W2_SCREEN_WIDTH);
        memcpy(screen + (479 - 2 * k) * W2_SCREEN_WIDTH, picture + (479 - 2 * k) * W2_SCREEN_WIDTH,
               W2_SCREEN_WIDTH);
        if (k % 4 == 0) {
            w2_screenPresent(o->screen);
            if (!delay_ticks(o, 1)) return 0;
        }
    }
    w2_screenPresent(o->screen);
    return 1;
}

static int show(Opening *o, const char *picture, const char *palette)
{
    uint8_t *p = load(o, picture, W2_SCREEN_WIDTH, W2_SCREEN_HEIGHT);
    if (!p || (palette && !set_palette(o, palette))) {
        free(p);
        return 0;
    }
    int ok = wipe(o, p);
    free(p);
    return ok;
}

static void masked(uint8_t *dst, int dst_w, int dx, int dy, const uint8_t *src, int src_w,
                   int sx, int sy, int w, int h)
{
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            uint8_t c = src[(size_t)(sy + y) * src_w + sx + x];
            if (c != KEY_COLOR) dst[(size_t)(dy + y) * dst_w + dx + x] = c;
        }
}

static void put_rows(W2Screen *s, int top, const uint8_t *rows, int count)
{
    uint8_t *screen = w2_screenPixels(s);
    for (int y = 0; y < count; ++y)
        memcpy(screen + (size_t)(top + y) * W2_SCREEN_WIDTH + TITLE_X, rows + (size_t)y * TITLE_W, TITLE_W);
}

static void get_rows(W2Screen *s, int top, uint8_t *rows, int count)
{
    const uint8_t *screen = w2_screenPixels(s);
    for (int y = 0; y < count; ++y)
        memcpy(rows + (size_t)y * TITLE_W, screen + (size_t)(top + y) * W2_SCREEN_WIDTH + TITLE_X, TITLE_W);
}

/* 0x5843..0x5a60: the lettering slides down from behind the top edge,
 * 35 steps of six rows, then five more steps to rest at (80,30). */
static int title(Opening *o, uint8_t *clean)
{
    uint8_t *text = load(o, "STEXT.PCK", TITLE_W, TITLE_H);
    uint8_t *bg = malloc((size_t)TITLE_W * 240), *buffer = malloc((size_t)TITLE_W * TITLE_H);
    int ok = text && bg && buffer;
    if (ok) get_rows(o->screen, 0, bg, 240);
    for (int h = 6; ok && h <= TITLE_H; h += 6) {
        memcpy(buffer, bg, (size_t)TITLE_W * h);
        masked(buffer, TITLE_W, 0, 0, text, TITLE_W, 0, TITLE_H - h, TITLE_W, h);
        put_rows(o->screen, 0, buffer, h);
        w2_screenPresent(o->screen);
        ok = retrace_and_20ms(o);
    }
    for (int s = 6; ok && s <= 30; s += 6) {
        /* The uncovered six rows get their background back and the lettering
         * is laid over clean background one step lower. */
        memcpy(buffer, bg + (size_t)s * TITLE_W, (size_t)TITLE_W * TITLE_H);
        masked(buffer, TITLE_W, 0, 0, text, TITLE_W, 0, 0, TITLE_W, TITLE_H);
        put_rows(o->screen, s - 6, bg + (size_t)(s - 6) * TITLE_W, 6);
        put_rows(o->screen, s, buffer, TITLE_H);
        w2_screenPresent(o->screen);
        ok = retrace_and_20ms(o);
    }
    if (ok) get_rows(o->screen, 30, clean, TITLE_H);
    free(text);
    free(bg);
    free(buffer);
    return ok;
}

/* 0x5cf7..0x5e60: 31 ticks; each adds the next sparkle from the table and
 * plays every live one a frame further; each lives seven frames. */
static int sparkles(Opening *o, const uint8_t *clean)
{
    uint8_t *sheet = load(o, "SPARKLE.PCK", 4 * SPARKLE_W, SPARKLE_H);
    int age[20], at[20], ok = sheet != NULL;
    for (int i = 0; i < 20; ++i) age[i] = -1;
    for (int step = 0; ok && step < 31; ++step) {
        if (step < 24)
            for (int i = 0; i < 20; ++i)
                if (age[i] < 0) {
                    age[i] = 0;
                    at[i] = step;
                    break;
                }
        put_rows(o->screen, 30, clean, TITLE_H);
        for (int i = 0; i < 20; ++i) {
            if (age[i] < 0) continue;
            masked(w2_screenPixels(o->screen), W2_SCREEN_WIDTH, sparkle_at[at[i]][0], sparkle_at[at[i]][1],
                   sheet, 4 * SPARKLE_W, sparkle_frame[age[i]], 0, SPARKLE_W, SPARKLE_H);
            if (++age[i] == 7) age[i] = -1;
        }
        w2_screenPresent(o->screen);
        ok = delay_ticks(o, 1);
    }
    if (ok) {
        put_rows(o->screen, 30, clean, TITLE_H);
        w2_screenPresent(o->screen);
        ok = delay_ticks(o, 20);
    }
    free(sheet);
    return ok;
}

/* 0x5cb4 called for each page in 0x5aec..0x5b38: text over the picture at
 * (80,260) for 60 ticks, then the picture back for 5. */
static int credits(Opening *o)
{
    static const char *pages[] = {"DESIGN", "ART", "DEVEL", "MUSIC", "ASSIST", "TESTING", "TESTING2"};
    W2cFont heading, text;
    uint8_t *bg = malloc((size_t)TITLE_W * TITLE_H);
    int ok = bg != NULL;
    int fonts = ok && w2c_loadFont(&heading, o->install, "CHANCE36");
    if (fonts && !w2c_loadFont(&text, o->install, "CHANCE17")) {
        w2c_freeFont(&heading);
        fonts = 0;
    }
    if (!fonts) o->result = W2C_OPENING_MISSING;
    ok = ok && fonts;
    uint8_t *screen = w2_screenPixels(o->screen);
    if (ok) get_rows(o->screen, 260, bg, TITLE_H);
    for (int i = 0; ok && i < 7; ++i) {
        char path[600];
        snprintf(path, sizeof(path), "%s/START/%s.GFX", o->install, pages[i]);
        if (!w2c_drawTextPage(path, &heading, &text, screen, W2_SCREEN_WIDTH, W2_SCREEN_HEIGHT, 80, 260)) {
            o->result = W2C_OPENING_MISSING;
            ok = 0;
            break;
        }
        w2_screenPresent(o->screen);
        ok = delay_ticks(o, 60);
        if (ok && o->hooks && o->hooks->stage) o->hooks->stage(o->hooks->context, 10 + i, w2_screenMillis(o->screen));
        put_rows(o->screen, 260, bg, TITLE_H);
        w2_screenPresent(o->screen);
        ok = ok && delay_ticks(o, 5);
    }
    if (fonts) {
        w2c_freeFont(&heading);
        w2c_freeFont(&text);
    }
    free(bg);
    return ok;
}

static uint8_t *load_chime(const char *install, size_t *count)
{
    char path[600];
    snprintf(path, sizeof(path), "%s/START/DING0.SND", install);
    FILE *f = fopen(path, "rb");
    uint8_t *data = NULL;
    long size = 0;
    if (f && !fseek(f, 0, SEEK_END) && (size = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
        (data = malloc((size_t)size)) != NULL && fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        data = NULL;
    }
    if (f) fclose(f);
    *count = data ? (size_t)size : 0;
    return data;
}

W2cOpeningResult w2c_playOpening(W2Screen *screen, const char *install, const W2cOpeningHooks *hooks)
{
    Opening o = {screen, install, hooks, W2C_OPENING_FINISHED, {{0}}};
    size_t chime_count = 0;
    uint8_t *chime = load_chime(install, &chime_count);
    /* 0xbdf1 picks the Sound Canvas version (R) for a General MIDI synthesizer;
     * it starts with the first frame and is cut when the opening ends. */
    char music_path[600];
    W2Song song;
    W2Music *music = NULL;
    snprintf(music_path, sizeof(music_path), "%s/START/RANIM.XMI", install);
    if (w2_songLoadXmi(&song, music_path)) {
        if (!w2_screenHeadless(screen)) music = w2_musicPlay(&song, 0);
        w2_songFree(&song);
    }
    uint8_t *clean = malloc((size_t)TITLE_W * TITLE_H);
    memset(w2_screenPixels(screen), 0, W2_SCREEN_WIDTH * W2_SCREEN_HEIGHT);
    w2_screenSetPalette(screen, (const uint8_t (*)[3])o.black);
    w2_screenPresent(screen);
    int ok = clean != NULL;
    if (ok && (ok = show(&o, "SSG.PCK", "START/LOGO.PAL")) != 0) stage(&o, 1);
    if (ok && (ok = delay_ticks(&o, 10)) != 0 && (ok = show(&o, "BLACK.PCK", NULL)) != 0) {
        w2_screenSetPalette(screen, (const uint8_t (*)[3])o.black);
        stage(&o, 2);
    }
    if (ok && (ok = show(&o, "START.PCK", "START/SCREEN0.PAL")) != 0) stage(&o, 3);
    if (ok && (ok = delay_ticks(&o, 20)) != 0 && (ok = title(&o, clean)) != 0) {
        if (chime) w2_screenPlaySample(screen, chime, chime_count, 11000);
        stage(&o, 4);
    }
    if (ok && (ok = sparkles(&o, clean)) != 0) stage(&o, 5);
    if (ok && (ok = credits(&o)) != 0) stage(&o, 6);
    if (ok && (ok = show(&o, "BLACK.PCK", NULL)) != 0) stage(&o, 7);
    if (o.result != W2C_OPENING_FINISHED) {
        memset(w2_screenPixels(screen), 0, W2_SCREEN_WIDTH * W2_SCREEN_HEIGHT);
        w2_screenPresent(screen);
    }
    w2_screenSetPalette(screen, (const uint8_t (*)[3])o.black);
    w2_musicStop(music);
    w2_screenStopSample(screen);
    free(chime);
    free(clean);
    return o.result;
}
